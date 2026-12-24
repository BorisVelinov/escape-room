#include "Effects/SparkComponent.h"

#include "Engine/StaticMesh.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	constexpr float SparkGravity = -980.f;
	constexpr float SparkDrag = 1.1f;
	constexpr float SparkBounce = 0.35f;
	/** Следата е колкото пътя за толкова секунди, както я вижда окото. */
	constexpr float SparkTrailTime = 0.018f;
}

USparkComponent::USparkComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeFinder(TEXT("/Engine/BasicShapes/Cube.Cube"));
	SetStaticMesh(CubeFinder.Object);
	SetMobility(EComponentMobility::Movable);
	SetCollisionEnabled(ECollisionEnabled::NoCollision);
	SetCastShadow(false);
	SetUsingAbsoluteRotation(true);
	SetUsingAbsoluteScale(true);
	bAffectDistanceFieldLighting = false;
	bAffectDynamicIndirectLighting = false;
	NumCustomDataFloats = 1;
}

void USparkComponent::Burst(int32 Count, const FVector& Direction, float Spread, float Speed)
{
	for (int32 Index = 0; Index < Count; ++Index)
	{
		FSpark& Spark = Sparks.AddDefaulted_GetRef();
		Spark.Location = GetComponentLocation() + FMath::VRand() * 1.5;
		Spark.Velocity = FMath::VRandCone(Direction, FMath::DegreesToRadians(Spread)) * Speed * FMath::FRandRange(0.25f, 1.f);
		Spark.Age = 0.f;
		Spark.Life = FMath::FRandRange(0.25f, 1.1f);
		Spark.Thickness = FMath::FRandRange(0.06f, 0.16f);
	}
	Refresh();
}

void USparkComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	if (Sparks.IsEmpty())
	{
		return;
	}
	for (FSpark& Spark : Sparks)
	{
		Spark.Age += DeltaTime;
		Spark.Velocity.Z += SparkGravity * DeltaTime;
		Spark.Velocity *= FMath::Exp(-SparkDrag * DeltaTime);
		Spark.Location += Spark.Velocity * DeltaTime;
		if (Spark.Location.Z < FloorHeight && Spark.Velocity.Z < 0.0)
		{
			Spark.Location.Z = FloorHeight;
			Spark.Velocity.Z *= -SparkBounce;
			Spark.Velocity.X *= 0.6;
			Spark.Velocity.Y *= 0.6;
		}
	}
	Sparks.RemoveAllSwap([](const FSpark& Spark) { return Spark.Age >= Spark.Life; });
	Refresh();
}

void USparkComponent::Refresh()
{
	// Броят се мести само нагоре или надолу с разликата, останалите искри се презаписват.
	TArray<FTransform> Transforms;
	Transforms.Reserve(Sparks.Num());
	for (const FSpark& Spark : Sparks)
	{
		const double Length = FMath::Max(Spark.Velocity.Size() * SparkTrailTime, 0.3);
		const FVector Scale = FVector(Length, Spark.Thickness, Spark.Thickness) / 100.0;
		Transforms.Emplace(Spark.Velocity.ToOrientationQuat(), Spark.Location, Scale);
	}
	while (GetInstanceCount() > Transforms.Num())
	{
		RemoveInstance(GetInstanceCount() - 1);
	}
	const int32 Existing = GetInstanceCount();
	if (Transforms.Num() > Existing)
	{
		AddInstances(TArray<FTransform>(Transforms.GetData() + Existing, Transforms.Num() - Existing), false, true);
	}
	if (Transforms.IsEmpty())
	{
		return;
	}
	for (int32 Index = 0; Index < Sparks.Num(); ++Index)
	{
		SetCustomDataValue(Index, 0, 1.f - Sparks[Index].Age / Sparks[Index].Life, false);
	}
	BatchUpdateInstancesTransforms(0, Transforms, true, true, true);
}
