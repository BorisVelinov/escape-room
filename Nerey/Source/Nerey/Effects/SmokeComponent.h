#pragma once

#include "Components/InstancedStaticMeshComponent.h"
#include "SmokeComponent.generated.h"

/** Как изглежда един източник на пара или дим. */
struct FSteamLook
{
	/** Облачета в секунда. */
	float Rate;
	float Life;
	float RiseSpeed;
	/** Ширина в началото и в края. */
	FVector2D Size;
	/** Облачетата се появяват в кутия с такава половин ширина, по осите на актьора. */
	FVector Area;
	/** Накъде тръгват, по осите на актьора. */
	FVector Drift;
	/** Случайна разлика в скоростта. */
	float Spread;
	/** Колко бързо въздухът спира струята. */
	float Drag;
	/** 1: тънък дим, повече: плътна пара. */
	float Density;
};

/** Тънък дим: меки облачета, които се издигат, растат и се разсейват. Винаги са с лице към камерата. */
UCLASS(ClassGroup = (Nerey), meta = (BlueprintSpawnableComponent))
class NEREY_API USmokeComponent : public UInstancedStaticMeshComponent
{
	GENERATED_BODY()

public:
	USmokeComponent();

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	/** Старите облачета се разсейват, нови не се появяват. */
	void Stop() { bEmitting = false; }
	void SetEmitting(bool bNewEmitting) { bEmitting = bNewEmitting; }

	/** 0: нищо ново, 1: пълна сила. */
	void SetRateScale(float Scale) { RateScale = Scale; }

	/** За пара: вика се в конструктора на актьора. */
	void Setup(const FSteamLook& Look);

protected:
	/** Облачета в секунда. */
	UPROPERTY(EditAnywhere, Category = "Smoke")
	float Rate = 2.2f;

	UPROPERTY(EditAnywhere, Category = "Smoke")
	float Life = 6.f;

	UPROPERTY(EditAnywhere, Category = "Smoke")
	float RiseSpeed = 15.f;

	/** Таванът спира дима и той се разстила настрани. */
	UPROPERTY(EditAnywhere, Category = "Smoke")
	float CeilingHeight = 226.f;

	UPROPERTY(EditAnywhere, Category = "Smoke")
	FVector2D Size = FVector2D(9.0, 75.0);

	UPROPERTY(EditAnywhere, Category = "Smoke")
	FVector Area = FVector(2.5);

	UPROPERTY(EditAnywhere, Category = "Smoke")
	FVector Drift = FVector::ZeroVector;

	UPROPERTY(EditAnywhere, Category = "Smoke")
	float Spread = 0.f;

	UPROPERTY(EditAnywhere, Category = "Smoke")
	float Drag = 0.f;

	UPROPERTY(EditAnywhere, Category = "Smoke")
	float Density = 1.f;

private:
	struct FPuff
	{
		FVector Location;
		FVector Velocity;
		float Age;
		float Roll;
		float Seed;
	};

	TArray<FPuff> Puffs;
	float Pending = 0.f;
	float RateScale = 1.f;
	bool bEmitting = true;
};
