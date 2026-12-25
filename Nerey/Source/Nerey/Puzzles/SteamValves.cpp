#include "Puzzles/SteamValves.h"

#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Kismet/GameplayStatics.h"
#include "UI/LabelComponent.h"
#include "UObject/ConstructorHelpers.h"

#define LOCTEXT_NAMESPACE "Nerey"

namespace
{
	constexpr float ValveTurnTime = 1.1f;
	constexpr float ValveTurnAngle = 180.f;
	constexpr float ValveJamTime = 0.9f;
	/** Колко бързо стрелката настига налягането. */
	constexpr float NeedleSpeed = 4.f;

	/** Скалата е от 0 до 12, от долу вляво по часовниковата стрелка. Над нея стрелката опира в края. */
	constexpr int32 DialMaximum = 12;
	constexpr float DialPeg = 12.5f;
	constexpr float DialStartAngle = -135.f;
	constexpr float DialRange = 270.f;
	constexpr float DialRadius = 24.f;
	const FVector DialCenter(10.0, 0.0, 34.0);

	const TCHAR* const ValveNames[] = { TEXT("А"), TEXT("Б") };

	float DialAngle(float Value) { return DialStartAngle + DialRange * Value / DialMaximum; }

	/** Точка по циферблата. Гледащият срещу +X има +Y от лявата си страна. */
	FVector DialPoint(float Value, float Radius)
	{
		const float Angle = FMath::DegreesToRadians(DialAngle(Value));
		return DialCenter + FVector(0.0, -FMath::Sin(Angle) * Radius, FMath::Cos(Angle) * Radius);
	}

	/** Завъртане по часовниковата стрелка за гледащия отпред. */
	FRotator FaceSpin(float Degrees) { return FRotator(0.0, 0.0, -Degrees); }
}

EValveTurn FSteamRule::Turn(int32& Pressure, int32 Step) const
{
	const int32 Next = Pressure + Step;
	if (Next < 0)
	{
		return EValveTurn::Jammed;
	}
	Pressure = Next;
	return Next > Maximum ? EValveTurn::Burst : Next == Working ? EValveTurn::Solved : EValveTurn::Changed;
}

ASteamValves::ASteamValves()
{
	PrimaryActorTick.bCanEverTick = true;
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeFinder(TEXT("/Engine/BasicShapes/Cube.Cube"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CylinderFinder(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));

	// Гледа по +X, нулата е на стената между двата вентила.
	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));

	const auto MakePart = [this](FName Name, USceneComponent* Parent, UStaticMesh* Mesh, const FVector& Center, const FVector& Size, const FRotator& Turn = FRotator::ZeroRotator)
	{
		UStaticMeshComponent* Part = CreateDefaultSubobject<UStaticMeshComponent>(Name);
		Part->SetupAttachment(Parent);
		Part->SetStaticMesh(Mesh);
		Part->SetRelativeLocationAndRotation(Center, Turn);
		Part->SetRelativeScale3D(Size / 100.0);
		Part->SetMobility(EComponentMobility::Movable);
		Part->SetCollisionProfileName(TEXT("BlockAllDynamic"));
		Part->SetCollisionResponseToChannel(ECC_Pawn, ECR_Ignore);
		return Part;
	};
	UStaticMesh* Cube = CubeFinder.Object;
	UStaticMesh* Cylinder = CylinderFinder.Object;
	// Цилиндърът е изправен. Така оста му сочи към играча.
	const FRotator Facing(-90.0, 0.0, 0.0);

	Pipe = MakePart(TEXT("Pipe"), RootComponent, Cylinder, FVector(6.0, 0.0, -18.0), FVector(8.0, 8.0, 150.0), FRotator(0.0, 0.0, 90.0));

	Rim = MakePart(TEXT("Rim"), RootComponent, Cylinder, DialCenter + FVector(-5.0, 0.0, 0.0), FVector(DialRadius * 2.0 + 6.0, DialRadius * 2.0 + 6.0, 9.0), Facing);
	Dial = MakePart(TEXT("Dial"), RootComponent, Cylinder, DialCenter + FVector(-0.4, 0.0, 0.0), FVector(DialRadius * 2.0, DialRadius * 2.0, 0.8), Facing);
	for (int32 Value = 0; Value <= DialMaximum; ++Value)
	{
		const bool bNumbered = Value % 2 == 0;
		Ticks.Add(MakePart(*FString::Printf(TEXT("Tick%d"), Value), RootComponent, Cube, DialPoint(Value, DialRadius - (bNumbered ? 3.0 : 2.2)) + FVector(0.15, 0.0, 0.0),
			FVector(0.3, bNumbered ? 0.9 : 0.5, bNumbered ? 4.0 : 2.4), FaceSpin(DialAngle(Value))));
		if (bNumbered)
		{
			ULabelComponent* Number = CreateDefaultSubobject<ULabelComponent>(*FString::Printf(TEXT("Number%d"), Value));
			Number->SetupAttachment(RootComponent);
			Number->SetRelativeLocation(DialPoint(Value, DialRadius - 8.5) + FVector(0.2, 0.0, 0.0));
			Number->Setup(FVector2D(6.4, 4.6), 44.f);
			Number->Text = FText::AsNumber(Value);
			Numbers.Add(Number);
		}
	}

	NeedlePivot = CreateDefaultSubobject<USceneComponent>(TEXT("NeedlePivot"));
	NeedlePivot->SetupAttachment(RootComponent);
	NeedlePivot->SetRelativeLocation(DialCenter + FVector(1.2, 0.0, 0.0));
	Needle = MakePart(TEXT("Needle"), NeedlePivot, Cube, FVector(0.0, 0.0, 4.5), FVector(0.5, 1.3, 16.0));

	PlateBoard = MakePart(TEXT("PlateBoard"), RootComponent, Cube, FVector(9.5, 0.0, -3.0), FVector(1.0, 48.0, 12.0));
	Plate = CreateDefaultSubobject<ULabelComponent>(TEXT("Plate"));
	Plate->SetupAttachment(RootComponent);
	Plate->SetRelativeLocation(FVector(10.15, 0.0, -3.0));
	Plate->Setup(FVector2D(46.0, 10.0), 44.f);
	Plate->Text = LOCTEXT("GaugePlate", "РАБОТНО НАЛЯГАНЕ: 6.\nМАКСИМУМ: 10");

	for (int32 Valve = 0; Valve < ValveCount; ++Valve)
	{
		// А е вляво за гледащия.
		const double Side = Valve == 0 ? 46.0 : -46.0;
		USceneComponent* Pivot = CreateDefaultSubobject<USceneComponent>(*FString::Printf(TEXT("Valve%d"), Valve));
		Pivot->SetupAttachment(RootComponent);
		Pivot->SetRelativeLocation(FVector(15.0, Side, -18.0));
		ValvePivots.Add(Pivot);
		Wheels.Add(MakePart(*FString::Printf(TEXT("Wheel%d"), Valve), Pivot, Cylinder, FVector::ZeroVector, FVector(26.0, 26.0, 3.0), Facing));
		// Без ръкохватка кръглото колело не личи, че се върти.
		Spokes.Add(MakePart(*FString::Printf(TEXT("Spoke%d"), Valve), Pivot, Cube, FVector(1.8, 0.0, 6.5), FVector(2.0, 4.0, 12.0)));

		ULabelComponent* Label = CreateDefaultSubobject<ULabelComponent>(*FString::Printf(TEXT("ValveLabel%d"), Valve));
		Label->SetupAttachment(RootComponent);
		Label->SetRelativeLocation(FVector(10.2, Side, 6.0));
		Label->Setup(FVector2D(22.0, 13.0), 90.f);
		// В табелата минусът е истински, не тире.
		Label->Text = FText::FromString(FString::Printf(TEXT("%s  %s%d"), ValveNames[Valve], Steps[Valve] < 0 ? TEXT("−") : TEXT("+"), FMath::Abs(Steps[Valve])));
		ValveLabels.Add(Label);
	}

	Pressure = Rule.Start;
	ShownPressure = Pressure;
	NeedlePivot->SetRelativeRotation(FaceSpin(DialAngle(ShownPressure)));
}

UPrimitiveComponent* ASteamValves::GetValvePart(int32 Valve) const { return Wheels[Valve]; }

FText ASteamValves::GetInteractionPrompt(const ANereyCharacter& Player, const UPrimitiveComponent* Part) const
{
	int32 Valve = Wheels.IndexOfByKey(Part);
	Valve = Valve == INDEX_NONE ? Spokes.IndexOfByKey(Part) : Valve;
	if (Valve == INDEX_NONE || IsSolved())
	{
		return FText::GetEmpty();
	}
	switch (Phase)
	{
	case EPhase::Jammed: return Valve == ActiveValve ? LOCTEXT("ValveJammed", "Вентилът заяжда") : FText::GetEmpty();
	case EPhase::Blocked: return LOCTEXT("ValveBlocked", "Вентилът е блокирал");
	case EPhase::Turning: return FText::GetEmpty();
	default: return FText::Format(LOCTEXT("ValveTurn", "Завърти вентил {0}"), FText::FromString(ValveNames[Valve]));
	}
}

void ASteamValves::Interact(ANereyCharacter& Player, UPrimitiveComponent* Part)
{
	int32 Valve = Wheels.IndexOfByKey(Part);
	Valve = Valve == INDEX_NONE ? Spokes.IndexOfByKey(Part) : Valve;
	if (Valve != INDEX_NONE)
	{
		TurnValve(Valve);
	}
}

bool ASteamValves::TurnValve(int32 Valve)
{
	if (IsSolved() || Phase != EPhase::Ready || !Steps.IsValidIndex(Valve) || Valve >= ValveCount)
	{
		return false;
	}
	ActiveValve = Valve;
	Outcome = Rule.Turn(Pressure, Steps[Valve]);
	const bool bJammed = Outcome == EValveTurn::Jammed;
	SetPhase(bJammed ? EPhase::Jammed : EPhase::Turning);
	UGameplayStatics::PlaySoundAtLocation(this, bJammed ? JamSound : TurnSound, Wheels[Valve]->GetComponentLocation());
	return true;
}

void ASteamValves::SetPhase(EPhase NewPhase)
{
	Phase = NewPhase;
	PhaseTime = 0.f;
}

void ASteamValves::FinishTurn()
{
	SetPhase(EPhase::Ready);
	if (Outcome == EValveTurn::Solved)
	{
		ReportResult(EPuzzleResult::Solved);
	}
	else if (Outcome == EValveTurn::Burst)
	{
		SetPhase(EPhase::Blocked);
		Pressure = Rule.Start;
		UGameplayStatics::PlaySoundAtLocation(this, BurstSound, Dial->GetComponentLocation());
		ReportResult(EPuzzleResult::TooHigh);
	}
}

void ASteamValves::UpdateNeedle(float DeltaTime)
{
	ShownPressure = FMath::FInterpTo(ShownPressure, FMath::Min<float>(Pressure, DialPeg), DeltaTime, NeedleSpeed);
	NeedlePivot->SetRelativeRotation(FaceSpin(DialAngle(ShownPressure)));
}

void ASteamValves::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	PhaseTime += DeltaTime;
	UpdateNeedle(DeltaTime);

	const float Direction = Steps[ActiveValve] > 0 ? 1.f : -1.f;
	float Offset = 0.f;
	if (Phase == EPhase::Turning)
	{
		const float Share = FMath::Min(PhaseTime / ValveTurnTime, 1.f);
		Offset = Direction * FMath::InterpEaseInOut(0.f, ValveTurnAngle, Share, 2.f);
		if (Share >= 1.f)
		{
			WheelAngles[ActiveValve] = FMath::Fmod(WheelAngles[ActiveValve] + Offset, 360.f);
			Offset = 0.f;
			ValvePivots[ActiveValve]->SetRelativeRotation(FaceSpin(WheelAngles[ActiveValve]));
			FinishTurn();
			return;
		}
	}
	else if (Phase == EPhase::Jammed)
	{
		// Мръдва малко, трепва и се връща.
		const float Share = FMath::Min(PhaseTime / ValveJamTime, 1.f);
		Offset = Direction * 9.f * FMath::Sin(Share * UE_PI) * (0.75f + 0.25f * FMath::Sin(PhaseTime * 60.f));
		if (Share >= 1.f)
		{
			Offset = 0.f;
			SetPhase(EPhase::Ready);
		}
	}
	else if (Phase == EPhase::Blocked && PhaseTime >= BlockDuration)
	{
		SetPhase(EPhase::Ready);
	}
	ValvePivots[ActiveValve]->SetRelativeRotation(FaceSpin(WheelAngles[ActiveValve] + Offset));
}

#undef LOCTEXT_NAMESPACE
