#pragma once

#include "GameFramework/Actor.h"
#include "MissileHall.generated.h"

class UAudioComponent;
class UReverbEffect;
class USmokeComponent;

/** Въздухът на ракетния отсек: дълбоко бръмчене, след като токът се върне, дълго метално ехо и лек дим изпод решетките. */
UCLASS()
class NEREY_API AMissileHall : public AActor
{
	GENERATED_BODY()

public:
	AMissileHall();

	virtual void Tick(float DeltaTime) override;
	bool IsHumming() const;
	/** Играчът е в отсека и ехото е негово. */
	bool IsEchoing() const { return bEcho; }

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;

	UPROPERTY(EditAnywhere, Category = "Hall")
	int32 PoweredAfterPuzzle = 5;

	/** Половината размер на отсека около актьора. Вътре ехото е дълго. */
	UPROPERTY(EditAnywhere, Category = "Hall")
	FVector HalfSize = FVector(600.0, 500.0, 300.0);

	UPROPERTY(EditDefaultsOnly, Category = "Sound")
	TObjectPtr<UReverbEffect> Echo;

	UPROPERTY(EditAnywhere, Category = "Sound")
	float HumVolume = 0.8f;

	UPROPERTY(VisibleAnywhere, Category = "Sound")
	TObjectPtr<UAudioComponent> Hum;

	UPROPERTY(VisibleAnywhere, Category = "Air")
	TObjectPtr<USmokeComponent> Mist;

private:
	void HandleProgress(int32 Progress);

	bool bEcho = false;
};
