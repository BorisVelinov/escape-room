#include "Core/CountdownSubsystem.h"

#include "Engine/World.h"
#include "HAL/PlatformTime.h"

void FCountdown::Start(double DurationSeconds)
{
	Remaining = FMath::Max(0.0, DurationSeconds);
	bRunning = Remaining > 0.0;
}

bool FCountdown::Advance(double DeltaSeconds)
{
	if (!bRunning)
	{
		return false;
	}
	Remaining = FMath::Max(0.0, Remaining - FMath::Max(0.0, DeltaSeconds));
	if (Remaining > 0.0)
	{
		return false;
	}
	bRunning = false;
	return true;
}

FString FCountdown::Format(double Seconds)
{
	const int32 Total = FMath::CeilToInt32(FMath::Max(0.0, Seconds) - UE_DOUBLE_KINDA_SMALL_NUMBER);
	return FString::Printf(TEXT("%02d:%02d"), Total / 60, Total % 60);
}

void UCountdownSubsystem::StartCountdown(double DurationSeconds)
{
	Countdown.Start(DurationSeconds);
	LastTickTime = FPlatformTime::Seconds();
}

void UCountdownSubsystem::StopCountdown()
{
	Countdown.Stop();
}

FText UCountdownSubsystem::GetRemainingText() const
{
	return FText::FromString(FCountdown::Format(Countdown.GetRemaining()));
}

void UCountdownSubsystem::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	// Делтата на света се ограничава при забиване, затова мерим истинското време.
	const double Now = FPlatformTime::Seconds();
	const double RealDelta = Now - LastTickTime;
	LastTickTime = Now;

	// Кадърът, в който паузата свършва, също не се брои.
	const bool bPaused = GetWorldRef().IsPaused();
	if (!bPaused && !bWasPaused)
	{
		AdvanceBy(RealDelta);
	}
	bWasPaused = bPaused;
}

void UCountdownSubsystem::AdvanceBy(double DeltaSeconds)
{
	if (Countdown.Advance(DeltaSeconds))
	{
		OnExpired.Broadcast();
	}
}

TStatId UCountdownSubsystem::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UCountdownSubsystem, STATGROUP_Tickables);
}

bool UCountdownSubsystem::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}
