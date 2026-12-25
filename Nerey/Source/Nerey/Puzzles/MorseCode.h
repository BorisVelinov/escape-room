#pragma once

#include "CoreMinimal.h"

/** Цифри в морзов код с точно време, без зависимост от свят. Съобщението се повтаря безкрай. */
class NEREY_API FMorseMessage
{
public:
	// Всички времена са в секунди.
	static constexpr double DotTime = 0.25;
	static constexpr double DashTime = 0.75;
	static constexpr double MarkGap = 0.25;
	static constexpr double DigitGap = 2.0;
	static constexpr double RepeatGap = 4.0;

	struct FMark
	{
		double Start;
		double End;
		bool bDash;
	};

	explicit FMorseMessage(const FString& Digits);

	/** Всяка цифра е от пет знака. */
	static bool IsDash(int32 Digit, int32 Mark);
	/** Както е на таблицата: „− − · · ·“. */
	static FString Describe(int32 Digit);

	/** Кой знак звучи в момента или INDEX_NONE в пауза. */
	int32 FindMark(double Time) const;
	const TArray<FMark>& GetMarks() const { return Marks; }
	double GetPeriod() const { return Period; }

private:
	TArray<FMark> Marks;
	double Period = 0.0;
};

/** Копчето „ФИЛТЪР“: колко се чува записът през шума. */
struct NEREY_API FTapeFilter
{
	static constexpr int32 Positions = 5;

	/** 0: само шум, 1: напълно ясно. Position е от 1 до 5. */
	static float GetClarity(int32 Position);

	/** Шумът закрива ли сигнала точно сега. На ясната позиция никога. */
	static bool IsDisturbed(double Time, int32 Position);

	/** Свети ли лампичката: на ясната позиция точно в ритъма, на другите неравномерно. */
	static bool IsLampOn(bool bTone, double Time, int32 Position);
};
