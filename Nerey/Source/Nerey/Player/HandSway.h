#pragma once

#include "GameFramework/Actor.h"
#include "GameFramework/Controller.h"
#include "GameFramework/Pawn.h"

/** Живото движение на вдигната ръка: дишане, крачки и леко изоставане при обръщане. Общо за двете ръце. */
struct FHandSway
{
	float Breath = 0.f;
	float Drift = 0.f;
	FVector2D Lag = FVector2D::ZeroVector;

	/** Връща отместването в сантиметри. */
	FVector Update(const AActor& Owner, float DeltaTime)
	{
		// Гърдите вдигат и ръката, около 14 вдишвания в минута.
		Time += DeltaTime;
		Breath = FMath::Sin(Time * 1.47f);
		Drift = FMath::PerlinNoise1D(Time * 0.35f);
		FVector Sway(0.10 * Breath, 0.14 * Drift, 0.20 * Breath + 0.06 * FMath::PerlinNoise1D(Time * 0.6f + 40.f));

		const float Speed = Owner.GetVelocity().Size2D();
		StepTime += DeltaTime * Speed / 78.f;
		const float Walk = FMath::Clamp(Speed / 210.f, 0.f, 1.f);
		Sway += FVector(0.0, 0.22 * FMath::Sin(StepTime * UE_PI), 0.16 * FMath::Cos(StepTime * UE_TWO_PI)) * Walk;

		const FRotator View = Owner.GetInstigatorController() ? Owner.GetInstigatorController()->GetControlRotation() : Owner.GetActorRotation();
		if (DeltaTime > 0.f)
		{
			const FRotator Turn = (View - LastView).GetNormalized();
			const FVector2D Push(FMath::Clamp(-Turn.Yaw / DeltaTime * 0.006, -1.2, 1.2), FMath::Clamp(-Turn.Pitch / DeltaTime * 0.006, -0.9, 0.9));
			Lag = FMath::Vector2DInterpTo(Lag, Push, DeltaTime, 7.f);
		}
		LastView = View;
		return Sway + FVector(0.0, Lag.X, Lag.Y);
	}

private:
	FRotator LastView = FRotator::ZeroRotator;
	float Time = 0.f;
	float StepTime = 0.f;
};
