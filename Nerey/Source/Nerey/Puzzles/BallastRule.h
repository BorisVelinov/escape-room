#pragma once

#include "CoreMinimal.h"

/** Правилото на загадка 7, без зависимост от свят. Числата са от docs/GDD.md. Навсякъде X е нос–кърма (плюс: нос), Y е ляво–дясно (плюс: дясно). */
struct NEREY_API FBallastRule
{
	static constexpr int32 MissileCount = 4;
	/** С толкова деления се вдига ъгълът на освободената ракета. */
	static constexpr int32 LiftPerMissile = 2;
	/** Толкова деления стига всяка помпа от средата. */
	static constexpr int32 PumpLimit = 2;

	/** Колко е вдигнат корпусът от освободените ракети. */
	FIntPoint Lift = FIntPoint::ZeroValue;
	/** Къде е водата: тя натиска тази страна надолу. */
	FIntPoint Pump = FIntPoint::ZeroValue;
	/** Освободените ракети, по реда им. */
	TArray<int32> Released;

	/** Ъгълът на шахтата: 1 нос-ляво, 2 нос-дясно, 3 кърма-ляво, 4 кърма-дясно. */
	static FIntPoint GetCorner(int32 Missile) { return FIntPoint(Missile <= 2 ? 1 : -1, Missile % 2 == 0 ? 1 : -1); }

	/** Коя страна е вдигната и с колко деления. */
	FIntPoint GetTilt() const { return Lift - Pump; }
	bool IsLevel() const { return GetTilt() == FIntPoint::ZeroValue; }
	/** false: помпите не стигат и трябва аварийно изравняване. */
	bool CanLevel() const { return FMath::Abs(Lift.X) <= PumpLimit && FMath::Abs(Lift.Y) <= PumpLimit; }
	bool IsDone() const { return Released.Num() == MissileCount && IsLevel(); }

	/** Само при два нулеви наклона. */
	bool CanRelease(int32 Missile) const { return Missile >= 1 && Missile <= MissileCount && IsLevel() && !Released.Contains(Missile); }
	bool Release(int32 Missile);

	/** Axis 0: нос–кърма, 1: ляво–дясно. Way +1: водата отива към носа или надясно. */
	bool CanPump(int32 Axis, int32 Way) const { return FMath::Abs(Pump[Axis] + Way) <= PumpLimit; }
	bool MovePump(int32 Axis, int32 Way);

	/** Аварийното изравняване: наклонът и помпите са в средата. */
	void LevelOut() { Lift = Pump = FIntPoint::ZeroValue; }

	/** Колко аварийни изравнявания иска този ред оттук нататък. INDEX_NONE: редът не е възможен. */
	int32 CountEmergencies(const TArray<int32>& Order) const;

	/** Най-добрият ред за останалите ракети. */
	TArray<int32> GetBestOrder() const;

	/** „1, 4, 2, 3“. */
	static FString ToText(const TArray<int32>& Order);
};

/** Кога какво става след освобождаване на ракета, в секунди. По него вървят пултът и външната сцена. */
struct FReleaseTimeline
{
	/** Капакът се отваря бавно. */
	static constexpr float HatchOpen = 4.f;
	/** Въздухът изтласква ракетата. */
	static constexpr float Eject = 4.5f;
	/** Ракетата е навън и корпусът тръгва нагоре. */
	static constexpr float Lift = 6.f;
	/** Извън шахтата е и започва да пада встрани. */
	static constexpr float Free = 8.5f;
	/** Екранът минава на камерата към дъното. */
	static constexpr float SeaCamera = 16.f;
	static constexpr float Impact = 23.f;
	static constexpr float End = 27.f;
};
