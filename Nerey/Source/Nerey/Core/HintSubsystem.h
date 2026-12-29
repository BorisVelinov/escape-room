#pragma once

#include "Subsystems/WorldSubsystem.h"
#include "HintSubsystem.generated.h"


/** Кога идва всяка подсказка, без зависимост от свят. */
struct NEREY_API FHintRule
{
	static constexpr int32 LevelCount = 3;

	/** Секунди без напредък: лека, ясна, решението. */
	static constexpr double Delays[LevelCount] = { 180.0, 300.0, 420.0 };

	/** 0: още няма, 3: и решението е позволено. */
	static int32 GetLevel(double SecondsWithoutProgress);

	/** Най-късият ред от завъртания до работното налягане, например „А, Б, А, Б“. */
	static FString SolveSteam(int32 Pressure);
};

/**
 * Подсказките на часовника. Играчът ги иска сам с H. Времето без напредък тече с общия таймер, затова паузата не се брои.
 * Напредък е всяка стъпка от списъка: намерени бушони, решена загадка, отключена врата, сложена лента, взета карта за реактора, позната дума, намерен ключ 2, слизане при баласта, всяка освободена ракета, качване на мостика, всеки 300 метра по верния път, качване в кулата.
 */
UCLASS()
class NEREY_API UHintSubsystem : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	/** Стъпките по реда на играта. */
	enum class EStep : uint8 { FindFuses, FusePanel, SafeCode, AccessCard, Valves, Tape, Morse, ReactorCard, ReactorWord, HoldReactor, MissileRoom, LaunchKeys, BallastHatch, ReleaseMissiles, BridgeHatch, SteerAway, CapsuleHatch, Evacuate, Count };

	/** Играчът иска подсказка. bMore: вече гледа една и иска следващата. */
	void Ask(bool bMore);

	/** Какво пише на часовника след Ask. Времето до следващата се обновява само. */
	FText GetText() const;

	/** Има подсказка, която още не е гледана. */
	bool HasNew() const { return GetLevel() > Shown; }

	int32 GetLevel() const;
	int32 GetShown() const { return Shown; }
	EStep GetStep() const { return Step; }

	/** Колко подсказки са ползвани от последното питане насам. */
	int32 TakeUsedCount();
	int32 GetUsedCount() const { return Used; }

	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;

protected:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

private:
	bool IsDone(EStep Which) const;
	FText GetHint(int32 Level) const;
	double GetWaited() const;

	EStep Step = EStep::FindFuses;
	/** Колко е оставало, когато е започнала стъпката. Отрицателно: таймерът още не е тръгнал. */
	double StepStart = -1.0;
	/** Колко ракети са били освободени при последния напредък. */
	int32 Released = 0;
	/** Колко пъти по 300 метра е напреднала подводницата. */
	int32 Sailed = 0;
	int32 Shown = 0;
	int32 Used = 0;
	bool bAnnounced = false;
};
