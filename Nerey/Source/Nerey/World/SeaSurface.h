#pragma once

#include "GameFramework/Actor.h"
#include "SeaSurface.generated.h"

class UMaterialInstanceDynamic;
class UStaticMeshComponent;

/** Океанът и небето на зазоряване за края на играта. И двете са в материала M_Dawn върху един купол. Вижда ги само илюминаторът на капсулата. Нулата е на водата. */
UCLASS()
class NEREY_API ASeaSurface : public AActor
{
	GENERATED_BODY()

public:
	ASeaSurface();

	/** bGrey: горчивият край, без слънце. */
	void Show(bool bShown, bool bGrey);
	/** Височината на окото над водата, в метри: вълните се смятат спрямо нея. */
	void SetEyes(double Meters);

protected:
	virtual void BeginPlay() override;

	UPROPERTY(VisibleAnywhere, Category = "Parts")
	TObjectPtr<UStaticMeshComponent> Sky;

private:
	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> Look;
};
