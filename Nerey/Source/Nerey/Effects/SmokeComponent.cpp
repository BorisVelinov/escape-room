#include "Effects/SmokeComponent.h"

#include "Camera/PlayerCameraManager.h"
#include "Engine/StaticMesh.h"
#include "Kismet/GameplayStatics.h"
#include "UObject/ConstructorHelpers.h"

USmokeComponent::USmokeComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	static ConstructorHelpers::FObjectFinder<UStaticMesh> PlaneFinder(TEXT("/Engine/BasicShapes/Plane.Plane"));
	SetStaticMesh(PlaneFinder.Object);
	SetMobility(EComponentMobility::Movable);
	SetCollisionEnabled(ECollisionEnabled::NoCollision);
	SetCastShadow(false);
	SetUsingAbsoluteRotation(true);
	SetUsingAbsoluteScale(true);
	bAffectDistanceFieldLighting = false;
	bAffectDynamicIndirectLighting = false;
	// 0: плътност, 1: отместване на шарката.
	NumCustomDataFloats = 2;
}

void USmokeComponent::Setup(const FSteamLook& Look)
{
	Rate = Look.Rate;
	Life = Look.Life;
	RiseSpeed = Look.RiseSpeed;
	Size = Look.Size;
	Area = Look.Area;
	Drift = Look.Drift;
	Spread = Look.Spread;
	Drag = Look.Drag;
	Density = Look.Density;
}

void USmokeComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	Pending += bEmitting ? DeltaTime * Rate * RateScale : 0.f;
	for (; Pending >= 1.f; Pending -= 1.f)
	{
		// Самата плочка не се върти с актьора, затова посоките минават през него.
		const FQuat Turn = GetOwner()->GetActorQuat();
		Puffs.Add({ GetComponentLocation() + Turn.RotateVector(FMath::RandPointInBox(FBox(-Area, Area))),
			FVector(FMath::FRandRange(-4.0, 4.0), FMath::FRandRange(-9.0, -1.0), RiseSpeed * FMath::FRandRange(0.7, 1.3))
				+ Turn.RotateVector(Drift) + FMath::VRand() * Spread,
			0.f, FMath::FRandRange(0.f, 360.f), FMath::FRand() });
	}
	for (FPuff& Puff : Puffs)
	{
		Puff.Age += DeltaTime;
		Puff.Velocity *= FMath::Exp(-Drag * DeltaTime);
		const double Free = FMath::Clamp((CeilingHeight - Puff.Location.Z) / 45.0, 0.0, 1.0);
		Puff.Location += FVector(Puff.Velocity.X * (2.4 - Free), Puff.Velocity.Y * (2.4 - Free), Puff.Velocity.Z * Free) * DeltaTime;
		Puff.Roll += (Puff.Seed - 0.5f) * 22.f * DeltaTime;
	}
	Puffs.RemoveAll([this](const FPuff& Puff) { return Puff.Age >= Life; });

	const APlayerCameraManager* Camera = UGameplayStatics::GetPlayerCameraManager(this, 0);
	if (!Camera)
	{
		return;
	}
	const FVector Eyes = Camera->GetCameraLocation();
	TArray<FTransform> Transforms;
	Transforms.Reserve(Puffs.Num());
	for (const FPuff& Puff : Puffs)
	{
		// Плочката лежи в XY, затова лицето ѝ (Z) се обръща към окото.
		const FVector Toward = (Eyes - Puff.Location).GetSafeNormal();
		const FQuat Facing = FRotationMatrix::MakeFromZX(Toward, FVector::UpVector).ToQuat() * FQuat(FVector::ZAxisVector, FMath::DegreesToRadians(Puff.Roll));
		const double Width = FMath::Lerp(Size.X, Size.Y, FMath::Sqrt(Puff.Age / Life));
		Transforms.Emplace(Facing, Puff.Location, FVector(Width / 100.0));
	}
	while (GetInstanceCount() > Transforms.Num())
	{
		RemoveInstance(GetInstanceCount() - 1);
	}
	while (GetInstanceCount() < Transforms.Num())
	{
		AddInstance(Transforms[GetInstanceCount()], true);
	}
	for (int32 Index = 0; Index < Puffs.Num(); ++Index)
	{
		const float Share = Puffs[Index].Age / Life;
		SetCustomDataValue(Index, 0, Density * FMath::Min(Share * 6.f, 1.f) * FMath::Square(1.f - Share), false);
		SetCustomDataValue(Index, 1, Puffs[Index].Seed, false);
	}
	if (!Transforms.IsEmpty())
	{
		BatchUpdateInstancesTransforms(0, Transforms, true, true, true);
	}
}
