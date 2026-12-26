#include "Core/NereyGameMode.h"

#include "Core/CountdownSubsystem.h"
#include "Core/NereySettings.h"
#include "Core/SaveSubsystem.h"
#include "Engine/World.h"
#include "Nerey.h"
#include "Player/NereyCharacter.h"
#include "Player/NereyPlayerController.h"

#define LOCTEXT_NAMESPACE "Nerey"

ANereyGameMode::ANereyGameMode()
{
	DefaultPawnClass = ANereyCharacter::StaticClass();
	PlayerControllerClass = ANereyPlayerController::StaticClass();
}

FText ANereyGameMode::GetCerberusMessage()
{
	return FText::Format(LOCTEXT("Cerberus", "ЦЕРБЕР: ИЗСТРЕЛВАНЕ СЛЕД {0} МИН.\nСАМОУНИЩОЖЕНИЕ АКТИВИРАНО"),
		UNereySettings::GetGameDurationMinutes());
}

void ANereyGameMode::BeginGame(TOptional<double> RemainingSeconds)
{
	if (Phase != EGamePhase::WakingUp)
	{
		return;
	}
	UCountdownSubsystem* Countdown = GetWorld()->GetSubsystem<UCountdownSubsystem>();
	Countdown->OnExpired.AddUniqueDynamic(this, &ANereyGameMode::HandleTimeExpired);
	const double Duration = RemainingSeconds.Get(UNereySettings::GetGameDurationSeconds());
	Countdown->StartCountdown(Duration);
	GetWorld()->GetSubsystem<USaveSubsystem>()->BeginTracking(Duration);
	SetPhase(EGamePhase::Playing);
}

void ANereyGameMode::FinishPrototype()
{
	if (Phase == EGamePhase::Playing)
	{
		GetWorld()->GetSubsystem<UCountdownSubsystem>()->StopCountdown();
		SetPhase(EGamePhase::Finished);
	}
}

void ANereyGameMode::Escape(double DistanceKm)
{
	if (Phase == EGamePhase::Playing && GetWorld()->GetSubsystem<UStorySubsystem>()->GetProgress() >= FStoryRules::PuzzleCount)
	{
		GetWorld()->GetSubsystem<UCountdownSubsystem>()->StopCountdown();
		Ending = FStoryRules::ChooseEscapeEnding(DistanceKm);
		SetPhase(EGamePhase::Escaped);
	}
}

void ANereyGameMode::HandleTimeExpired()
{
	if (Phase == EGamePhase::Playing)
	{
		Ending = EEnding::Bad;
		SetPhase(EGamePhase::Lost);
	}
}

void ANereyGameMode::SetPhase(EGamePhase NewPhase)
{
	Phase = NewPhase;
	UE_LOG(LogNerey, Log, TEXT("Phase: %s"), *UEnum::GetValueAsString(Phase));
	OnPhaseChanged.Broadcast(Phase);
}

#undef LOCTEXT_NAMESPACE
