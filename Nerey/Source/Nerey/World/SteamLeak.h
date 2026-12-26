#pragma once

#include "GameFramework/Actor.h"
#include "Puzzles/PuzzleBase.h"
#include "SteamLeak.generated.h"

class UAudioComponent;
class UBoxComponent;
class UDripComponent;
class ULocalFogVolumeComponent;
class USmokeComponent;
class USoundBase;

/**
 * Спукана тръба: парата прегражда коридора и избутва играча назад, докато загадката не бъде решена.
 * Нулата е на пода под пробива, коридорът е по X, а струята излиза от -Y. Самата тръба е част от модела на коридора.
 */
UCLASS()
class NEREY_API ASteamLeak : public AActor, public IPuzzleReceiver
{
	GENERATED_BODY()

public:
	ASteamLeak();

	virtual void Tick(float DeltaTime) override;
	virtual void OnPuzzleResult(EPuzzleResult Result) override;
	virtual void OnPuzzleRestored() override;

	/** true: парата прегражда пътя. */
	bool IsActive() const { return bActive; }
	/** true: тръбата изпуска силна струя след претоварване. */
	bool IsBursting() const { return BurstTime > 0.f; }
	/** 1: гъста пара, 0: въздухът е чист. */
	float GetThickness() const { return Thickness; }
	/** true: съскането се чува. */
	bool IsHissing() const;

protected:
	virtual void BeginPlay() override;

	/** С каква скорост парата връща играча, в сантиметри в секунда. */
	UPROPERTY(EditAnywhere, Category = "Steam")
	float PushSpeed = 260.f;

	UPROPERTY(EditAnywhere, Category = "Steam")
	float BurstDuration = 3.5f;

	/** За колко секунди въздухът се изчиства след решението. */
	UPROPERTY(EditAnywhere, Category = "Steam")
	float ClearingTime = 9.f;

	/** Плътност на мъглата около пробива. */
	UPROPERTY(EditAnywhere, Category = "Steam")
	float FogDensity = 1.3f;

	UPROPERTY(EditAnywhere, Category = "Steam")
	float HissVolume = 1.f;

	/** Последната въздишка на тръбата, когато налягането се оправи. */
	UPROPERTY(EditDefaultsOnly, Category = "Steam")
	TObjectPtr<USoundBase> StopSound;

	/** Тук парата бута назад. */
	UPROPERTY(VisibleAnywhere, Category = "Steam")
	TObjectPtr<UBoxComponent> PushZone;

	/** Невидима стена в средата: никой не минава, колкото и бързо да тича. */
	UPROPERTY(VisibleAnywhere, Category = "Steam")
	TObjectPtr<UBoxComponent> Barrier;

	/** Мъгла, която лампите осветяват: дава плътността на парата отдалеч. */
	UPROPERTY(VisibleAnywhere, Category = "Steam")
	TObjectPtr<ULocalFogVolumeComponent> Fog;

	/** Валмата през целия коридор. */
	UPROPERTY(VisibleAnywhere, Category = "Steam")
	TObjectPtr<USmokeComponent> Curtain;

	/** Струята от пробива. */
	UPROPERTY(VisibleAnywhere, Category = "Steam")
	TObjectPtr<USmokeComponent> Jet;

	/** Силната струя при претоварване. */
	UPROPERTY(VisibleAnywhere, Category = "Steam")
	TObjectPtr<USmokeComponent> Burst;

	UPROPERTY(VisibleAnywhere, Category = "Steam")
	TObjectPtr<UDripComponent> Drips;

	UPROPERTY(VisibleAnywhere, Category = "Steam")
	TObjectPtr<UAudioComponent> Hiss;

private:
	void PushBack();
	/** Спира струята и освобождава пътя. */
	void Stop();

	bool bActive = true;
	float BurstTime = 0.f;
	float Thickness = 1.f;
};
