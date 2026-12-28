#include "Puzzles/BallastConsole.h"

#include "Components/AudioComponent.h"
#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Core/HullSubsystem.h"
#include "Core/NereySave.h"
#include "Core/SaveSubsystem.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Player/NereyCharacter.h"
#include "Player/WristWatchComponent.h"
#include "Puzzles/ShapeParts.h"
#include "UI/LabelComponent.h"
#include "World/CameraScreen.h"

#define LOCTEXT_NAMESPACE "Nerey"

namespace
{
	// Местата са същите като в Tools/models/ballast_layout.py: сменят се заедно.
	constexpr double BallastDesk = 84.0;
	/** Лицето на изправената част. */
	constexpr double BallastWallX = 24.0;
	/** Бутоните на ракетите: ляво и дясно, нос (горе) и кърма (долу). */
	constexpr double ChoiceY = 112.0;
	constexpr double ChoiceZ = 160.0;
	const FVector2D ChoiceStep(13.0, 14.0);
	constexpr double DialY = -112.0;
	constexpr double DialZ = 164.0;
	constexpr double DialMark = 4.6;
	const FVector ReleasePlace(44.0, 112.0, BallastDesk);
	const FVector PumpPlaces[] = { FVector(44.0, -84.0, BallastDesk), FVector(44.0, -138.0, BallastDesk) };
	const FVector CameraPlace(40.0, 0.0, BallastDesk + 1.5);

	constexpr float ReleaseAngle = 62.f;
	constexpr float PumpAngle = 24.f;
	constexpr double BallastReach = 210.0;
	/** Средата на дръжката спрямо оста на лоста: и трите са като в ballast.py. */
	const FVector BallastLeverGrip(0.0, 0.0, 23.0);
	/** Ако ръката не може да стигне, лостът пак тръгва. */
	constexpr float BallastHandWait = 0.9f;
	/** Толкова стои на дръжката, след като я е дръпнала. */
	constexpr float BallastHandRest = 0.6f;
	/** Толкова встрани стига ръката. От средата на пулта лостовете са далеч. */
	constexpr double BallastSideReach = 66.0;

	const FLinearColor BallastGreen(0.1f, 1.f, 0.25f);
	const FLinearColor BallastAmber(1.f, 0.45f, 0.06f);
	const FLinearColor BallastRed(1.f, 0.03f, 0.016f);

	void ShowText(ULabelComponent& Label, const FText& Text)
	{
		if (!Text.EqualTo(Label.Text))
		{
			Label.SetText(Text);
		}
	}

	/** „НОС 2“, „ДЯСНО 1“ или празно. */
	FText SideText(int32 Axis, int32 Value)
	{
		if (Value == 0)
		{
			return FText::GetEmpty();
		}
		const FText Side = Axis == 0 ? (Value > 0 ? LOCTEXT("SideNose", "НОС") : LOCTEXT("SideStern", "КЪРМА")) : (Value > 0 ? LOCTEXT("SideRight", "ДЯСНО") : LOCTEXT("SideLeft", "ЛЯВО"));
		return FText::Format(LOCTEXT("SideValue", "{0} {1}"), Side, FMath::Abs(Value));
	}
}

ABallastConsole::ABallastConsole()
{
	PrimaryActorTick.bCanEverTick = true;
	PuzzleNumber = 7;

	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));
	Body = ShapeParts::Make(*this, TEXT("Body"), RootComponent, FVector(33.0, 0.0, BallastDesk / 2.0), FVector(66.0, 330.0, BallastDesk));
	Body->SetCollisionResponseToChannel(ECC_Pawn, ECR_Block);

	const auto MakePart = [this](const FString& Name, USceneComponent* Parent, const FVector& Center, const FVector& Size, ShapeParts::EShape Shape, bool bSolid)
	{
		UStaticMeshComponent* Part = ShapeParts::Make(*this, *Name, Parent, Center, Size, Shape);
		if (!bSolid)
		{
			Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		}
		return Part;
	};
	const auto MakePivot = [this](const FString& Name, const FVector& Place)
	{
		USceneComponent* Pivot = CreateDefaultSubobject<USceneComponent>(*Name);
		Pivot->SetupAttachment(RootComponent);
		Pivot->SetRelativeLocation(Place);
		return Pivot;
	};
	const auto MakeGrip = [this](const FString& Name, const FVector& Place, const FVector& Extent)
	{
		UBoxComponent* Grip = CreateDefaultSubobject<UBoxComponent>(*Name);
		Grip->SetupAttachment(RootComponent);
		Grip->SetRelativeLocation(Place);
		Grip->SetBoxExtent(Extent);
		Grip->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
		Grip->SetCollisionResponseToAllChannels(ECR_Ignore);
		Grip->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
		Grips.Add(Grip);
	};
	const auto MakeLabel = [this](const FString& Name, const FVector& Place, const FRotator& Turn, const FVector2D& Size, float Font)
	{
		ULabelComponent* Label = CreateDefaultSubobject<ULabelComponent>(*Name);
		Label->SetupAttachment(RootComponent);
		Label->SetRelativeLocationAndRotation(Place, Turn);
		Label->Setup(Size, Font);
		return Label;
	};
	const auto MakePlate = [this, &MakeLabel](const FVector& Place, const FRotator& Turn, const FVector2D& Size, float Font, const FText& Text)
	{
		ULabelComponent* Plate = MakeLabel(FString::Printf(TEXT("Plate%d"), Plates.Num()), Place, Turn, Size, Font);
		Plate->Text = Text;
		Plates.Add(Plate);
	};
	const FRotator Up = FRotator::ZeroRotator, Desk(68.0, 0.0, 0.0);

	for (int32 Missile = 1; Missile <= FBallastRule::MissileCount; ++Missile)
	{
		const FIntPoint Corner = FBallastRule::GetCorner(Missile);
		const double Y = ChoiceY - Corner.Y * ChoiceStep.X, Z = ChoiceZ + Corner.X * ChoiceStep.Y;
		MissileButtons.Add(MakePart(FString::Printf(TEXT("MissileButton%d"), Missile), RootComponent, FVector(BallastWallX + 1.5, Y, Z), FVector(3.0, 8.0, 8.0), ShapeParts::EShape::Cube, true));
		MissileLamps.Add(MakePart(FString::Printf(TEXT("MissileLamp%d"), Missile), RootComponent, FVector(BallastWallX + 1.0, Y, Z + 7.4), FVector(2.4, 2.8, 2.8), ShapeParts::EShape::Sphere, false));
		MakePlate(FVector(BallastWallX + 3.4, Y, Z), Up, FVector2D(5.0, 5.0), 64.f, FText::AsNumber(Missile));
	}
	const double TopZ = ChoiceZ + ChoiceStep.Y + 14.5, LowZ = ChoiceZ - ChoiceStep.Y - 9.0;
	MakePlate(FVector(BallastWallX + 0.6, ChoiceY, TopZ), Up, FVector2D(44.0, 5.0), 34.f, LOCTEXT("PlateNose", "ШАХТИ ОТГОРЕ      ▲ НОС"));
	MakePlate(FVector(BallastWallX + 0.6, ChoiceY, LowZ), Up, FVector2D(44.0, 5.0), 34.f, LOCTEXT("PlateStern", "◄ ЛЯВО     КЪРМА     ДЯСНО ►"));

	ReleasePivot = MakePivot(TEXT("ReleasePivot"), ReleasePlace);
	ReleaseLever = MakePart(TEXT("ReleaseLever"), ReleasePivot, FVector(0.0, 0.0, 12.0), FVector(3.0, 3.0, 24.0), ShapeParts::EShape::Cube, false);
	MakeGrip(TEXT("ReleaseGrip"), ReleasePlace + FVector(0.0, 0.0, 13.0), FVector(17.0, 11.0, 14.0));
	MakePlate(FVector(67.5, ReleasePlace.Y, BallastDesk - 5.0), Up, FVector2D(42.0, 7.0), 40.f, LOCTEXT("PlateRelease", "ОСВОБОДИ: ДРЪЖ 3 СЕК."));

	const FText PumpNames[] = { LOCTEXT("PlatePumpX", "ПОМПА НОС – КЪРМА"), LOCTEXT("PlatePumpY", "ПОМПА ЛЯВО – ДЯСНО") };
	for (int32 Axis = 0; Axis < 2; ++Axis)
	{
		const FVector& Place = PumpPlaces[Axis];
		PumpPivots.Add(MakePivot(FString::Printf(TEXT("PumpPivot%d"), Axis), Place));
		PumpLevers.Add(MakePart(FString::Printf(TEXT("PumpLever%d"), Axis), PumpPivots[Axis], FVector(0.0, 0.0, 12.0), FVector(3.0, 3.0, 24.0), ShapeParts::EShape::Cube, false));
		for (const int32 Way : { -1, 1 })
		{
			// Зоните са ниски: близката не бива да закрива далечната, гледани от средата на пулта.
			// Далечната половина е към носа, дясната за гледащия е към десния борд.
			const FVector Side = Axis == 0 ? FVector(-13.0 * Way, 0.0, 0.0) : FVector(0.0, -13.0 * Way, 0.0);
			MakeGrip(FString::Printf(TEXT("PumpGrip%d%s"), Axis, Way > 0 ? TEXT("Plus") : TEXT("Minus")), Place + Side + FVector(0.0, 0.0, 6.0), Axis == 0 ? FVector(Way > 0 ? 12.0 : 9.0, 11.0, 6.0) : FVector(15.0, 9.0, 6.0));
		}
		MakePlate(FVector(67.5, Place.Y, BallastDesk - 5.0), Up, FVector2D(50.0, 6.0), 34.f, PumpNames[Axis]);
		PumpScreens.Add(MakeLabel(FString::Printf(TEXT("PumpScreen%d"), Axis), FVector(67.6, Place.Y, BallastDesk - 18.0), Up, FVector2D(40.0, 7.0), 42.f));
	}

	CameraButton = MakePart(TEXT("CameraButton"), RootComponent, CameraPlace, FVector(9.0, 9.0, 3.0), ShapeParts::EShape::Cube, true);
	MakePlate(CameraPlace + FVector(14.0, 0.0, 0.8), Desk, FVector2D(24.0, 6.0), 40.f, LOCTEXT("PlateCamera", "КАМЕРА"));

	TiltDial = MakePart(TEXT("TiltDial"), RootComponent, FVector(BallastWallX + 0.8, DialY, DialZ), FVector(1.6, 46.0, 46.0), ShapeParts::EShape::Cube, false);
	TiltPoint = MakePart(TEXT("TiltPoint"), RootComponent, FVector(BallastWallX + 3.0, DialY, DialZ), FVector(4.0, 4.0, 4.0), ShapeParts::EShape::Sphere, false);
	MakePlate(FVector(BallastWallX + 0.6, DialY, DialZ + 26.5), Up, FVector2D(20.0, 5.0), 36.f, LOCTEXT("DialNose", "НОС"));
	MakePlate(FVector(BallastWallX + 0.6, DialY, DialZ - 26.5), Up, FVector2D(20.0, 5.0), 36.f, LOCTEXT("DialStern", "КЪРМА"));
	MakePlate(FVector(BallastWallX + 0.6, DialY + 32.0, DialZ), Up, FVector2D(14.0, 5.0), 34.f, LOCTEXT("DialLeft", "ЛЯВО"));
	MakePlate(FVector(BallastWallX + 0.6, DialY - 32.0, DialZ), Up, FVector2D(14.0, 5.0), 34.f, LOCTEXT("DialRight", "ДЯСНО"));
	TiltScreen = MakeLabel(TEXT("TiltScreen"), FVector(BallastWallX + 0.8, DialY, DialZ - 37.0), Up, FVector2D(62.0, 9.0), 46.f);

	StatusScreen = MakeLabel(TEXT("StatusScreen"), FVector(BallastWallX + 0.8, 0.0, 212.5), Up, FVector2D(128.0, 17.0), 44.f);
	// Състоянието е горе: долу го закрива лентата с предметите.
	MakePlate(FVector(BallastWallX + 0.6, 0.0, 113.0), Up, FVector2D(120.0, 15.0), 36.f, LOCTEXT("PlateRule", "ПАЗИ РАВНОВЕСИЕТО.\nСРЕЩУПОЛОЖНИТЕ ШАХТИ СЕ УРАВНОВЕСЯВАТ"));
	for (ULabelComponent* Label : { StatusScreen.Get(), TiltScreen.Get(), PumpScreens[0].Get(), PumpScreens[1].Get() })
	{
		Label->TextColor = FLinearColor(1.f, 0.55f, 0.12f);
		Label->BackColor = FLinearColor(0.01f, 0.01f, 0.01f);
	}

	const auto MakeLoop = [this](const FName Name, const FVector& Place)
	{
		UAudioComponent* Loop = CreateDefaultSubobject<UAudioComponent>(Name);
		Loop->SetupAttachment(RootComponent);
		Loop->SetRelativeLocation(Place);
		Loop->bAutoActivate = false;
		return Loop;
	};
	PumpLoop = MakeLoop(TEXT("PumpLoop"), FVector(120.0, -220.0, 60.0));
	WaterLoop = MakeLoop(TEXT("WaterLoop"), FVector(200.0, 0.0, 215.0));
}

void ABallastConsole::BeginPlay()
{
	Super::BeginPlay();
	for (UStaticMeshComponent* Lamp : MissileLamps)
	{
		LampMaterials.Add(Lamp->CreateDynamicMaterialInstance(0));
	}
	PointMaterial = TiltPoint->CreateDynamicMaterialInstance(0);
	UpdateLook(0.f);
}

AOuterSea* ABallastConsole::GetSea() const { return Screen ? Screen->GetSea() : nullptr; }
ANereyCharacter* ABallastConsole::GetHero() const { return Operator.IsValid() ? Operator.Get() : Cast<ANereyCharacter>(UGameplayStatics::GetPlayerPawn(this, 0)); }
UPrimitiveComponent* ABallastConsole::GetMissileButton(int32 Missile) const { return MissileButtons[Missile - 1]; }
UPrimitiveComponent* ABallastConsole::GetReleaseGrip() const { return Grips[0]; }
UPrimitiveComponent* ABallastConsole::GetPumpGrip(int32 Axis, int32 Way) const { return Grips[1 + Axis * 2 + (Way > 0 ? 1 : 0)]; }
UPrimitiveComponent* ABallastConsole::GetCameraButton() const { return CameraButton; }

FText ABallastConsole::GetDoneText()
{
	return LOCTEXT("BallastDone", "РАКЕТИТЕ СА НА ДЪНОТО.\nОТДАЛЕЧИ СЕ НА ПОНЕ 3 КМ");
}

FVector2D ABallastConsole::GetShownPump() const
{
	if (IsEmergency())
	{
		return EmergencyPump * FMath::SmoothStep(0.f, 1.f, EmergencyLeft / EmergencyTime);
	}
	FVector2D Shown(Rule.Pump);
	for (int32 Axis = 0; Axis < 2; ++Axis)
	{
		if (!Orders[Axis].IsEmpty())
		{
			Shown[Axis] += Orders[Axis][0] * PumpClock[Axis] / PumpTime;
		}
	}
	return Shown;
}

FVector2D ABallastConsole::GetShownTilt() const
{
	if (IsEmergency())
	{
		return (EmergencyLift - EmergencyPump) * FMath::SmoothStep(0.f, 1.f, EmergencyLeft / EmergencyTime);
	}
	return FVector2D(Rule.Lift) - GetShownPump();
}

bool ABallastConsole::SelectMissile(int32 Missile)
{
	if (IsSolved() || Missile < 1 || Missile > FBallastRule::MissileCount || Rule.Released.Contains(Missile))
	{
		return false;
	}
	Selected = Missile;
	return true;
}

bool ABallastConsole::CanReleaseNow() const
{
	return !IsSolved() && !IsReleasing() && !IsEmergency() && !IsPumping() && Rule.CanRelease(Selected);
}

bool ABallastConsole::ReleaseSelected()
{
	if (!CanReleaseNow())
	{
		return false;
	}
	// Правилото вече я брои, а корпусът тръгва нагоре, когато тя излезе от шахтата.
	const FBallastRule Before = Rule;
	Rule.Release(Selected);
	Rule.Lift = Before.Lift;
	bLifted = false;
	bOwnCamera = false;
	ReleaseTime = 0.f;
	if (AOuterSea* Sea = GetSea())
	{
		Sea->Launch(Selected);
	}
	ShowCamera(false);
	Selected = 0;
	UGameplayStatics::PlaySoundAtLocation(this, HatchSound, GetActorLocation() + GetActorForwardVector() * 300.0 + FVector(0.0, 0.0, 230.0));
	return true;
}

bool ABallastConsole::StartPump(int32 Axis, int32 Way)
{
	if (IsSolved() || IsEmergency() || FMath::Abs(GetPlannedPump(Axis) + Way) > FBallastRule::PumpLimit)
	{
		return false;
	}
	Orders[Axis].Add(Way);
	return true;
}

int32 ABallastConsole::GetPlannedPump(int32 Axis) const
{
	int32 Planned = Rule.Pump[Axis];
	for (const int32 Order : Orders[Axis])
	{
		Planned += Order;
	}
	for (const FIntPoint& Reach : Reaches)
	{
		Planned += Reach.X == Axis ? Reach.Y : 0;
	}
	return Planned;
}

bool ABallastConsole::CanReach(const ANereyCharacter& Player, const USceneComponent* Pivot) const
{
	return FMath::Abs(GetActorTransform().InverseTransformPosition(Player.GetActorLocation()).Y - Pivot->GetRelativeLocation().Y) <= BallastSideReach;
}

bool ABallastConsole::IsHandReady(const USceneComponent* Pivot, float Waited) const
{
	return Waited > BallastHandWait || (Operator.IsValid() && Operator->GetWatch()->IsHolding(Pivot));
}

void ABallastConsole::UpdateHand(float DeltaTime)
{
	ReachTime += DeltaTime;
	if (IsEmergency() || IsSolved())
	{
		Reaches.Reset();
	}
	if (!Reaches.IsEmpty())
	{
		const FIntPoint Reach = Reaches[0];
		if (IsHandReady(PumpPivots[Reach.X], ReachTime))
		{
			Reaches.RemoveAt(0);
			ReachTime = 0.f;
			StartPump(Reach.X, Reach.Y);
			UGameplayStatics::PlaySoundAtLocation(this, LeverSound, PumpPivots[Reach.X]->GetComponentLocation(), 1.f, FMath::FRandRange(0.95f, 1.05f));
			if (!Reaches.IsEmpty() && Operator.IsValid())
			{
				Operator->GetWatch()->Grab(PumpPivots[Reaches[0].X], BallastLeverGrip);
			}
		}
	}
	else if (!bHolding && Operator.IsValid() && ReachTime > BallastHandRest)
	{
		for (const USceneComponent* Pivot : { ReleasePivot.Get(), PumpPivots[0].Get(), PumpPivots[1].Get() })
		{
			if (Operator->GetWatch()->IsHolding(Pivot))
			{
				Operator->GetWatch()->Release();
			}
		}
	}
}

FText ABallastConsole::GetInteractionPrompt(const ANereyCharacter& Player, const UPrimitiveComponent* Part) const
{
	if (Part == CameraButton)
	{
		return LOCTEXT("SwitchCamera", "Смени камерата");
	}
	if (IsSolved())
	{
		return FText::GetEmpty();
	}
	if (const int32 Button = MissileButtons.IndexOfByKey(Part); Button != INDEX_NONE)
	{
		return FText::Format(Rule.Released.Contains(Button + 1) ? LOCTEXT("MissileGone", "Шахта {0} е празна") : Selected == Button + 1 ? LOCTEXT("MissileChosen", "Ракета {0} е избрана") : LOCTEXT("ChooseMissile", "Избери: ракета {0}"), Button + 1);
	}
	const int32 Grip = Grips.IndexOfByKey(Part);
	if (Grip == INDEX_NONE)
	{
		return FText::GetEmpty();
	}
	if (IsEmergency())
	{
		return LOCTEXT("WaitEmergency", "Изчакай аварийното изравняване");
	}
	if (!CanReach(Player, Grip == 0 ? ReleasePivot : PumpPivots[(Grip - 1) / 2]))
	{
		return LOCTEXT("StepCloser", "Застани до лоста");
	}
	if (Grip == 0)
	{
		return IsReleasing() ? LOCTEXT("WaitMissile", "Изчакай ракетата да стигне дъното")
			: !Rule.IsLevel() || IsPumping() ? LOCTEXT("LevelFirst", "Блокиран. Първо изравни наклона")
			: Selected == 0 ? LOCTEXT("ChooseFirst", "Първо избери ракета")
			: FText::Format(LOCTEXT("HoldRelease", "Задръж: освободи ракета {0}"), Selected);
	}
	const int32 Axis = (Grip - 1) / 2, Way = (Grip - 1) % 2 ? 1 : -1;
	if (FMath::Abs(GetPlannedPump(Axis) + Way) > FBallastRule::PumpLimit)
	{
		return LOCTEXT("PumpLimit", "Помпата е стигнала края си");
	}
	return Axis == 0 ? (Way > 0 ? LOCTEXT("PumpNose", "Вода към носа") : LOCTEXT("PumpStern", "Вода към кърмата"))
		: (Way > 0 ? LOCTEXT("PumpRight", "Вода надясно") : LOCTEXT("PumpLeft", "Вода наляво"));
}

void ABallastConsole::Interact(ANereyCharacter& Player, UPrimitiveComponent* Part)
{
	Operator = &Player;
	const auto Click = [this, Part](USoundBase* Sound) { UGameplayStatics::PlaySoundAtLocation(this, Sound, Part->GetComponentLocation()); };
	if (Part == CameraButton)
	{
		if (const AOuterSea* Sea = GetSea())
		{
			const bool bSea = Sea->GetCamera() == EOuterCamera::Deck;
			ShowCamera(bSea);
			bOwnCamera = IsReleasing();
			Click(ButtonSound);
		}
		return;
	}
	if (const int32 Button = MissileButtons.IndexOfByKey(Part); Button != INDEX_NONE)
	{
		Click(SelectMissile(Button + 1) ? ButtonSound : WrongSound);
		return;
	}
	const int32 Grip = Grips.IndexOfByKey(Part);
	if (Grip == INDEX_NONE || IsSolved() || !CanReach(Player, Grip == 0 ? ReleasePivot : PumpPivots[(Grip - 1) / 2]))
	{
		return;
	}
	if (Grip == 0)
	{
		if (CanReleaseNow())
		{
			bHolding = true;
			bPulling = false;
			GrabTime = 0.f;
			Reaches.Reset();
			Player.HoldUse();
			Player.GetWatch()->Grab(ReleasePivot, BallastLeverGrip);
		}
		else
		{
			Click(WrongSound);
		}
		return;
	}
	const FIntPoint Reach((Grip - 1) / 2, (Grip - 1) % 2 ? 1 : -1);
	if (IsEmergency() || FMath::Abs(GetPlannedPump(Reach.X) + Reach.Y) > FBallastRule::PumpLimit)
	{
		Click(WrongSound);
		return;
	}
	bHolding = false;
	if (Reaches.IsEmpty())
	{
		ReachTime = 0.f;
	}
	Reaches.Add(Reach);
	Player.GetWatch()->Grab(PumpPivots[Reaches[0].X], BallastLeverGrip);
}

void ABallastConsole::ShowCamera(bool bSea)
{
	if (AOuterSea* Sea = GetSea())
	{
		Sea->SetCamera(bSea ? EOuterCamera::Sea : EOuterCamera::Deck);
	}
}

void ABallastConsole::UpdateLever(float DeltaTime)
{
	const ANereyCharacter* Hero = GetHero();
	const bool bNear = Hero && FVector::Dist(Hero->GetPawnViewLocation(), Grips[0]->GetComponentLocation()) <= BallastReach;
	if (bHolding)
	{
		// Вдигне ли се часовникът, ръката вече не държи лоста.
		bHolding = bNear && Hero->IsUseHeld() && Hero->GetWatch()->IsReaching() && CanReleaseNow();
		GrabTime += DeltaTime;
		if (!bHolding)
		{
			Hero->GetWatch()->Release();
		}
		else if (!bPulling && IsHandReady(ReleasePivot, GrabTime))
		{
			bPulling = true;
			UGameplayStatics::PlaySoundAtLocation(this, PullSound, ReleasePivot->GetComponentLocation());
		}
	}
	bPulling &= bHolding;
	Held = bPulling ? Held + DeltaTime : 0.f;
	if (Held >= HoldTime)
	{
		bHolding = false;
		Held = 0.f;
		// Остава долу за миг, после се връща сам.
		bSpent = true;
		ReachTime = 0.f;
		UGameplayStatics::PlaySoundAtLocation(this, ReleaseSound, ReleasePivot->GetComponentLocation());
		ReleaseSelected();
	}
	bSpent &= IsReleasing() && ReleaseTime < 1.5f;
	LeverShown[0] = FMath::FInterpConstantTo(LeverShown[0], bSpent ? 1.f : Held / HoldTime, DeltaTime, 2.2f);
	ReleasePivot->SetRelativeRotation(FRotator(-ReleaseAngle * LeverShown[0], 0.0, 0.0));
	for (int32 Axis = 0; Axis < 2; ++Axis)
	{
		const float Wanted = Orders[Axis].IsEmpty() ? 0.f : Orders[Axis][0];
		LeverShown[Axis + 1] = FMath::FInterpConstantTo(LeverShown[Axis + 1], Wanted, DeltaTime, 5.f);
		const double Angle = PumpAngle * LeverShown[Axis + 1];
		// Към носа е напред, надясно е към −Y.
		PumpPivots[Axis]->SetRelativeRotation(Axis == 0 ? FRotator(Angle, 0.0, 0.0) : FRotator(0.0, 0.0, -Angle));
	}
}

void ABallastConsole::UpdateRelease(float DeltaTime)
{
	if (!IsReleasing())
	{
		return;
	}
	const float Before = ReleaseTime;
	ReleaseTime = FMath::Min(ReleaseTime + DeltaTime, FReleaseTimeline::End);
	const auto Passed = [this, Before](float Moment) { return Before < Moment && ReleaseTime >= Moment; };
	if (AOuterSea* Sea = GetSea())
	{
		Sea->SetReleaseTime(ReleaseTime);
	}
	const FVector Above = GetActorLocation() + GetActorForwardVector() * 400.0 + FVector(0.0, 0.0, 260.0);
	if (Passed(FReleaseTimeline::Eject))
	{
		UGameplayStatics::PlaySoundAtLocation(this, AirSound, Above);
	}
	if (Passed(FReleaseTimeline::Lift))
	{
		Rule.Lift += FBallastRule::GetCorner(Rule.Released.Last()) * FBallastRule::LiftPerMissile;
		bLifted = true;
		EmergencyWait = Rule.CanLevel() ? 0.f : EmergencyDelay;
		if (ANereyCharacter* Hero = GetHero())
		{
			Hero->Shake(1.2f);
		}
	}
	if (Passed(FReleaseTimeline::SeaCamera) && !bOwnCamera)
	{
		ShowCamera(true);
	}
	if (Passed(FReleaseTimeline::Impact))
	{
		UGameplayStatics::PlaySoundAtLocation(this, ImpactSound, GetActorLocation() + GetActorForwardVector() * 200.0 - FVector(0.0, 0.0, 150.0));
		if (Screen)
		{
			Screen->Disturb(0.25f);
		}
		if (ANereyCharacter* Hero = GetHero())
		{
			Hero->Shake(0.5f);
		}
	}
}

void ABallastConsole::UpdatePumps(float DeltaTime)
{
	for (int32 Axis = 0; Axis < 2; ++Axis)
	{
		if (Orders[Axis].IsEmpty())
		{
			PumpClock[Axis] = 0.f;
			continue;
		}
		PumpClock[Axis] += DeltaTime;
		if (PumpClock[Axis] >= PumpTime)
		{
			PumpClock[Axis] -= PumpTime;
			Rule.MovePump(Axis, Orders[Axis][0]);
			Orders[Axis].RemoveAt(0);
		}
	}
}

void ABallastConsole::UpdateEmergency(float DeltaTime)
{
	if (EmergencyWait > 0.f)
	{
		EmergencyWait -= DeltaTime;
		if (EmergencyWait <= 0.f)
		{
			// Помпите не стигат: водата се изравнява сама. Започнатото деление се довършва от нея.
			EmergencyPump = GetShownPump();
			EmergencyLift = FVector2D(Rule.Lift);
			Orders[0].Reset();
			Orders[1].Reset();
			EmergencyLeft = EmergencyTime;
			UGameplayStatics::PlaySoundAtLocation(this, EmergencySound, StatusScreen->GetComponentLocation(), 1.6f);
			ReportResult(EPuzzleResult::Wrong);
		}
	}
	else if (IsEmergency())
	{
		EmergencyLeft = FMath::Max(0.f, EmergencyLeft - DeltaTime);
		if (!IsEmergency())
		{
			Rule.LevelOut();
		}
	}
}

void ABallastConsole::HandleLevel()
{
	if (IsSolved() || IsReleasing() || IsPumping() || IsEmergency() || EmergencyWait > 0.f || !Rule.IsLevel() || Rule.Released.Num() == SavedCount)
	{
		return;
	}
	SavedCount = Rule.Released.Num();
	if (!Rule.IsDone())
	{
		// Освободената ракета не може да се върне, затова и между ракетите има запис.
		GetWorld()->GetSubsystem<USaveSubsystem>()->SaveCheckpoint(SavedCount);
		return;
	}
	UGameplayStatics::PlaySoundAtLocation(this, DoneSound, StatusScreen->GetComponentLocation());
	if (const ANereyCharacter* Hero = GetHero())
	{
		// Преди записа: на часовника остава новото съобщение.
		Hero->GetWatch()->ShowMessage(GetDoneText());
	}
	if (UHullSubsystem* Hull = GetWorld()->GetSubsystem<UHullSubsystem>())
	{
		Hull->SetTarget(FVector2D::ZeroVector);
	}
	ReportResult(EPuzzleResult::Solved);
}

void ABallastConsole::UpdateHull(float DeltaTime)
{
	UHullSubsystem* Hull = GetWorld()->GetSubsystem<UHullSubsystem>();
	if (!Hull)
	{
		return;
	}
	if (!IsSolved())
	{
		// После корпусът е на мостика (AHelmConsole).
		Hull->SetTarget(GetShownTilt() * DegreesPerMark);
	}
	CreakTime -= DeltaTime;
	if (Hull->GetSpeed() > 0.35 && CreakTime <= 0.f && !CreakSounds.IsEmpty())
	{
		CreakTime = FMath::FRandRange(2.6f, 4.6f);
		const FVector Place = GetActorLocation() + FVector(FMath::FRandRange(-900.0, 0.0), FMath::FRandRange(-380.0, 380.0), 200.0);
		UGameplayStatics::PlaySoundAtLocation(this, CreakSounds[FMath::RandRange(0, CreakSounds.Num() - 1)], Place, FMath::FRandRange(0.7f, 1.f), FMath::FRandRange(0.92f, 1.05f));
	}
	const auto Loop = [](UAudioComponent& Audio, bool bOn, float Volume)
	{
		if (Audio.GetSound() && bOn != Audio.IsPlaying())
		{
			bOn ? Audio.FadeIn(0.35f, Volume) : Audio.FadeOut(0.6f, 0.f);
		}
	};
	const bool bWater = !Orders[0].IsEmpty() || !Orders[1].IsEmpty() || IsEmergency();
	Loop(*PumpLoop, bWater, 1.f);
	Loop(*WaterLoop, bWater || Hull->GetSpeed() > 0.25, 0.8f);
}

FText ABallastConsole::GetStatusText() const
{
	if (IsSolved())
	{
		return GetDoneText();
	}
	if (IsEmergency())
	{
		return FText::Format(LOCTEXT("StatusEmergency", "АВАРИЙНО ИЗРАВНЯВАНЕ: {0} СЕК.\nПОМПИТЕ СЕ ВРЪЩАТ В СРЕДАТА"), FMath::CeilToInt32(EmergencyLeft));
	}
	if (EmergencyWait > 0.f)
	{
		return LOCTEXT("StatusTooFar", "ПОМПИТЕ НЕ СТИГАТ.\nВКЛЮЧВА СЕ АВАРИЙНО ИЗРАВНЯВАНЕ");
	}
	if (IsReleasing())
	{
		return FText::Format(!bLifted || Rule.IsLevel() ? LOCTEXT("StatusRelease", "РАКЕТА {0}: ОСВОБОДЕНА") : LOCTEXT("StatusReleaseTilt", "РАКЕТА {0}: ОСВОБОДЕНА\nИЗРАВНИ НАКЛОНА С ПОМПИТЕ"), Rule.Released.Last());
	}
	if (!Rule.IsLevel())
	{
		return LOCTEXT("StatusTilt", "ИЗРАВНИ НАКЛОНА С ПОМПИТЕ.\nОСВОБОЖДАВАНЕТО Е БЛОКИРАНО");
	}
	if (Selected > 0)
	{
		return Held > 0.f ? FText::Format(LOCTEXT("StatusHolding", "РАКЕТА {0}\nДРЪЖ ОЩЕ {1}"), Selected, FMath::CeilToInt32(HoldTime - Held))
			: FText::Format(LOCTEXT("StatusChosen", "ИЗБРАНА: РАКЕТА {0}\nДРЪЖ ЛОСТА „ОСВОБОДИ“"), Selected);
	}
	TArray<int32> Left;
	for (int32 Missile = 1; Missile <= FBallastRule::MissileCount; ++Missile)
	{
		if (!Rule.Released.Contains(Missile))
		{
			Left.Add(Missile);
		}
	}
	return FText::Format(LOCTEXT("StatusIdle", "НА БОРДА СА РАКЕТИ: {0}\nИЗБЕРИ РАКЕТА"), FText::FromString(FBallastRule::ToText(Left)));
}

FText ABallastConsole::GetTiltText() const
{
	const FVector2D Shown = GetShownTilt();
	const FText X = SideText(0, FMath::RoundToInt32(Shown.X)), Y = SideText(1, FMath::RoundToInt32(Shown.Y));
	if (X.IsEmpty() && Y.IsEmpty())
	{
		return LOCTEXT("TiltNone", "НАКЛОН: 0");
	}
	return FText::Format(LOCTEXT("TiltShown", "ВДИГНАТО: {0}"), X.IsEmpty() ? Y : Y.IsEmpty() ? X : FText::Format(LOCTEXT("TiltBoth", "{0}, {1}"), X, Y));
}

void ABallastConsole::UpdateLook(float DeltaTime)
{
	if (AOuterSea* Sea = GetSea(); Sea && Screen->IsLive() && Sea->GetCamera() >= EOuterCamera::Bow)
	{
		// Горе последно е гледана камера от мостика.
		Sea->SetCamera(EOuterCamera::Sea);
	}
	ShowText(*StatusScreen, GetStatusText());
	ShowText(*TiltScreen, GetTiltText());
	const FVector2D Pump = GetShownPump();
	for (int32 Axis = 0; Axis < 2; ++Axis)
	{
		const FText Side = SideText(Axis, FMath::RoundToInt32(Pump[Axis]));
		ShowText(*PumpScreens[Axis], Side.IsEmpty() ? LOCTEXT("PumpMiddle", "ВОДА: СРЕДА") : FText::Format(LOCTEXT("PumpWater", "ВОДА: {0}"), Side));
	}
	const FVector2D Tilt = GetShownTilt();
	TiltPoint->SetRelativeLocation(FVector(BallastWallX + 3.0, DialY - Tilt.Y * DialMark, DialZ + Tilt.X * DialMark));
	if (PointMaterial)
	{
		PointMaterial->SetVectorParameterValue(TEXT("Color"), Tilt.IsNearlyZero(0.05) ? BallastGreen : BallastRed);
		PointMaterial->SetScalarParameterValue(TEXT("Glow"), 2.5f);
	}
	for (int32 Index = 0; Index < LampMaterials.Num(); ++Index)
	{
		if (UMaterialInstanceDynamic* Lamp = LampMaterials[Index])
		{
			// Жълта: избрана, зелена: на дъното, червена: още е на борда.
			Lamp->SetVectorParameterValue(TEXT("Color"), Rule.Released.Contains(Index + 1) ? BallastGreen : Selected == Index + 1 ? BallastAmber : BallastRed);
			Lamp->SetScalarParameterValue(TEXT("Glow"), 5.f);
		}
	}
}

void ABallastConsole::SaveState(FActorRecord& Record) const
{
	// Освободената ракета се брои за паднала, а започнатото движение на водата за недокоснато.
	FIntPoint Lift = Rule.Lift;
	if (!bLifted)
	{
		Lift += FBallastRule::GetCorner(Rule.Released.Last()) * FBallastRule::LiftPerMissile;
	}
	Record.Numbers = { Lift.X, Lift.Y, Rule.Pump.X, Rule.Pump.Y };
	Record.Numbers.Append(Rule.Released);
}

void ABallastConsole::LoadState(const FActorRecord& Record)
{
	const TArray<int32>& N = Record.Numbers;
	if (N.Num() < 4 || N.Num() > 4 + FBallastRule::MissileCount)
	{
		return;
	}
	Rule = FBallastRule();
	Rule.Lift = FIntPoint(N[0], N[1]);
	Rule.Pump = FIntPoint(N[2], N[3]);
	Rule.Released.Append(N.GetData() + 4, N.Num() - 4);
	Selected = 0;
	ReleaseTime = FReleaseTimeline::End;
	bLifted = true;
	EmergencyLeft = 0.f;
	EmergencyWait = Rule.CanLevel() ? 0.f : EmergencyDelay;
	SavedCount = Rule.IsLevel() ? Rule.Released.Num() : Rule.Released.Num() - 1;
	Orders[0].Reset();
	Orders[1].Reset();
	if (UHullSubsystem* Hull = GetWorld()->GetSubsystem<UHullSubsystem>())
	{
		Hull->Snap(GetShownTilt() * DegreesPerMark);
	}
	UpdateLook(0.f);
}

void ABallastConsole::HandleRestored()
{
	if (Rule.Released.Num() != FBallastRule::MissileCount)
	{
		// Без запис за самия пулт: крайното състояние е същото при всеки ред.
		Rule = FBallastRule();
		for (const int32 Missile : Rule.GetBestOrder())
		{
			Rule.Released.Add(Missile);
			if (AOuterSea* Sea = GetSea())
			{
				Sea->Launch(Missile);
				Sea->FinishRelease();
			}
		}
	}
	Rule.LevelOut();
	EmergencyWait = EmergencyLeft = 0.f;
	SavedCount = Rule.Released.Num();
	ShowCamera(true);
	if (const ANereyCharacter* Hero = GetHero())
	{
		Hero->GetWatch()->SetMessage(GetDoneText());
	}
	UpdateLook(0.f);
}

void ABallastConsole::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	if (!IsSolved())
	{
		UpdateRelease(DeltaTime);
		UpdatePumps(DeltaTime);
		UpdateEmergency(DeltaTime);
		HandleLevel();
	}
	UpdateLever(DeltaTime);
	UpdateHand(DeltaTime);
	UpdateHull(DeltaTime);
	UpdateLook(DeltaTime);
}

#undef LOCTEXT_NAMESPACE
