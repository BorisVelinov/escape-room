#pragma once

#include "GameFramework/Actor.h"
#include "Puzzles/PuzzleBase.h"
#include "SparkSource.generated.h"

class UPointLightComponent;
class USmokeComponent;
class USoundBase;
class USparkComponent;

/** Повредена кутия или кабел: пуши и от време на време пуска искри, докато токът не бъде върнат както трябва. */
UCLASS()
class NEREY_API ASparkSource : public AActor, public IPuzzleReceiver
{
	GENERATED_BODY()

public:
	ASparkSource();

	virtual void Tick(float DeltaTime) override;
	virtual void OnPuzzleResult(EPuzzleResult Result) override;
	virtual void OnPuzzleRestored() override;

	bool IsActive() const { return bActive; }

protected:
	UPROPERTY(EditAnywhere, Category = "Sparks")
	FVector2D Pause = FVector2D(2.0, 7.0);

	UPROPERTY(EditAnywhere, Category = "Sparks")
	float LightIntensity = 5.f;

	UPROPERTY(EditDefaultsOnly, Category = "Sparks")
	TArray<TObjectPtr<USoundBase>> Sounds;

	UPROPERTY(VisibleAnywhere, Category = "Sparks")
	TObjectPtr<USparkComponent> Sparks;

	UPROPERTY(VisibleAnywhere, Category = "Sparks")
	TObjectPtr<USmokeComponent> Smoke;

	UPROPERTY(VisibleAnywhere, Category = "Sparks")
	TObjectPtr<UPointLightComponent> Light;

private:
	void Spark();

	bool bActive = true;
	float NextSpark = 1.5f;
	float Flash = 0.f;
	/** Няколко бързи пукота един след друг, както при истинска дъга. */
	int32 Repeats = 0;
};
