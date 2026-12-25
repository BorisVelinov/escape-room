#pragma once

#include "CoreMinimal.h"

/** Записва кога нещо свети и го разчита като морзов код. Не ползва FMorseMessage, за да хване грешка в него. */
struct FMorseListener
{
	void Add(double Time, bool bOn)
	{
		if (bOn == bWasOn)
		{
			return;
		}
		bWasOn = bOn;
		if (bOn)
		{
			Marks.Add({ Time, Time });
		}
		else
		{
			Marks.Last().Value = Time;
		}
	}

	/** Групи от „·“ и „−“, разделени с „/“. Пауза над 1 секунда е нова цифра. */
	FString GetSigns() const
	{
		FString Signs;
		for (int32 Index = 0; Index < Marks.Num(); ++Index)
		{
			if (Index)
			{
				Signs += Marks[Index].Key - Marks[Index - 1].Value > 1.0 ? TEXT("/") : TEXT(" ");
			}
			Signs += Marks[Index].Value - Marks[Index].Key < 0.5 ? TEXT("·") : TEXT("−");
		}
		return Signs;
	}

	/** Начало и край на всяко светване. */
	TArray<TPair<double, double>> Marks;
	bool bWasOn = false;
};
