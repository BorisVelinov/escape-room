#pragma once

#include "Core/StorySubsystem.h"
#include "GameFramework/GameModeBase.h"
#include "NereyGameMode.generated.h"

UENUM(BlueprintType)
enum class EGamePhase : uint8
{
	WakingUp,
	Playing,
	/** Край на готовата част. */
	Finished,
	/** Избягал е с капсулата. */
	Escaped,
	Lost
};

DECLARE_MULTICAST_DELEGATE_OneParam(FGamePhaseSignature, EGamePhase);

/** Ходът на играта: събуждане, игра, край или загуба. */
UCLASS()
class NEREY_API ANereyGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	ANereyGameMode();

	FGamePhaseSignature OnPhaseChanged;

	/** Играчът се е изправил: таймерът тръгва. RemainingSeconds е от запис, без него времето е цялото. */
	void BeginGame(TOptional<double> RemainingSeconds = {});

	/** Играчът е минал през последната готова врата. */
	void FinishPrototype();

	/** Капсулата се е откачила на толкова километра от ракетите. Важи само след всичките 9 загадки. */
	void Escape(double DistanceKm);

	/** Кой край е стигнат. Има смисъл само при Escaped и Lost. */
	EEnding GetEnding() const { return Ending; }

	UFUNCTION(BlueprintPure, Category = "Game")
	EGamePhase GetPhase() const { return Phase; }

	/** Времето в съобщението на часовника се взима от настройките. */
	static FText GetCerberusMessage();

private:
	UFUNCTION()
	void HandleTimeExpired();

	void SetPhase(EGamePhase NewPhase);

	EGamePhase Phase = EGamePhase::WakingUp;
	EEnding Ending = EEnding::Bad;
};
