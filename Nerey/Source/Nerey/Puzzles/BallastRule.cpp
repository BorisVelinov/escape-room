#include "Puzzles/BallastRule.h"

bool FBallastRule::Release(int32 Missile)
{
	if (!CanRelease(Missile))
	{
		return false;
	}
	Released.Add(Missile);
	Lift += GetCorner(Missile) * LiftPerMissile;
	return true;
}

bool FBallastRule::MovePump(int32 Axis, int32 Way)
{
	if (!CanPump(Axis, Way))
	{
		return false;
	}
	Pump[Axis] += Way;
	return true;
}

int32 FBallastRule::CountEmergencies(const TArray<int32>& Order) const
{
	FBallastRule State = *this;
	int32 Count = 0;
	const auto Balance = [&State, &Count]
	{
		if (State.CanLevel())
		{
			State.Pump = State.Lift;
			return;
		}
		++Count;
		State.LevelOut();
	};
	Balance();
	for (const int32 Missile : Order)
	{
		if (!State.Release(Missile))
		{
			return INDEX_NONE;
		}
		Balance();
	}
	return Count;
}

TArray<int32> FBallastRule::GetBestOrder() const
{
	TArray<int32> Best, Order;
	int32 BestCount = MAX_int32;
	// От всички редове печели първият с най-малко аварийни изравнявания: за ново начало това е 1, 4, 2, 3.
	TFunction<void()> Try = [&]
	{
		if (Released.Num() + Order.Num() == MissileCount)
		{
			if (const int32 Count = CountEmergencies(Order); Count != INDEX_NONE && Count < BestCount)
			{
				BestCount = Count;
				Best = Order;
			}
			return;
		}
		for (int32 Missile = 1; Missile <= MissileCount; ++Missile)
		{
			if (!Released.Contains(Missile) && !Order.Contains(Missile))
			{
				Order.Add(Missile);
				Try();
				Order.Pop();
			}
		}
	};
	Try();
	return Best;
}

FString FBallastRule::ToText(const TArray<int32>& Order)
{
	return FString::JoinBy(Order, TEXT(", "), [](int32 Missile) { return FString::FromInt(Missile); });
}
