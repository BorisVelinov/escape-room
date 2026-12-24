#pragma once

#include "GameFramework/Actor.h"
#include "AlarmSpeaker.generated.h"

class UAudioComponent;

/** Алармата в отсека. В началото е глуха, после се избистря и отстъпва назад. */
UCLASS()
class NEREY_API AAlarmSpeaker : public AActor
{
	GENERATED_BODY()

public:
	AAlarmSpeaker();

	/** 0: играчът е в безсъзнание, 1: напълно буден. */
	void SetClarity(float Clarity);

	/** Снижава алармата, за да не пречи на играта. */
	void SettleDown();

protected:
	UPROPERTY(EditAnywhere, Category = "Alarm")
	float SettledVolume = 0.25f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Alarm")
	TObjectPtr<UAudioComponent> Audio;
};
