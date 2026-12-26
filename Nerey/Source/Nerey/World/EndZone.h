#pragma once

#include "Engine/TriggerBox.h"
#include "EndZone.generated.h"

/** Стои зад решетката, пред ракетния пулт. Влезе ли играчът тук, прототипът свършва. */
UCLASS()
class NEREY_API AEndZone : public ATriggerBox
{
	GENERATED_BODY()

public:
	virtual void NotifyActorBeginOverlap(AActor* OtherActor) override;
};
