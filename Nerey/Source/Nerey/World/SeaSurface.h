#pragma once

#include "GameFramework/Actor.h"
#include "SeaSurface.generated.h"

class UMaterialInstanceDynamic;
class UStaticMeshComponent;

/** Океанът и небето на зазоряване за края на играта. Вижда ги само илюминаторът на капсулата. Нулата е на водата. */
UCLASS()
class NEREY_API ASeaSurface : public AActor
{
	GENERATED_BODY()

public:
	ASeaSurface();

	/** bGrey: горчивият край, без слънце. */
	void Show(bool bShown, bool bGrey);

protected:
	virtual void BeginPlay() override;

	UPROPERTY(VisibleAnywhere, Category = "Parts")
	TObjectPtr<UStaticMeshComponent> Sky;

	UPROPERTY(VisibleAnywhere, Category = "Parts")
	TObjectPtr<UStaticMeshComponent> Water;

private:
	UPROPERTY(Transient)
	TArray<TObjectPtr<UMaterialInstanceDynamic>> Looks;
};
