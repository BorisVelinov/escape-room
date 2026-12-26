#include "World/AlarmSpeaker.h"

#include "Components/AudioComponent.h"
#include "Core/CountdownSubsystem.h"
#include "Core/NereySettings.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "Kismet/GameplayStatics.h"

float FAlarmRule::GetVolume(double Elapsed, double Remaining) const
{
	const float Calm = FMath::Lerp(First, Later, static_cast<float>(FMath::Clamp((Elapsed - FirstSeconds) / FadeSeconds, 0.0, 1.0)));
	if (Remaining >= LastSeconds)
	{
		return Calm;
	}
	return FMath::Max(Calm, FMath::Lerp(LastStart, LastEnd, static_cast<float>(1.0 - FMath::Max(Remaining, 0.0) / LastSeconds)));
}

AAlarmSpeaker::AAlarmSpeaker()
{
	PrimaryActorTick.bCanEverTick = true;
	Audio = CreateDefaultSubobject<UAudioComponent>(TEXT("Audio"));
	Audio->bAllowSpatialization = false;
	SetRootComponent(Audio);
}

void AAlarmSpeaker::SetClarity(float Clarity)
{
	// Филтърът се включва тук, защото действа само върху вече пуснат звук.
	Audio->SetLowPassFilterEnabled(Clarity < 1.f);
	// Слухът е логаритмичен: 250 Hz звучи глухо, 16 kHz е чисто.
	Audio->SetLowPassFilterFrequency(250.f * FMath::Pow(64.f, FMath::Clamp(Clarity, 0.f, 1.f)));
}

void AAlarmSpeaker::SettleDown(bool bAtOnce)
{
	bSettled = true;
	if (bAtOnce)
	{
		Volume = GetTargetVolume();
		Audio->SetVolumeMultiplier(Volume);
	}
}

float AAlarmSpeaker::GetTargetVolume() const
{
	const APawn* Player = UGameplayStatics::GetPlayerPawn(this, 0);
	const FVector Place = Player ? Player->GetActorLocation() : FVector::ZeroVector;
	const bool bQuiet = Place.X > QuietRange.X && Place.X < QuietRange.Y && FMath::Abs(Place.Y) < QuietHalfWidth;
	const double Remaining = GetWorld()->GetSubsystem<UCountdownSubsystem>()->GetRemainingSeconds();
	return Rule.GetVolume(UNereySettings::GetGameDurationSeconds() - Remaining, Remaining) * (bQuiet ? QuietShare : 1.f);
}

void AAlarmSpeaker::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	if (!bSettled)
	{
		return;
	}
	const float Target = GetTargetVolume();
	if (Volume != Target)
	{
		// От пълна сила до тиха за около 4 секунди.
		Volume = FMath::FInterpConstantTo(Volume, Target, DeltaTime, 0.19f);
		Audio->SetVolumeMultiplier(Volume);
	}
}
