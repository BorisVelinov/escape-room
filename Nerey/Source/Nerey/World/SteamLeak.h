#pragma once

#include "GameFramework/Actor.h"
#include "Puzzles/PuzzleBase.h"
#include "SteamLeak.generated.h"

class UBoxComponent;
class USmokeComponent;
class UStaticMeshComponent;

/** Спукана тръба: парата прегражда коридора и избутва играча назад, докато загадката не бъде решена. Тече по +X. */
UCLASS()
class NEREY_API ASteamLeak : public AActor, public IPuzzleReceiver
{
	GENERATED_BODY()

public:
	ASteamLeak();

	virtual void Tick(float DeltaTime) override;
	virtual void OnPuzzleResult(EPuzzleResult Result) override;

	/** true: парата прегражда пътя. */
	bool IsActive() const { return bActive; }
	/** true: тръбата изпуска силна струя след претоварване. */
	bool IsBursting() const { return BurstTime > 0.f; }

protected:
	/** С каква скорост парата връща играча, в сантиметри в секунда. */
	UPROPERTY(EditAnywhere, Category = "Steam")
	float PushSpeed = 260.f;

	UPROPERTY(EditAnywhere, Category = "Steam")
	float BurstDuration = 3.5f;

	/** Тук парата бута назад. */
	UPROPERTY(VisibleAnywhere, Category = "Steam")
	TObjectPtr<UBoxComponent> PushZone;

	/** Невидима стена в средата: никой не минава, колкото и бързо да тича. */
	UPROPERTY(VisibleAnywhere, Category = "Steam")
	TObjectPtr<UBoxComponent> Barrier;

	UPROPERTY(VisibleAnywhere, Category = "Steam")
	TObjectPtr<UStaticMeshComponent> Pipe;

	/** Плътната завеса през целия коридор. */
	UPROPERTY(VisibleAnywhere, Category = "Steam")
	TObjectPtr<USmokeComponent> Curtain;

	/** Струята от пробива. */
	UPROPERTY(VisibleAnywhere, Category = "Steam")
	TObjectPtr<USmokeComponent> Jet;

	/** Силната струя при претоварване. */
	UPROPERTY(VisibleAnywhere, Category = "Steam")
	TObjectPtr<USmokeComponent> Burst;

private:
	bool bActive = true;
	float BurstTime = 0.f;
};
