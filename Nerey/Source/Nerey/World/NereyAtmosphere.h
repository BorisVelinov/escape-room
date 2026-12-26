#pragma once

#include "GameFramework/Actor.h"
#include "Puzzles/PuzzleBase.h"
#include "NereyAtmosphere.generated.h"

class UAudioComponent;
class UExponentialHeightFogComponent;
class UReverbEffect;
class USoundBase;

/**
 * Въздухът и гласът на отсека: дим, далечно боботене и скърцане на корпуса.
 * Когато токът се върне, вентилацията разсейва дима и тръгва бръмченето на машините.
 */
UCLASS()
class NEREY_API ANereyAtmosphere : public AActor, public IPuzzleReceiver
{
	GENERATED_BODY()

public:
	ANereyAtmosphere();

	virtual void Tick(float DeltaTime) override;
	virtual void OnPuzzleResult(EPuzzleResult Result) override;
	virtual void OnPuzzleRestored() override;

	bool HasPower() const { return bPower; }

protected:
	virtual void BeginPlay() override;

	/** Равномерна мъгла във въздуха без ток. */
	UPROPERTY(EditAnywhere, Category = "Air")
	float HazeDensity = 1.6f;

	/** Каква част остава, след като вентилацията изчисти въздуха. */
	UPROPERTY(EditAnywhere, Category = "Air")
	float ClearShare = 0.12f;

	UPROPERTY(EditAnywhere, Category = "Air")
	float ClearingTime = 9.f;

	UPROPERTY(EditAnywhere, Category = "Sound")
	float RumbleVolume = 0.38f;

	UPROPERTY(EditAnywhere, Category = "Sound")
	float HumVolume = 0.45f;

	UPROPERTY(EditAnywhere, Category = "Sound")
	FVector2D CreakPause = FVector2D(14.0, 36.0);

	UPROPERTY(EditDefaultsOnly, Category = "Sound")
	TArray<TObjectPtr<USoundBase>> CreakSounds;

	UPROPERTY(EditDefaultsOnly, Category = "Sound")
	TObjectPtr<UReverbEffect> Reverb;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Air")
	TObjectPtr<UExponentialHeightFogComponent> Fog;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Sound")
	TObjectPtr<UAudioComponent> Rumble;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Sound")
	TObjectPtr<UAudioComponent> Hum;

private:
	bool bPower = false;
	float Clearing = 0.f;
	float NextCreak = 11.f;
};
