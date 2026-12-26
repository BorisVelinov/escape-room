#pragma once

#include "GameFramework/Actor.h"
#include "AlarmSpeaker.generated.h"

class UAudioComponent;

/** Колко силна е алармата според времето, без зависимост от свят. */
struct NEREY_API FAlarmRule
{
	/** Докато играчът се ориентира. */
	float First = 0.25f;
	/** После отстъпва и се чува само отдалеч. */
	float Later = 0.07f;
	/** Последните 10 минути: от тази сила до най-силната при 00:00. */
	float LastStart = 0.2f;
	float LastEnd = 0.5f;

	static constexpr double FirstSeconds = 180.0;
	static constexpr double FadeSeconds = 60.0;
	static constexpr double LastSeconds = 600.0;

	float GetVolume(double Elapsed, double Remaining) const;
};

/** Алармата в отсека. В началото е глуха, после се избистря и отстъпва назад. */
UCLASS()
class NEREY_API AAlarmSpeaker : public AActor
{
	GENERATED_BODY()

public:
	AAlarmSpeaker();

	/** 0: играчът е в безсъзнание, 1: напълно буден. */
	void SetClarity(float Clarity);

	/** Играчът е буден: силата вече зависи от времето. bAtOnce: без преход, когато играта е заредена от запис. */
	void SettleDown(bool bAtOnce = false);

	virtual void Tick(float DeltaTime) override;
	float GetVolume() const { return Volume; }

protected:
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
	float GetTargetVolume() const;

	FAlarmRule Rule;
	float Volume = 1.f;
	bool bSettled = false;
};
