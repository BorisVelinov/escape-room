#pragma once

#include "Components/InstancedStaticMeshComponent.h"
#include "DripComponent.generated.h"

/** Капки конденз, които падат от тръбите. Нулата е на пода, капките тръгват от кутията Area. */
UCLASS(ClassGroup = (Nerey), meta = (BlueprintSpawnableComponent))
class NEREY_API UDripComponent : public UInstancedStaticMeshComponent
{
	GENERATED_BODY()

public:
	UDripComponent();

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

protected:
	virtual void BeginPlay() override;

	/** Места, от които капе. */
	UPROPERTY(EditAnywhere, Category = "Drip")
	int32 Count = 26;

	/** Половин размер на мястото, от което капе. */
	UPROPERTY(EditAnywhere, Category = "Drip")
	FVector2D Area = FVector2D(500.0, 72.0);

	/** Височина на тръбите: по средата и до стените. */
	UPROPERTY(EditAnywhere, Category = "Drip")
	FVector2D Height = FVector2D(222.0, 170.0);

	/** Капката изчезва под решетката. */
	UPROPERTY(EditAnywhere, Category = "Drip")
	float EndHeight = -28.f;

	/** Секунди между две капки от едно място. */
	UPROPERTY(EditAnywhere, Category = "Drip")
	FVector2D Pause = FVector2D(0.6, 4.5);

private:
	struct FDrip
	{
		FVector Source;
		/** Секунди от откъсването. Отрицателно: капката още се събира. */
		float Time;
		float Pause;
		float Thickness;
	};

	TArray<FDrip> Drips;
};
