#include "Core/HullSubsystem.h"

#include "Core/NereyUserSettings.h"

namespace
{
	/** Тежък корпус: тръгва бавно и леко подминава, преди да спре. */
	constexpr double HullStiffness = 1.1;
	constexpr double HullDamping = 1.55;
}

void UHullSubsystem::Snap(const FVector2D& Degrees)
{
	SetTarget(Degrees);
	Tilt = Target;
	Speed = FVector2D::ZeroVector;
}

FQuat UHullSubsystem::GetViewTurn() const
{
	return FHullTilt::ToQuat(Tilt * (UNereyUserSettings::IsCalm() ? FHullTilt::CalmShare : 1.0)).Inverse();
}

void UHullSubsystem::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	// Малки стъпки: при бавен кадър пружината да не подскочи.
	for (double Left = FMath::Min(DeltaTime, 0.25f); Left > 0.0; Left -= 0.02)
	{
		const double Step = FMath::Min(Left, 0.02);
		Speed += ((Target - Tilt) * HullStiffness - Speed * HullDamping) * Step;
		Tilt += Speed * Step;
	}
	if ((Target - Tilt).SizeSquared() < 1e-6 && Speed.SizeSquared() < 1e-6)
	{
		Tilt = Target;
		Speed = FVector2D::ZeroVector;
	}
}

TStatId UHullSubsystem::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UHullSubsystem, STATGROUP_Tickables);
}

bool UHullSubsystem::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}
