#include "Effects/DripComponent.h"

#include "Engine/StaticMesh.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	constexpr float DripGravity = 980.f;
	/** Окото вижда капката като чертичка: пътят ѝ за толкова секунди. */
	constexpr float DripTrailTime = 0.014f;
}

UDripComponent::UDripComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	static ConstructorHelpers::FObjectFinder<UStaticMesh> SphereFinder(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	SetStaticMesh(SphereFinder.Object);
	SetMobility(EComponentMobility::Movable);
	SetCollisionEnabled(ECollisionEnabled::NoCollision);
	SetCastShadow(false);
	bAffectDistanceFieldLighting = false;
	bAffectDynamicIndirectLighting = false;
}

void UDripComponent::BeginPlay()
{
	Super::BeginPlay();
	for (int32 Index = 0; Index < Count; ++Index)
	{
		// Повечето тръби са близо до стените.
		const double Side = FMath::Sign(FMath::FRandRange(-1.0, 1.0)) * FMath::Sqrt(FMath::FRand());
		FDrip& Drip = Drips.AddDefaulted_GetRef();
		Drip.Source = FVector(FMath::FRandRange(-Area.X, Area.X), Side * Area.Y, FMath::Lerp(Height.X, Height.Y, FMath::Square(Side)));
		Drip.Pause = FMath::FRandRange(Pause.X, Pause.Y);
		Drip.Time = -FMath::FRandRange(0.f, Drip.Pause);
		Drip.Thickness = FMath::FRandRange(0.28f, 0.5f);
		AddInstance(FTransform(FQuat::Identity, Drip.Source, FVector::ZeroVector));
	}
}

void UDripComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	if (Drips.IsEmpty())
	{
		return;
	}
	TArray<FTransform> Transforms;
	Transforms.Reserve(Drips.Num());
	for (FDrip& Drip : Drips)
	{
		Drip.Time += DeltaTime;
		if (Drip.Time < 0.f)
		{
			// Капката бавно наедрява под тръбата.
			const double Grown = Drip.Thickness * FMath::Clamp(1.f + Drip.Time / Drip.Pause, 0.f, 1.f);
			Transforms.Emplace(FQuat::Identity, Drip.Source, FVector(Grown, Grown, Grown * 1.25) / 100.0);
			continue;
		}
		const double Fallen = 0.5 * DripGravity * FMath::Square(Drip.Time);
		const double Length = FMath::Max<double>(Drip.Thickness, DripGravity * Drip.Time * DripTrailTime);
		Transforms.Emplace(FQuat::Identity, Drip.Source - FVector(0.0, 0.0, Fallen), FVector(Drip.Thickness * 0.7, Drip.Thickness * 0.7, Length) / 100.0);
		if (Drip.Source.Z - Fallen < EndHeight)
		{
			Drip.Pause = FMath::FRandRange(Pause.X, Pause.Y);
			Drip.Time = -Drip.Pause;
		}
	}
	BatchUpdateInstancesTransforms(0, Transforms, false, true, true);
}
