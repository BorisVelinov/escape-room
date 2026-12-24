#pragma once

#include "Components/InstancedStaticMeshComponent.h"
#include "SparkComponent.generated.h"

/** Сноп горещи искри: летят, падат, отскачат от пода и изстиват от бяло към червено. */
UCLASS(ClassGroup = (Nerey), meta = (BlueprintSpawnableComponent))
class NEREY_API USparkComponent : public UInstancedStaticMeshComponent
{
	GENERATED_BODY()

public:
	USparkComponent();

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	/** Direction е в света. Spread е ъгълът на конуса в градуси. */
	void Burst(int32 Count, const FVector& Direction, float Spread, float Speed);

	bool IsBurning() const { return !Sparks.IsEmpty(); }

protected:
	UPROPERTY(EditAnywhere, Category = "Sparks")
	float FloorHeight = 0.4f;

private:
	struct FSpark
	{
		FVector Location;
		FVector Velocity;
		float Age;
		float Life;
		float Thickness;
	};

	void Refresh();

	TArray<FSpark> Sparks;
};
