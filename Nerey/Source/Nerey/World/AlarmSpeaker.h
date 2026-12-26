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

	virtual void Tick(float DeltaTime) override;
	float GetVolume() const { return Volume; }

protected:
	UPROPERTY(EditAnywhere, Category = "Alarm")
	float SettledVolume = 0.25f;

	/** Между тези X е радиорубката: там алармата е по-тиха, за да се чува записът. */
	UPROPERTY(EditAnywhere, Category = "Alarm")
	FVector2D QuietRange = FVector2D::ZeroVector;

	/** Радиорубката е около средата на корпуса. По-встрани е обходният проход, там алармата е обикновена. */
	UPROPERTY(EditAnywhere, Category = "Alarm")
	float QuietHalfWidth = 130.f;

	UPROPERTY(EditAnywhere, Category = "Alarm")
	float QuietShare = 0.3f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Alarm")
	TObjectPtr<UAudioComponent> Audio;

private:
	float Volume = 1.f;
	bool bSettled = false;
};
