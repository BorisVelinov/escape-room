#include "Puzzles/SteamValves.h"

#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Kismet/GameplayStatics.h"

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
	const FVector DialCenter(10.0, 0.0, 34.0);

	const TCHAR* const ValveNames[] = { TEXT("А"), TEXT("Б") };

	float DialAngle(float Value) { return DialStartAngle + DialRange * Value / DialMaximum; }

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
	PuzzleNumber = 3;

	// Гледа по +X, нулата е на стената между двата вентила. Моделите се слагат в BP_SteamValves.
	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));

	const auto MakePart = [this](FName Name, const FVector& Place)
	{
		UStaticMeshComponent* Part = CreateDefaultSubobject<UStaticMeshComponent>(Name);
		Part->SetupAttachment(RootComponent);
		Part->SetRelativeLocation(Place);
		Part->SetMobility(EComponentMobility::Movable);
		Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		return Part;
	};
	Station = MakePart(TEXT("Station"), FVector::ZeroVector);
	Station->SetCollisionProfileName(TEXT("BlockAllDynamic"));
	Station->SetCollisionResponseToChannel(ECC_Pawn, ECR_Ignore);
	Glass = MakePart(TEXT("Glass"), DialCenter + FVector(1.5, 0.0, 0.0));
	Glass->SetCastShadow(false);
	Needle = MakePart(TEXT("Needle"), DialCenter);

	for (int32 Valve = 0; Valve < ValveCount; ++Valve)
	{
		// А е вляво за гледащия.
		UStaticMeshComponent* Wheel = MakePart(*FString::Printf(TEXT("Wheel%d"), Valve), FVector(27.0, Valve == 0 ? 46.0 : -46.0, -18.0));
		Wheels.Add(Wheel);

		USphereComponent* Grip = CreateDefaultSubobject<USphereComponent>(*FString::Printf(TEXT("Grip%d"), Valve));
		Grip->SetupAttachment(Wheel);
		Grip->SetSphereRadius(14.f);
		Grip->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
		Grip->SetCollisionResponseToAllChannels(ECR_Ignore);
		Grip->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
		Grips.Add(Grip);
	}

	Pressure = Rule.Start;
	ShownPressure = Pressure;
	Needle->SetRelativeRotation(FaceSpin(DialAngle(ShownPressure)));
}

UPrimitiveComponent* ASteamValves::GetValvePart(int32 Valve) const { return Grips[Valve]; }

FText ASteamValves::GetInteractionPrompt(const ANereyCharacter& Player, const UPrimitiveComponent* Part) const
{
	const int32 Valve = Grips.IndexOfByKey(Part);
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
	const int32 Valve = Grips.IndexOfByKey(Part);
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
	USoundBase* Sound = JamSound;
	if (!bJammed)
	{
		// Без два еднакви звука един след друг.
		LastTurnSound = TurnSounds.IsEmpty() ? 0 : (LastTurnSound + 1) % TurnSounds.Num();
		Sound = TurnSounds.IsEmpty() ? nullptr : TurnSounds[LastTurnSound].Get();
	}
	UGameplayStatics::PlaySoundAtLocation(this, Sound, Wheels[Valve]->GetComponentLocation(), 1.f, FMath::FRandRange(0.94f, 1.05f));
	return true;
}

void ASteamValves::SetPhase(EPhase NewPhase)
{
	Phase = NewPhase;
	PhaseTime = 0.f;
}

void ASteamValves::HandleRestored()
{
	Pressure = Rule.Working;
	ShownPressure = Pressure;
	UpdateNeedle(0.f);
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
		UGameplayStatics::PlaySoundAtLocation(this, BurstSound, Needle->GetComponentLocation());
		ReportResult(EPuzzleResult::TooHigh);
	}
}

void ASteamValves::UpdateNeedle(float DeltaTime)
{
	ShownPressure = FMath::FInterpTo(ShownPressure, FMath::Min<float>(Pressure, DialPeg), DeltaTime, NeedleSpeed);
	// Докато парата бие, стрелката леко трепти.
	TrembleTime += DeltaTime;
	const float Tremble = IsSolved() ? 0.f : (Phase == EPhase::Blocked ? 0.12f : 0.045f) * FMath::PerlinNoise1D(TrembleTime * 11.f);
	Needle->SetRelativeRotation(FaceSpin(DialAngle(ShownPressure + Tremble)));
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
			Wheels[ActiveValve]->SetRelativeRotation(FaceSpin(WheelAngles[ActiveValve]));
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
	Wheels[ActiveValve]->SetRelativeRotation(FaceSpin(WheelAngles[ActiveValve] + Offset));
}

#undef LOCTEXT_NAMESPACE
