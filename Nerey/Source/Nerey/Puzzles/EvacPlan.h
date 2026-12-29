#pragma once

#include "CoreMinimal.h"

/** Линия от плана в деления: 13 x 13 възела, X надясно, Y надолу. */
struct FPlanLine
{
	FIntPoint From;
	FIntPoint To;
};

/** Как лежи вторият лист върху първия: колко пъти е завъртян на 90 градуса и дали е обърнат. */
struct FPlanTurn
{
	int32 Quarters = 0;
	bool bFlipped = false;

	bool operator==(const FPlanTurn& Other) const { return Quarters == Other.Quarters && bFlipped == Other.bFlipped; }
};

/**
 * Планът за евакуация от загадка 9, без зависимост от свят. Двата листа са части от една схема на площадката.
 * Линиите са само в EvacPlan.cpp: оттам ги чете и Tools/models/plan_signs.py, който рисува листата.
 */
struct NEREY_API FEvacPlan
{
	static constexpr int32 HatchCount = 6;
	/** Този люк води към капсулата. */
	static constexpr int32 RightHatch = 4;
	static constexpr int32 Middle = 6;

	static const TArray<FPlanLine>& GetFirst();
	static const TArray<FPlanLine>& GetSecond();
	/** Hatch е от 1 до 6. */
	static FIntPoint GetHatch(int32 Hatch);
	static FIntPoint GetStart();

	/** Къде отива точка от втория лист: първо се обръща, после се върти по часовника. */
	static FIntPoint Apply(const FPlanTurn& Turn, const FIntPoint& Point);
	/** До кои люкове стига линията от стълбата. Два листа, наложени грешно, не водят доникъде. */
	static TArray<int32> FindHatches(const FPlanTurn& Turn);
	static bool IsMatch(const FPlanTurn& Turn) { return FindHatches(Turn) == TArray<int32>({ RightHatch }); }
	/** Както вторият лист излиза от ръката на играча. */
	static FPlanTurn GetFirstTurn() { return { 2, true }; }
};
