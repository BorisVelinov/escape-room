#include "Puzzles/EvacPlan.h"

// Числата по-долу се четат и от Tools/models/plan_signs.py: {{x, y}, {x, y}} на ред с името на листа. След промяна пусни него и теста Nerey.Puzzle9.Plan.
const TArray<FPlanLine>& FEvacPlan::GetFirst()
{
	static const TArray<FPlanLine> First = { // FIRST
		{ { 5, 6 }, { 5, 4 } }, { { 8, 4 }, { 8, 8 } }, { { 10, 6 }, { 11, 6 } }, { { 3, 2 }, { 3, 4 } }, { { 6, 2 }, { 6, 3 } }, { { 9, 2 }, { 9, 3 } },
		{ { 9, 10 }, { 9, 9 } }, { { 3, 10 }, { 3, 8 } }, { { 1, 6 }, { 3, 6 } }, { { 5, 8 }, { 6, 8 } } }; // END
	return First;
}

const TArray<FPlanLine>& FEvacPlan::GetSecond()
{
	static const TArray<FPlanLine> Second = { // SECOND
		{ { 5, 4 }, { 8, 4 } }, { { 8, 8 }, { 10, 8 } }, { { 10, 8 }, { 10, 6 } }, { { 2, 4 }, { 2, 5 } }, { { 2, 5 }, { 3, 5 } }, { { 6, 9 }, { 8, 9 } },
		{ { 6, 9 }, { 6, 10 } }, { { 3, 7 }, { 3, 8 } } }; // END
	return Second;
}

FIntPoint FEvacPlan::GetHatch(int32 Hatch)
{
	static const FIntPoint Places[HatchCount] = { { 3, 2 }, { 6, 2 }, { 9, 2 }, { 11, 6 }, { 9, 10 }, { 3, 10 } }; // HATCHES
	return Places[FMath::Clamp(Hatch, 1, HatchCount) - 1];
}

FIntPoint FEvacPlan::GetStart() { return FIntPoint(5, 6); } // START

FIntPoint FEvacPlan::Apply(const FPlanTurn& Turn, const FIntPoint& Point)
{
	FIntPoint Place = Point - FIntPoint(Middle, Middle);
	if (Turn.bFlipped)
	{
		Place.X = -Place.X;
	}
	for (int32 Quarter = 0; Quarter < Turn.Quarters; ++Quarter)
	{
		Place = FIntPoint(-Place.Y, Place.X);
	}
	return Place + FIntPoint(Middle, Middle);
}

TArray<int32> FEvacPlan::FindHatches(const FPlanTurn& Turn)
{
	// Всяка линия се дели на единични стъпки: така се усеща и пресичане по средата ѝ.
	TArray<FPlanLine> Steps;
	const auto AddLines = [&Steps](const TArray<FPlanLine>& Lines, TFunctionRef<FIntPoint(const FIntPoint&)> Place)
	{
		for (const FPlanLine& Line : Lines)
		{
			const FIntPoint From = Place(Line.From), Way = Place(Line.To) - From;
			const int32 Count = FMath::Max(FMath::Abs(Way.X), FMath::Abs(Way.Y));
			for (int32 Index = 0; Index < Count; ++Index)
			{
				Steps.Add({ From + Way * Index / Count, From + Way * (Index + 1) / Count });
			}
		}
	};
	AddLines(GetFirst(), [](const FIntPoint& Point) { return Point; });
	AddLines(GetSecond(), [&Turn](const FIntPoint& Point) { return Apply(Turn, Point); });

	TArray<FIntPoint> Seen = { GetStart() };
	for (int32 Index = 0; Index < Seen.Num(); ++Index)
	{
		const FIntPoint Now = Seen[Index];
		for (const FPlanLine& Step : Steps)
		{
			if (Step.From == Now)
			{
				Seen.AddUnique(Step.To);
			}
			else if (Step.To == Now)
			{
				Seen.AddUnique(Step.From);
			}
		}
	}
	TArray<int32> Found;
	for (int32 Hatch = 1; Hatch <= HatchCount; ++Hatch)
	{
		if (Seen.Contains(GetHatch(Hatch)))
		{
			Found.Add(Hatch);
		}
	}
	return Found;
}
