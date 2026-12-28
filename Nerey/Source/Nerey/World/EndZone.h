#pragma once

#include "Engine/TriggerBox.h"
#include "EndZone.generated.h"

/** Стои зад люка към капсулата, над мостика. Качи ли се играчът тук, прототипът свършва. */
UCLASS()
class NEREY_API AEndZone : public ATriggerBox
{
	GENERATED_BODY()

public:
	virtual void NotifyActorBeginOverlap(AActor* OtherActor) override;
};
