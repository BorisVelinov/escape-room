#pragma once

#include "Engine/TriggerBox.h"
#include "EndZone.generated.h"

/** Стои под люка към баластната палуба. Слезе ли играчът тук, прототипът свършва. */
UCLASS()
class NEREY_API AEndZone : public ATriggerBox
{
	GENERATED_BODY()

public:
	virtual void NotifyActorBeginOverlap(AActor* OtherActor) override;
};
