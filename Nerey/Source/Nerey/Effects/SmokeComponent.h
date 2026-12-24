#pragma once

#include "Components/InstancedStaticMeshComponent.h"
#include "SmokeComponent.generated.h"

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
	bool bEmitting = true;
};
