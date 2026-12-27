#include "World/LooseItem.h"

#include "Components/StaticMeshComponent.h"
#include "Core/HullSubsystem.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"

namespace
{
	constexpr double LooseGravity = 980.0;
}

ALooseItem::ALooseItem()
{
	PrimaryActorTick.bCanEverTick = true;
	Shape = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Shape"));
	SetRootComponent(Shape);
	Shape->SetMobility(EComponentMobility::Movable);
	Shape->SetCollisionEnabled(ECollisionEnabled::NoCollision);
}

void ALooseItem::BeginPlay()
{
	Super::BeginPlay();
	Home = GetActorLocation();
	HomeTurn = GetActorQuat();
}

void ALooseItem::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	const UHullSubsystem* Hull = GetWorld()->GetSubsystem<UHullSubsystem>();
	if (!Hull || (Hull->GetTilt().IsNearlyZero() && Speed.IsNearlyZero() && !bHanging))
	{
		return;
	}
	const FVector2D Down = FHullTilt::GetDownhill(Hull->GetTilt());
	const double Step = FMath::Min(DeltaTime, 0.05f);
	if (bHanging)
	{
		// Махало: стреми се към отвеса и леко се люлее.
		Speed += ((Down - Offset) * 14.0 - Speed * 0.9) * Step;
		Offset += Speed * Step;
		SetActorRotation(FQuat::FindBetweenNormals(-FVector::UpVector, FVector(Offset.X, Offset.Y, -1.0).GetSafeNormal()) * HomeTurn);
		return;
	}
	const double Slope = Down.Size();
	const double Hold = FMath::Sin(FMath::DegreesToRadians(HoldAngle));
	// Тръгне ли веднъж, триенето е по-слабо.
	if (Speed.IsNearlyZero(0.5) && Slope <= Hold)
	{
		Speed = FVector2D::ZeroVector;
		return;
	}
	const double Drag = Hold * (RollRadius > 0.f ? 0.35 : 0.7) * LooseGravity * Step;
	Speed += Down * LooseGravity * Step;
	Speed -= Speed.GetSafeNormal() * FMath::Min(Drag, Speed.Size());
	const FVector2D Before = Offset;
	Offset += Speed * Step;
	for (int32 Axis = 0; Axis < 2; ++Axis)
	{
		if (FMath::Abs(Offset[Axis]) > Range[Axis])
		{
			Offset[Axis] = FMath::Sign(Offset[Axis]) * Range[Axis];
			if (FMath::Abs(Speed[Axis]) > 12.0)
			{
				UGameplayStatics::PlaySoundAtLocation(this, StopSound, GetActorLocation(), FMath::Clamp(FMath::Abs(Speed[Axis]) / 120.0, 0.1, 0.6), FMath::FRandRange(1.2f, 1.6f));
			}
			// Отскача съвсем леко.
			Speed[Axis] *= FMath::Abs(Speed[Axis]) > 25.0 ? -0.2 : 0.0;
		}
	}
	SetActorLocation(Home + FVector(Offset.X, Offset.Y, 0.0));
	if (RollRadius > 0.f)
	{
		const FVector Axle = HomeTurn.RotateVector(FVector::ZAxisVector);
		const FVector Moved(Offset.X - Before.X, Offset.Y - Before.Y, 0.0);
		const double Turn = (Moved | (Axle ^ FVector::UpVector).GetSafeNormal()) / RollRadius;
		SetActorRotation(FQuat(Axle, Turn) * GetActorQuat());
	}
}
