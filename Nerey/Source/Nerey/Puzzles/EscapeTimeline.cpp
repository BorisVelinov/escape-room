#include "Puzzles/EscapeTimeline.h"

namespace
{
	/** Подът на капсулата в кулата: средата ѝ по X и височината (Tools/models/tower_layout.py). */
	const FVector TubePlace(2620.0, 0.0, 535.0);
	const FVector HullMiddle(200.0, 0.0, 250.0);
	const FVector TowerTop(2560.0, 0.0, 1000.0);
	/** Докъде е стигнала, когато светлините изчезват, спрямо мястото ѝ в кулата. */
	const FVector FarOffset(700.0, 2900.0, 4300.0);

	float Pulse(float Since, float Rise, float Fall)
	{
		return Since < 0.f ? 0.f : Since < Rise ? Since / Rise : FMath::Exp(-(Since - Rise) / Fall);
	}
}

FVector FEscapeTimeline::GetPlace(float Time)
{
	const double Since = FMath::Max(0.f, Time - Boost);
	// Тласъкът я изхвърля рязко, водата я спира и после тя се издига равномерно.
	const double Kick = 650.0 * (1.0 - FMath::Exp(-Since / 1.3));
	const double Share = Since / (Dark - Boost);
	const double Aside = FMath::SmoothStep(0.12, 1.15, Share) * 1.1;
	return TubePlace + FVector(FarOffset.X * Aside, FarOffset.Y * Aside, Kick + FarOffset.Z * FMath::Pow(Share, 1.25));
}

FQuat FEscapeTimeline::GetTurn(float Time)
{
	const FVector Place = GetPlace(Time);
	const double Share = (Time - Boost) / (Dark - Boost);
	const FVector Target = FMath::Lerp(TowerTop, HullMiddle, FMath::SmoothStep(0.2, 0.75, Share));
	const FRotator Way = (Target - Place).Rotation();
	const FQuat Looking = FRotator(Way.Pitch - WindowPitch, Way.Yaw, 0.0).Quaternion();
	// В тръбата стои по осите на корпуса, а се обръща, докато мехурчетата закриват стъклото.
	return FQuat::Slerp(FQuat::Identity, Looking, FMath::SmoothStep(Boost, Boost + 4.f, Time));
}

double FEscapeTimeline::GetDistance(float Time)
{
	return FVector::Dist(GetPlace(Time), HullMiddle) / 100.0;
}

float FEscapeTimeline::GetFoam(float Time)
{
	const float Launch = FMath::SmoothStep(Boost, Boost + 0.5f, Time) * (1.f - FMath::SmoothStep(Clear - 2.2f, Clear + 0.6f, Time));
	const float Surface = FMath::SmoothStep(Breach - 1.6f, Breach - 0.2f, Time) * (1.f - FMath::SmoothStep(Breach, Breach + 1.2f, Time));
	return FMath::Max(Launch, Surface);
}

float FEscapeTimeline::GetDaylight(float Time) { return FMath::Square(FMath::Clamp((Time - Rise) / (Breach - Rise), 0.f, 1.f)); }

float FEscapeTimeline::GetRunoff(float Time) { return Time < Breach ? 0.f : FMath::Exp(-(Time - Breach) / 2.6f); }

float FEscapeTimeline::GetBlast(float Time, bool bBitter)
{
	return FMath::Max(Pulse(Time - Flash, 0.12f, 1.1f), bBitter ? 0.7f * Pulse(Time - SecondFlash, 0.4f, 2.2f) : 0.f);
}

float FEscapeTimeline::GetEyes(float Time)
{
	return Time < Blink ? 1.f : Time < Wake ? 1.f - FMath::SmoothStep(Blink, Blink + 0.9f, Time) : FMath::SmoothStep(Wake, Wake + 0.8f, Time);
}

float FEscapeTimeline::GetTickRate(float Time)
{
	return Time < Breach + 1.f ? 0.f : FMath::Min(22.f, 1.5f * FMath::Exp((Time - Breach - 1.f) * 0.24f));
}
