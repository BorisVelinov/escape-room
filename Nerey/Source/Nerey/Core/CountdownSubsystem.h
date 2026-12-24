#pragma once

#include "Subsystems/WorldSubsystem.h"
#include "CountdownSubsystem.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FCountdownExpiredSignature);

/** Чистата логика на обратното броене, без зависимост от свят. */
struct NEREY_API FCountdown
{
	void Start(double DurationSeconds);
	void Stop() { bRunning = false; }

	/** Връща true само веднъж: в момента, в който времето изтече. */
	bool Advance(double DeltaSeconds);

	bool IsRunning() const { return bRunning; }
	double GetRemaining() const { return Remaining; }

	/** „60:00“. Закръгля нагоре, за да се вижда 00:00 само при изтекло време. */
	static FString Format(double Seconds);

private:
	double Remaining = 0.0;
	bool bRunning = false;
};

/** Общият часовник на играта. Тече в реално време и спира на пауза. */
UCLASS()
class NEREY_API UCountdownSubsystem : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	UPROPERTY(BlueprintAssignable, Category = "Countdown")
	FCountdownExpiredSignature OnExpired;

	UFUNCTION(BlueprintCallable, Category = "Countdown")
	void StartCountdown(double DurationSeconds);

	UFUNCTION(BlueprintCallable, Category = "Countdown")
	void StopCountdown();

	UFUNCTION(BlueprintPure, Category = "Countdown")
	double GetRemainingSeconds() const { return Countdown.GetRemaining(); }

	UFUNCTION(BlueprintPure, Category = "Countdown")
	bool IsRunning() const { return Countdown.IsRunning(); }

	UFUNCTION(BlueprintPure, Category = "Countdown")
	FText GetRemainingText() const;

	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;

	/** Отброява и съобщава при изтичане. Отделно от Tick, за да се тества. */
	void AdvanceBy(double DeltaSeconds);

protected:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

private:
	FCountdown Countdown;
	double LastTickTime = 0.0;
	bool bWasPaused = false;

public:
	virtual bool IsTickableWhenPaused() const override { return true; }
};
