#pragma once

#include "GameFramework/GameModeBase.h"
#include "NereyGameMode.generated.h"

UENUM(BlueprintType)
enum class EGamePhase : uint8
{
	WakingUp,
	Playing,
	Finished,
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

	/** Играчът се е изправил: таймерът тръгва. */
	void BeginGame();

	/** Играчът е минал през последната готова врата. */
	void FinishPrototype();

	UFUNCTION(BlueprintPure, Category = "Game")
	EGamePhase GetPhase() const { return Phase; }

	/** Времето в съобщението на часовника се взима от настройките. */
	static FText GetCerberusMessage();

private:
	UFUNCTION()
	void HandleTimeExpired();

	void SetPhase(EGamePhase NewPhase);

	EGamePhase Phase = EGamePhase::WakingUp;
};
