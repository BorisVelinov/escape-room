#pragma once

#include "GameFramework/Actor.h"
#include "ShaftGauge.generated.h"

class ABallastConsole;
class ULabelComponent;
class UStaticMeshComponent;

/** Прозорчето на ракетна шахта в горния отсек: зад стъклото се вижда ракетата, а след загадка 7 е празно. */
UCLASS()
class NEREY_API AShaftGauge : public AActor
{
	GENERATED_BODY()

public:
	AShaftGauge();

	virtual void Tick(float DeltaTime) override;
	bool IsEmpty() const { return bEmpty; }

protected:
	/** От него се знае кои ракети са освободени. */
	UPROPERTY(EditInstanceOnly, Category = "Shaft")
	TObjectPtr<ABallastConsole> Console;

	/** От 1 до 4. */
	UPROPERTY(EditAnywhere, Category = "Shaft")
	int32 Missile = 1;

	/** Надписът свети, след като токът се върне. */
	UPROPERTY(EditAnywhere, Category = "Shaft")
	int32 PoweredAfterPuzzle = 5;

	/** Повърхността на ракетата зад стъклото. Лицето е по +X. */
	UPROPERTY(VisibleAnywhere, Category = "Shaft")
	TObjectPtr<UStaticMeshComponent> Fill;

	UPROPERTY(VisibleAnywhere, Category = "Shaft")
	TObjectPtr<ULabelComponent> Label;

private:
	bool bEmpty = false;
	bool bPower = false;
};
