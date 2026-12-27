#include "Puzzles/ReactorConsole.h"

#include "Components/AudioComponent.h"
#include "Components/BoxComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Player/NereyCharacter.h"
#include "Player/WristWatchComponent.h"
#include "Puzzles/ShapeParts.h"
#include "TimerManager.h"
#include "UI/LabelComponent.h"

#define LOCTEXT_NAMESPACE "Nerey"

namespace
{
	/** За толкова секунди стрелките стигат новата стойност. */
	constexpr float GaugeTravelTime = 3.f;
	/** Стойностите се сменят през 5, затова малкият допуск не пуска грешна комбинация. */
	constexpr float GreenTolerance = 0.5f;

	/** И трите скали са от 0 до 120, от долу вляво по часовниковата стрелка. Същото е в reactor_layout.py. */
	constexpr float GaugeMaximum = 120.f;
	constexpr float GaugeStartAngle = -135.f;
	constexpr float GaugeRange = 270.f;

	/** Лостът сочи към играча на 0 и към прозореца на 5. */
	constexpr float LeverLowAngle = -38.f;
	constexpr float LeverStepAngle = 13.6f;
	/** Тежък е: една стъпка е около 0.35 секунди. */
	constexpr float LeverStepsPerSecond = 2.9f;
	/** Средата на дръжката спрямо оста на лоста. */
	const FVector LeverGrip(0.0, 0.0, 23.0);
	/** Ръката остава на дръжката толкова след последното движение. */
	constexpr float HandRest = 0.8f;
	/** Ако ръката не може да стигне дръжката, лостът пак се мести. */
	constexpr float HandPatience = 1.6f;
	constexpr double HandReach = 190.0;
	/** Предупреждението трябва да се чуе над бръмченето. */
	constexpr float WarningVolume = 1.9f;

	constexpr double DeskTop = 84.0;
	constexpr double LeverX = 40.0;
	/** А е вляво за гледащия: той гледа към −X, затова лявото му е към +Y. */
	constexpr double LeverY[] = { 69.0, 17.0, -35.0 };
	constexpr double GaugeY[] = { 61.0, 32.0, 3.0 };

	const FLinearColor ReactorGreen(0.1f, 1.f, 0.25f);
	const FLinearColor ReactorBlue(0.025f, 0.22f, 1.f);

	struct FReactorZone { int32 Low; int32 High; };
	constexpr FReactorZone GreenZones[] = { { 60, 70 }, { 50, 65 }, { 35, 45 } };

	const TCHAR* const LeverNames[] = { TEXT("А"), TEXT("Б"), TEXT("В") };

	FRotator NeedleSpin(float Value)
	{
		return FRotator(0.0, 0.0, -(GaugeStartAngle + GaugeRange * FMath::Clamp(Value, 0.f, GaugeMaximum) / GaugeMaximum));
	}

	void SetLabel(ULabelComponent& Label, const FText& Text)
	{
		// Надписът се прерисува само при промяна.
		if (!Text.EqualTo(Label.Text))
		{
			Label.SetText(Text);
		}
	}
}

FReactorRule::FLevers FReactorRule::GetStart()
{
	FLevers Start;
	Start[0] = 1;
	Start[1] = 1;
	Start[2] = 0;
	return Start;
}

FReactorRule::FReadings FReactorRule::Evaluate(const FLevers& Levers, bool bFault)
{
	FReadings Readings;
	Readings[0] = FMath::Max(0, 20 * Levers[0] - 5 * Levers[1]);
	Readings[1] = 20 + 20 * Levers[0] - 10 * Levers[1];
	Readings[2] = 10 + 15 * Levers[0] - 10 * Levers[2] + (bFault ? FaultPressure : 0);
	return Readings;
}

bool FReactorRule::IsGreen(int32 Gauge, float Value)
{
	return Value >= GreenZones[Gauge].Low - GreenTolerance && Value <= GreenZones[Gauge].High + GreenTolerance;
}

bool FReactorRule::AreAllGreen(const FReadings& Readings)
{
	bool bGreen = true;
	for (int32 Gauge = 0; Gauge < GaugeCount; ++Gauge)
	{
		bGreen &= IsGreen(Gauge, Readings[Gauge]);
	}
	return bGreen;
}

EReactorEvent FReactorHold::Advance(bool bGreen, float DeltaTime)
{
	if (!bGreen)
	{
		if (Held <= 0.f)
		{
			return EReactorEvent::None;
		}
		Outside += DeltaTime;
		if (Outside < GraceTime)
		{
			return EReactorEvent::None;
		}
		Restart();
		return EReactorEvent::Reset;
	}
	Outside = 0.f;
	Held += DeltaTime;
	if (!bFault && Held >= FaultTime)
	{
		bFault = true;
		return EReactorEvent::Fault;
	}
	return Held >= HoldTime ? EReactorEvent::Done : EReactorEvent::None;
}

AReactorConsole::AReactorConsole()
{
	PrimaryActorTick.bCanEverTick = true;
	PuzzleNumber = 5;

	// Гледа по +X, нулата е на пода, в средата на стената под прозореца. Моделите се слагат в BP_ReactorConsole.
	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));
	Body = ShapeParts::Make(*this, TEXT("Body"), RootComponent, FVector(37.0, 0.0, DeskTop / 2.0), FVector(74.0, 176.0, DeskTop));
	Body->SetCollisionResponseToChannel(ECC_Pawn, ECR_Block);

	Panel = CreateDefaultSubobject<USceneComponent>(TEXT("Panel"));
	Panel->SetupAttachment(RootComponent);
	Panel->SetRelativeLocationAndRotation(FVector(15.0, 0.0, 108.0), FRotator(16.0, 0.0, 0.0));

	const auto MakePart = [this](const TCHAR* Name, int32 Index, USceneComponent* Parent, const FVector& Center, const FVector& Size, ShapeParts::EShape Shape = ShapeParts::EShape::Cube)
	{
		// Мерникът лови само невидимите зони на лостовете.
		UStaticMeshComponent* Part = ShapeParts::Make(*this, *FString::Printf(TEXT("%s%d"), Name, Index), Parent, Center, Size, Shape);
		Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		return Part;
	};
	const auto MakeLabel = [this](const FName Name, USceneComponent* Parent, const FVector& Place, const FRotator& Turn, const FVector2D& Size, float Font)
	{
		ULabelComponent* Label = CreateDefaultSubobject<ULabelComponent>(Name);
		Label->SetupAttachment(Parent);
		Label->SetRelativeLocationAndRotation(Place, Turn);
		Label->Setup(Size, Font);
		return Label;
	};

	for (int32 Gauge = 0; Gauge < FReactorRule::GaugeCount; ++Gauge)
	{
		const FVector Center(2.0, GaugeY[Gauge], 3.0);
		Dials.Add(MakePart(TEXT("Dial"), Gauge, Panel, Center, FVector(2.0, 27.0, 27.0)));
		Needles.Add(MakePart(TEXT("Needle"), Gauge, Panel, Center + FVector(1.6, 0.0, 0.0), FVector(0.4, 1.0, 22.0)));
		Lamps.Add(MakePart(TEXT("Lamp"), Gauge, Panel, FVector(1.0, GaugeY[Gauge], -15.5), FVector(3.0, 3.6, 3.6), ShapeParts::EShape::Sphere));
		LampLights.Add(ShapeParts::MakeGlow(*this, *FString::Printf(TEXT("LampLight%d"), Gauge), Panel, FVector(7.0, GaugeY[Gauge], -15.5), 0.05f, 60.f));
	}

	Display = MakeLabel(TEXT("Display"), Panel, FVector(2.4, -46.0, 0.0), FRotator::ZeroRotator, FVector2D(64.0, 28.0), 40.f);
	Display->TextColor = FLinearColor(1.f, 0.55f, 0.12f);
	Display->BackColor = FLinearColor(0.01f, 0.01f, 0.01f);

	const FText PlateTexts[] = {
		LOCTEXT("ReactorPlateA", "А   ПРЪТИ\nСТЪПКА НАГОРЕ:\nМОЩНОСТ +20\nТЕМПЕРАТУРА +20\nНАЛЯГАНЕ +15"),
		LOCTEXT("ReactorPlateB", "Б   ОХЛАЖДАНЕ\nСТЪПКА НАГОРЕ:\nМОЩНОСТ −5\nТЕМПЕРАТУРА −10"),
		LOCTEXT("ReactorPlateV", "В   ПАРА\nСТЪПКА НАГОРЕ:\nНАЛЯГАНЕ −10") };
	for (int32 Lever = 0; Lever < FReactorRule::LeverCount; ++Lever)
	{
		const double Y = LeverY[Lever];
		USceneComponent* Pivot = CreateDefaultSubobject<USceneComponent>(*FString::Printf(TEXT("LeverPivot%d"), Lever));
		Pivot->SetupAttachment(RootComponent);
		Pivot->SetRelativeLocation(FVector(LeverX, Y, DeskTop));
		LeverPivots.Add(Pivot);
		LeverArms.Add(MakePart(TEXT("LeverArm"), Lever, Pivot, FVector(0.0, 0.0, 12.0), FVector(3.0, 3.0, 24.0)));

		for (const bool bUp : { false, true })
		{
			UBoxComponent* Grip = CreateDefaultSubobject<UBoxComponent>(*FString::Printf(TEXT("Grip%d%s"), Lever, bUp ? TEXT("Up") : TEXT("Down")));
			Grip->SetupAttachment(RootComponent);
			Grip->SetRelativeLocation(FVector(LeverX + (bUp ? -13.0 : 13.0), Y, DeskTop + 10.0));
			Grip->SetBoxExtent(FVector(12.5, 9.0, 10.0));
			Grip->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
			Grip->SetCollisionResponseToAllChannels(ECR_Ignore);
			Grip->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
			Grips.Add(Grip);
		}

		// Наклонени към очите на играча: горният край е вдигнат.
		ULabelComponent* Plate = MakeLabel(*FString::Printf(TEXT("Plate%d"), Lever), RootComponent, FVector(40.0, Y - 25.0, DeskTop + 8.0), FRotator(62.0, 0.0, 0.0), FVector2D(33.0, 26.0), 32.f);
		Plate->Text = PlateTexts[Lever];
		Plates.Add(Plate);
		ULabelComponent* Counter = MakeLabel(*FString::Printf(TEXT("Counter%d"), Lever), RootComponent, FVector(67.5, Y, DeskTop + 3.0), FRotator(55.0, 0.0, 0.0), FVector2D(9.0, 9.0), 70.f);
		Counter->TextColor = FLinearColor(1.f, 0.55f, 0.12f);
		Counter->BackColor = FLinearColor(0.01f, 0.01f, 0.01f);
		Counters.Add(Counter);
	}

	for (int32 Side = 0; Side < 2; ++Side)
	{
		// Лампичките са в reactor.py (LAMPS).
		UPointLightComponent* Light = ShapeParts::MakeGlow(*this, *FString::Printf(TEXT("DeskLight%d"), Side), RootComponent, FVector(47.0, Side ? -64.0 : 64.0, 143.0), 0.55f, 160.f);
		Light->SetLightColor(FLinearColor(1.f, 0.82f, 0.6f));
		Light->SetSourceRadius(5.f);
		// Без ореол в мъглата и без отблясък в стъклото.
		Light->SetVolumetricScatteringIntensity(0.f);
		Light->SetSpecularScale(0.15f);
		Light->SetVisibility(true);
		DeskLights.Add(Light);

		// Сиянието идва от процепа под капака, отпред вляво и вдясно.
		UPointLightComponent* Blue = ShapeParts::MakeGlow(*this, *FString::Printf(TEXT("CoreLight%d"), Side), RootComponent, FVector(-142.0, Side ? -118.0 : 118.0, 150.0), 1.f, 420.f);
		Blue->SetLightColor(ReactorBlue);
		Blue->SetSourceRadius(14.f);
		Blue->SetVolumetricScatteringIntensity(1.f);
		Blue->SetVisibility(true);
		CoreLights.Add(Blue);
	}
	Core = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Core"));
	Core->SetupAttachment(RootComponent);
	Core->SetMobility(EComponentMobility::Movable);
	Core->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Core->SetCastShadow(false);

	const auto MakeLoop = [this](FName Name, const FVector& Place)
	{
		UAudioComponent* Loop = CreateDefaultSubobject<UAudioComponent>(Name);
		Loop->SetupAttachment(RootComponent);
		Loop->SetRelativeLocation(Place);
		return Loop;
	};
	Hum = MakeLoop(TEXT("Hum"), FVector(-270.0, 0.0, 110.0));
	Pumps = MakeLoop(TEXT("Pumps"), FVector(-340.0, -200.0, 80.0));

	Levers = FReactorRule::GetStart();
	Target = FReactorRule::Evaluate(Levers, false);
	for (int32 Index = 0; Index < FReactorRule::GaugeCount; ++Index)
	{
		From[Index] = Shown[Index] = Target[Index];
		ShownLevers[Index] = Levers[Index];
	}
	GaugeTime = GaugeTravelTime;
	UpdateNeedles(0.f);
	UpdateLevers(0.f);
}

void AReactorConsole::BeginPlay()
{
	Super::BeginPlay();
	for (UStaticMeshComponent* Lamp : Lamps)
	{
		UMaterialInstanceDynamic* Material = Lamp->CreateDynamicMaterialInstance(0);
		if (Material)
		{
			Material->SetVectorParameterValue(TEXT("Color"), ReactorGreen);
		}
		LampMaterials.Add(Material);
	}
	for (UPointLightComponent* Light : LampLights)
	{
		Light->SetLightColor(ReactorGreen);
	}
	CoreMaterial = Core->GetStaticMesh() ? Core->CreateDynamicMaterialInstance(0) : nullptr;
	if (CoreMaterial)
	{
		CoreMaterial->SetVectorParameterValue(TEXT("Color"), ReactorBlue);
	}
	CorePower = Shown[0];
	UpdateNeedles(0.f);
	UpdateLevers(0.f);
	UpdateScreens();
	UpdateReactor(0.f);
}

UPrimitiveComponent* AReactorConsole::GetGripPart(int32 Lever, bool bUp) const { return Grips[Lever * 2 + (bUp ? 1 : 0)]; }

FText AReactorConsole::GetShownText() const { return Display->Text; }

bool AReactorConsole::IsGreen() const
{
	bool bGreen = true;
	for (int32 Gauge = 0; Gauge < FReactorRule::GaugeCount; ++Gauge)
	{
		bGreen &= FReactorRule::IsGreen(Gauge, Shown[Gauge]);
	}
	return bGreen;
}

FText AReactorConsole::GetInteractionPrompt(const ANereyCharacter& Player, const UPrimitiveComponent* Part) const
{
	const int32 Grip = Grips.IndexOfByKey(Part);
	if (Grip == INDEX_NONE || IsSolved())
	{
		return FText::GetEmpty();
	}
	if (IsBlocked())
	{
		return LOCTEXT("LeverBlocked", "Лостовете са блокирани");
	}
	const int32 Lever = Grip / 2;
	const bool bUp = Grip % 2 == 1;
	const FText Name = FText::FromString(LeverNames[Lever]);
	const int32 Planned = GetPlanned(Lever);
	if (Planned == (bUp ? FReactorRule::MaxPosition : 0))
	{
		return FText::Format(bUp ? LOCTEXT("LeverTop", "Лост {0} е докрай горе") : LOCTEXT("LeverBottom", "Лост {0} е докрай долу"), Name);
	}
	return FText::Format(bUp ? LOCTEXT("LeverUp", "Лост {0} нагоре: на {1}") : LOCTEXT("LeverDown", "Лост {0} надолу: на {1}"), Name, Planned + (bUp ? 1 : -1));
}

void AReactorConsole::Interact(ANereyCharacter& Player, UPrimitiveComponent* Part)
{
	if (const int32 Grip = Grips.IndexOfByKey(Part); Grip != INDEX_NONE)
	{
		ReachFor(Player, Grip / 2, Grip % 2 == 1);
	}
}

int32 AReactorConsole::GetPlanned(int32 Lever) const
{
	int32 Position = Levers[Lever];
	if (Lever == HandLever)
	{
		for (const int32 Step : Steps)
		{
			Position += Step;
		}
	}
	return Position;
}

void AReactorConsole::ReachFor(ANereyCharacter& Player, int32 Lever, bool bUp)
{
	const int32 Next = GetPlanned(Lever) + (bUp ? 1 : -1);
	if (IsSolved() || IsBlocked() || Next < 0 || Next > FReactorRule::MaxPosition)
	{
		return;
	}
	if (Lever != HandLever)
	{
		// Недовършеното на предишния лост не се губи.
		for (const int32 Step : TArray<int32>(MoveTemp(Steps)))
		{
			MoveLever(HandLever, Step > 0);
		}
		Steps.Reset();
		HandLever = Lever;
		HandTime = 0.f;
	}
	Operator = &Player;
	Steps.Add(bUp ? 1 : -1);
	Player.GetWatch()->Grab(LeverPivots[Lever], LeverGrip);
}

void AReactorConsole::LetGo()
{
	if (Operator.IsValid())
	{
		Operator->GetWatch()->Release();
	}
	Operator.Reset();
	Steps.Reset();
	HandLever = INDEX_NONE;
	HandTime = 0.f;
}

void AReactorConsole::UpdateHand(float DeltaTime)
{
	if (HandLever == INDEX_NONE)
	{
		return;
	}
	const bool bFar = !Operator.IsValid() || FVector::Dist(Operator->GetPawnViewLocation(), LeverPivots[HandLever]->GetComponentLocation()) > HandReach;
	if (IsSolved() || IsBlocked() || (bFar && Steps.IsEmpty()))
	{
		LetGo();
		return;
	}
	HandTime += DeltaTime;
	const bool bHolding = Operator.IsValid() && Operator->GetWatch()->IsHolding(LeverPivots[HandLever]);
	const bool bStill = FMath::IsNearlyEqual(ShownLevers[HandLever], static_cast<float>(Levers[HandLever]), 0.02f);
	if (!Steps.IsEmpty())
	{
		if (bStill && (bHolding || bFar || HandTime > HandPatience))
		{
			const bool bUp = Steps[0] > 0;
			Steps.RemoveAt(0);
			MoveLever(HandLever, bUp);
			HandTime = 0.f;
		}
	}
	else if (!bStill)
	{
		HandTime = 0.f;
	}
	else if (HandTime > HandRest || (Operator.IsValid() && Operator->GetWatch()->IsRaised()))
	{
		LetGo();
	}
}

void AReactorConsole::UpdateReactor(float DeltaTime)
{
	// След решението машините набират пълна сила.
	CorePower = FMath::FInterpTo(CorePower, IsSolved() ? 100.f : Shown[0], DeltaTime, 1.2f);
	const float Share = FMath::Clamp(CorePower / 100.f, 0.f, 1.f);
	Hum->SetVolumeMultiplier(FMath::Lerp(0.18f, 1.f, Share));
	Hum->SetPitchMultiplier(FMath::Lerp(0.72f, 1.2f, Share));
	const float Flow = ShownLevers[1] / FReactorRule::MaxPosition;
	Pumps->SetVolumeMultiplier(FMath::Lerp(0.12f, 0.75f, Flow));
	Pumps->SetPitchMultiplier(FMath::Lerp(0.8f, 1.1f, Flow));
	for (UPointLightComponent* Light : CoreLights)
	{
		Light->SetIntensity(FMath::Lerp(0.25f, 2.f, Share));
	}
	if (CoreMaterial)
	{
		CoreMaterial->SetScalarParameterValue(TEXT("Glow"), FMath::Lerp(0.3f, 1.5f, Share));
	}
}

bool AReactorConsole::MoveLever(int32 Lever, bool bUp)
{
	if (IsSolved() || IsBlocked() || Lever < 0 || Lever >= FReactorRule::LeverCount)
	{
		return false;
	}
	const int32 Next = Levers[Lever] + (bUp ? 1 : -1);
	if (Next < 0 || Next > FReactorRule::MaxPosition)
	{
		return false;
	}
	Levers[Lever] = Next;
	if (!LeverSounds.IsEmpty())
	{
		// Без два еднакви звука един след друг.
		LastLeverSound = (LastLeverSound + 1) % LeverSounds.Num();
		UGameplayStatics::PlaySoundAtLocation(this, LeverSounds[LastLeverSound], LeverPivots[Lever]->GetComponentLocation(), 0.85f, FMath::FRandRange(0.96f, 1.04f));
	}
	Retarget();
	UpdateScreens();
	return true;
}

void AReactorConsole::Retarget()
{
	Target = FReactorRule::Evaluate(Levers, Hold.bFault);
	From = Shown;
	GaugeTime = 0.f;
}

void AReactorConsole::ShutDown()
{
	Levers = FReactorRule::GetStart();
	Hold.Restart();
	BlockTime = BlockDuration;
	UGameplayStatics::PlaySoundAtLocation(this, ShutdownSound, Panel->GetComponentLocation());
	UGameplayStatics::PlaySoundAtLocation(this, WarningSound, Panel->GetComponentLocation(), WarningVolume);
	if (ANereyCharacter* Hero = Cast<ANereyCharacter>(UGameplayStatics::GetPlayerPawn(this, 0)))
	{
		Hero->Shake(0.9f);
	}
	Retarget();
	// Лампите в отсека не реагират на това: без ток са.
	ReportResult(EPuzzleResult::Wrong);
}

void AReactorConsole::Finish()
{
	UGameplayStatics::PlaySoundAtLocation(this, PowerSound, Panel->GetComponentLocation());
	if (ANereyCharacter* Hero = Cast<ANereyCharacter>(UGameplayStatics::GetPlayerPawn(this, 0)))
	{
		// Подът трепва, когато турбините поемат товара.
		Hero->Shake(1.8f);
	}
	ReportResult(EPuzzleResult::Solved);
	GetWorldTimerManager().SetTimer(MessageTimer, FTimerDelegate::CreateWeakLambda(this, [this]
	{
		if (const ANereyCharacter* Hero = Cast<ANereyCharacter>(UGameplayStatics::GetPlayerPawn(this, 0)))
		{
			Hero->GetWatch()->ShowMessage(LOCTEXT("CerberusNoticed", "ЦЕРБЕР: ОТКРИТА НЕРАЗРЕШЕНА ДЕЙНОСТ"));
		}
	}), FMath::Max(MessageDelay, 0.01f), false);
}

void AReactorConsole::HandleRestored()
{
	// Единственото положение, в което загадката може да е решена.
	Levers[0] = 4;
	Levers[1] = 4;
	Levers[2] = 5;
	Hold.bFault = true;
	Hold.Held = FReactorHold::HoldTime;
	BlockTime = 0.f;
	Retarget();
	GaugeTime = GaugeTravelTime;
	for (int32 Lever = 0; Lever < FReactorRule::LeverCount; ++Lever)
	{
		ShownLevers[Lever] = Levers[Lever];
	}
	UpdateNeedles(0.f);
	UpdateLevers(0.f);
	UpdateScreens();
}

void AReactorConsole::UpdateNeedles(float DeltaTime)
{
	GaugeTime = FMath::Min(GaugeTime + DeltaTime, GaugeTravelTime);
	const float Share = FMath::InterpEaseOut(0.f, 1.f, GaugeTime / GaugeTravelTime, 2.f);
	for (int32 Gauge = 0; Gauge < FReactorRule::GaugeCount; ++Gauge)
	{
		Shown[Gauge] = FMath::Lerp(From[Gauge], static_cast<float>(Target[Gauge]), Share);
		Needles[Gauge]->SetRelativeRotation(NeedleSpin(Shown[Gauge]));
		const bool bGreen = FReactorRule::IsGreen(Gauge, Shown[Gauge]);
		LampLights[Gauge]->SetVisibility(bGreen);
		if (LampMaterials.IsValidIndex(Gauge) && LampMaterials[Gauge])
		{
			LampMaterials[Gauge]->SetScalarParameterValue(TEXT("Glow"), bGreen ? 5.f : 0.f);
		}
	}
}

void AReactorConsole::UpdateLevers(float DeltaTime)
{
	for (int32 Lever = 0; Lever < FReactorRule::LeverCount; ++Lever)
	{
		ShownLevers[Lever] = FMath::FInterpConstantTo(ShownLevers[Lever], static_cast<float>(Levers[Lever]), DeltaTime, LeverStepsPerSecond);
		LeverPivots[Lever]->SetRelativeRotation(FRotator(LeverLowAngle + LeverStepAngle * ShownLevers[Lever], 0.0, 0.0));
	}
}

FText AReactorConsole::GetDisplayText() const
{
	if (IsSolved())
	{
		return LOCTEXT("ReactorSolved", "РЕАКТОРЪТ РАБОТИ.\nРАКЕТЕН ОТСЕК: ИМА ЗАХРАНВАНЕ\nДВИГАТЕЛИ: ЗАРЕЖДАТ");
	}
	FText Status;
	if (IsBlocked())
	{
		Status = FText::Format(LOCTEXT("ReactorBlocked", "ПРЕГРЯВАНЕ. АВАРИЙНО СПИРАНЕ.\nЛОСТОВЕТЕ СА БЛОКИРАНИ: {0}"), FMath::CeilToInt32(BlockTime));
	}
	else if (Hold.Held > 0.f)
	{
		const FText Left = FText::AsNumber(FMath::CeilToInt32(FReactorHold::HoldTime - Hold.Held));
		Status = Hold.Outside > 0.f
			? FText::Format(LOCTEXT("ReactorPaused", "БРОЕНЕТО Е НА ПАУЗА: {0}\nНУЛИРАНЕ СЛЕД: {1}"), Left, FMath::CeilToInt32(FReactorHold::GraceTime - Hold.Outside))
			: FText::Format(LOCTEXT("ReactorHolding", "ВСИЧКО Е В ЗЕЛЕНО.\nЗАДРЪЖ ОЩЕ: {0}"), Left);
	}
	else
	{
		Status = LOCTEXT("ReactorIdle", "РЕАКТОРЪТ Е В АВАРИЕН РЕЖИМ.\nРАКЕТЕН ОТСЕК И ДВИГАТЕЛИ:\nБЕЗ ЗАХРАНВАНЕ");
	}
	return Hold.bFault ? FText::Format(LOCTEXT("ReactorFault", "ОТКАЗ НА КЛАПАН: НАЛЯГАНЕ +20\n{0}"), Status) : Status;
}

void AReactorConsole::UpdateScreens()
{
	SetLabel(*Display, GetDisplayText());
	for (int32 Lever = 0; Lever < FReactorRule::LeverCount; ++Lever)
	{
		SetLabel(*Counters[Lever], FText::AsNumber(Levers[Lever]));
	}
}

void AReactorConsole::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	UpdateNeedles(DeltaTime);
	UpdateLevers(DeltaTime);
	UpdateHand(DeltaTime);
	UpdateReactor(DeltaTime);
	if (!IsSolved())
	{
		if (IsBlocked())
		{
			BlockTime = FMath::Max(0.f, BlockTime - DeltaTime);
		}
		else if (Shown[1] >= FReactorRule::Overheat)
		{
			ShutDown();
		}
		else
		{
			switch (Hold.Advance(IsGreen(), DeltaTime))
			{
			case EReactorEvent::Fault:
				UGameplayStatics::PlaySoundAtLocation(this, WarningSound, Panel->GetComponentLocation(), WarningVolume);
				Retarget();
				break;
			case EReactorEvent::Done: Finish(); break;
			default: break;
			}
		}
	}
	UpdateScreens();
}

#undef LOCTEXT_NAMESPACE
