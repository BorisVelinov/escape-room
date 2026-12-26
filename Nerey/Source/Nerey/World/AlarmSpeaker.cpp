#include "World/AlarmSpeaker.h"

#include "Components/AudioComponent.h"
#include "GameFramework/Pawn.h"
#include "Kismet/GameplayStatics.h"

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

void AAlarmSpeaker::SettleDown()
{
	bSettled = true;
}

void AAlarmSpeaker::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	if (!bSettled)
	{
		return;
	}
	const APawn* Player = UGameplayStatics::GetPlayerPawn(this, 0);
	const FVector Place = Player ? Player->GetActorLocation() : FVector::ZeroVector;
	const bool bQuiet = Place.X > QuietRange.X && Place.X < QuietRange.Y && FMath::Abs(Place.Y) < QuietHalfWidth;
	const float Target = SettledVolume * (bQuiet ? QuietShare : 1.f);
	if (Volume != Target)
	{
		// От пълна сила до тиха за около 4 секунди.
		Volume = FMath::FInterpConstantTo(Volume, Target, DeltaTime, 0.19f);
		Audio->SetVolumeMultiplier(Volume);
	}
}
