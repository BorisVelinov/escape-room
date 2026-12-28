#pragma once

#include "GameFramework/Actor.h"
#include "DripArea.generated.h"

class UDripComponent;

/** Място, на което капе от тавана. Самите капки са в UDripComponent, нулата е на пода. */
UCLASS()
class NEREY_API ADripArea : public AActor
{
	GENERATED_BODY()

public:
	ADripArea();

protected:
	UPROPERTY(VisibleAnywhere, Category = "Drip")
	TObjectPtr<UDripComponent> Drips;
};
