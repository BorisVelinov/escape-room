#include "World/SeaParticles.h"

#include "Engine/StaticMesh.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	constexpr int32 SnowCount = 240;
	constexpr double SnowBox = 1000.0;
	const FVector SnowDrift(7.0, 11.0, -4.0);

	constexpr int32 BubbleCount = 110;
	constexpr float BubbleBurst = 3.5f;
	constexpr float BubbleLife = 5.f;

	constexpr int32 WakeCount = 420;
	constexpr float WakeLife = 2.6f;
	constexpr double WakeRadius = 235.0;

	constexpr int32 SiltCount = 34;
	constexpr float SiltLife = 26.f;

	/** Едно и също число за същата частица всеки път. */
	float Chance(int32 Index, int32 Row)
	{
		return FMath::Frac(FMath::Abs(FMath::Sin(Index * 12.9898f + Row * 78.233f)) * 43758.547f);
	}
}

USeaParticles::USeaParticles()
{
	static ConstructorHelpers::FObjectFinder<UStaticMesh> PlaneFinder(TEXT("/Engine/BasicShapes/Plane.Plane"));
	SetStaticMesh(PlaneFinder.Object);
	SetMobility(EComponentMobility::Movable);
	SetCollisionEnabled(ECollisionEnabled::NoCollision);
	SetCastShadow(false);
	SetUsingAbsoluteLocation(true);
	SetUsingAbsoluteRotation(true);
	SetUsingAbsoluteScale(true);
	bAffectDistanceFieldLighting = false;
	bAffectDynamicIndirectLighting = false;
	// 0: плътност, 1: отместване на шарката, както при дима.
	NumCustomDataFloats = 2;
}

void USeaParticles::Put(const FVector& Eyes, const FVector& Place, double Width, float Density, float Seed)
{
	const FQuat Facing = FRotationMatrix::MakeFromZX((Eyes - Place).GetSafeNormal(), FVector::UpVector).ToQuat() * FQuat(FVector::ZAxisVector, Seed * UE_TWO_PI);
	Places.Emplace(Facing, Place, FVector(Width / 100.0));
	Looks.Emplace(Density, Seed);
}

void USeaParticles::Finish()
{
	while (GetInstanceCount() > Places.Num())
	{
		RemoveInstance(GetInstanceCount() - 1);
	}
	while (GetInstanceCount() < Places.Num())
	{
		AddInstance(Places[GetInstanceCount()], true);
	}
	for (int32 Index = 0; Index < Looks.Num(); ++Index)
	{
		SetCustomDataValue(Index, 0, Looks[Index].X, false);
		SetCustomDataValue(Index, 1, Looks[Index].Y, false);
	}
	if (!Places.IsEmpty())
	{
		BatchUpdateInstancesTransforms(0, Places, true, true, true);
	}
	Places.Reset();
	Looks.Reset();
}

void USeaParticles::Clear()
{
	if (GetInstanceCount() > 0)
	{
		ClearInstances();
	}
}

void USeaParticles::ShowSnow(const FVector& Eyes, float Time)
{
	for (int32 Index = 0; Index < SnowCount; ++Index)
	{
		// Частиците стоят във водата, а кутията около камерата само ги повтаря.
		const FVector Free = FVector(Chance(Index, 1), Chance(Index, 2), Chance(Index, 3)) * SnowBox + SnowDrift * Time * (0.6 + Chance(Index, 4));
		FVector Offset;
		for (int32 Axis = 0; Axis < 3; ++Axis)
		{
			Offset[Axis] = FMath::Fmod(FMath::Fmod(Free[Axis] - Eyes[Axis], SnowBox) + SnowBox, SnowBox) - SnowBox / 2.0;
		}
		const double Distance = Offset.Size();
		// Съвсем близо не бива да закриват картината, а на края на кутията се появяват плавно.
		const float Fade = FMath::Clamp((Distance - 40.0) / 60.0, 0.0, 1.0) * FMath::Clamp((SnowBox / 2.0 - Distance) / 120.0, 0.0, 1.0);
		if (Fade > 0.f)
		{
			Put(Eyes, Eyes + Offset, FMath::Lerp(1.2, 4.2, FMath::Cube(Chance(Index, 5))), Fade * 0.9f, Chance(Index, 6));
		}
	}
	Finish();
}

void USeaParticles::ShowBubbles(const FVector& Eyes, const FVector& Source, float Time)
{
	for (int32 Index = 0; Index < BubbleCount; ++Index)
	{
		// Повечето излизат в началото.
		const float Age = Time - BubbleBurst * FMath::Square(Chance(Index, 1));
		if (Age < 0.f || Age > BubbleLife)
		{
			continue;
		}
		const double Angle = Chance(Index, 2) * UE_TWO_PI;
		const double Spread = (60.0 + 55.0 * FMath::Sqrt(Age)) * Chance(Index, 3);
		const double Wobble = 9.0 * FMath::Sin(Age * 7.0 + Index);
		const FVector Place = Source + FVector(FMath::Cos(Angle) * Spread + Wobble, FMath::Sin(Angle) * Spread - Wobble, Age * FMath::Lerp(130.0, 260.0, Chance(Index, 4)));
		const float Share = Age / BubbleLife;
		Put(Eyes, Place, FMath::Lerp(9.0, 46.0, FMath::Square(Chance(Index, 5))) * (0.7 + Share), 0.75f * FMath::Min(Age * 5.f, 1.f) * (1.f - Share), Chance(Index, 6));
	}
	Finish();
}

void USeaParticles::ShowWake(const FVector& Eyes, const FVector& Source, const FVector& Forward, double Speed, float Time)
{
	const FVector Side = FVector::CrossProduct(FVector::UpVector, Forward).GetSafeNormal(), Up = FVector::CrossProduct(Forward, Side);
	const float Share = FMath::Clamp(Speed / 15.0, 0.0, 1.0);
	for (int32 Index = 0; Index < FMath::RoundToInt32(WakeCount * FMath::Sqrt(Share)); ++Index)
	{
		// Всяко мехурче се ражда на края на лопатка, остава във водата и се качва, а подводницата го изпреварва.
		const float Age = FMath::Fmod(Time + Chance(Index, 1) * WakeLife, WakeLife);
		const double Angle = (Time - Age) * Speed * 0.35 + (Index % 7) * UE_TWO_PI / 7.0;
		const double Out = WakeRadius * FMath::Lerp(0.72, 1.0, Chance(Index, 2)) * (1.0 - 0.1 * Age) + 14.0 * FMath::Sin(Age * 5.0 + Index);
		const FVector Place = Source - Forward * (Speed * 100.0 * Age + 30.0) + (Side * FMath::Cos(Angle) + Up * FMath::Sin(Angle)) * Out + FVector(0.0, 0.0, 26.0 * Age);
		const float Life = Age / WakeLife;
		Put(Eyes, Place, FMath::Lerp(7.0, 34.0, FMath::Cube(Chance(Index, 3))) * (0.7 + 0.8 * Life), 0.95f * FMath::Min(Age * 12.f, 1.f) * (1.f - 0.8f * Life), Chance(Index, 4));
	}
	Finish();
}

void USeaParticles::ShowHalos(const FVector& Eyes, const TArray<FVector>& Lamps)
{
	for (int32 Index = 0; Index < Lamps.Num(); ++Index)
	{
		const double Distance = FVector::Dist(Eyes, Lamps[Index]);
		const FVector Place = Lamps[Index] + (Eyes - Lamps[Index]).GetSafeNormal() * 45.0;
		for (int32 Ring = 0; Ring < 2; ++Ring)
		{
			Put(Eyes, Place, (Ring ? 420.0 : 150.0) + Distance * (Ring ? 0.035 : 0.012), Ring ? 0.012f : 0.035f, Chance(Index, Ring));
		}
	}
	Finish();
}

void USeaParticles::ShowSilt(const FVector& Eyes, const FVector& Source, float Time)
{
	for (int32 Index = 0; Index < SiltCount && Time >= 0.f && Time < SiltLife; ++Index)
	{
		const double Angle = Chance(Index, 1) * UE_TWO_PI;
		// Изхвърчава бързо, после водата го спира и той бавно се разстила.
		const double Out = (1.0 - FMath::Exp(-Time * 0.9)) * FMath::Lerp(120.0, 430.0, Chance(Index, 2)) + Time * 5.0;
		const double Up = (1.0 - FMath::Exp(-Time * 0.7)) * FMath::Lerp(20.0, 210.0, FMath::Square(Chance(Index, 3)));
		const FVector Place = Source + FVector(FMath::Cos(Angle) * Out, FMath::Sin(Angle) * Out, Up);
		const float Share = Time / SiltLife;
		Put(Eyes, Place, FMath::Lerp(110.0, 420.0, FMath::Sqrt(FMath::Min(1.f, Share * 2.f))), 0.8f * FMath::Min(Time * 3.f, 1.f) * FMath::Square(1.f - Share), Chance(Index, 4));
	}
	Finish();
}
