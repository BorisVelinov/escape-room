#include "World/AlarmSpeaker.h"

#include "Components/AudioComponent.h"

AAlarmSpeaker::AAlarmSpeaker()
{
	Audio = CreateDefaultSubobject<UAudioComponent>(TEXT("Audio"));
	Audio->bAllowSpatialization = false;
	Audio->SetLowPassFilterEnabled(true);
	SetRootComponent(Audio);
}

void AAlarmSpeaker::SetClarity(float Clarity)
{
	// Слухът е логаритмичен: 250 Hz звучи глухо, 16 kHz е чисто.
	Audio->SetLowPassFilterFrequency(250.f * FMath::Pow(64.f, FMath::Clamp(Clarity, 0.f, 1.f)));
}

void AAlarmSpeaker::SettleDown()
{
	Audio->AdjustVolume(4.f, SettledVolume);
}
