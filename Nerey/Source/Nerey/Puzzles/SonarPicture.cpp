#include "Puzzles/SonarPicture.h"

#include "Math/RandomStream.h"
#include "Puzzles/VoyageRule.h"

namespace
{
	const FVector2D SonarFoot(FSonarPicture::Size * 0.5, FSonarPicture::Size - 14.0);
	constexpr double SonarScale = (FSonarPicture::Size - 26.0) / FVoyage::SonarRange;
	const FLinearColor EchoColor(0.16f, 1.f, 0.42f);
	const FLinearColor RingColor(0.02f, 0.13f, 0.06f);
	const FLinearColor PathColor(1.f, 0.86f, 0.25f);

	bool IsInSector(double Ahead, double Right)
	{
		return Ahead > 0.0 && FMath::Abs(FMath::Atan2(Right, Ahead)) <= FMath::DegreesToRadians(FVoyage::SonarAngle) && FMath::Square(Ahead) + FMath::Square(Right) <= FMath::Square(FVoyage::SonarRange);
	}
}

FVector2D FSonarPicture::ToScreen(double Ahead, double Right)
{
	return SonarFoot + FVector2D(Right, -Ahead) * SonarScale;
}

double FSonarPicture::GetLight(const FVector2D& Spot) const
{
	const int32 X = FMath::RoundToInt32(Spot.X), Y = FMath::RoundToInt32(Spot.Y);
	return X >= 0 && Y >= 0 && X < Size && Y < Size && !Pixels.IsEmpty() ? Pixels[Y * Size + X].G / 255.0 : 0.0;
}

void FSonarPicture::Ping(const FVoyage& Voyage)
{
	Shots[1] = MoveTemp(Shots[0]);
	Shots[0] = FShot();
	FShot& Shot = Shots[0];
	Shot.Noise = Voyage.GetSonarNoise();
	FRandomStream Random(++Seed * 7919);
	const FSeaMap& Map = FSeaMap::Get();
	const FVector2D Forward = Voyage.Boat.GetForward(), Side(-Forward.Y, Forward.X);
	const auto ToLocal = [&](const FVector2D& Place) { return FVector2D((Place - Voyage.Boat.Place) | Forward, (Place - Voyage.Boat.Place) | Side); };
	for (const FSeaRock& Rock : Map.Rocks)
	{
		FVector2D At = ToLocal(Rock.Place);
		if (!IsInSector(At.X, At.Y))
		{
			continue;
		}
		// На пълен ход ехата се разместват, а част от тях изчезват.
		if (Random.FRand() < 0.4 * Shot.Noise)
		{
			continue;
		}
		At += FVector2D(Random.FRandRange(-1.f, 1.f), Random.FRandRange(-1.f, 1.f)) * 26.0 * Shot.Noise;
		Shot.Echoes.Add({ At.X, At.Y, Rock.Radius, FMath::Lerp(1.0, Random.FRandRange(0.25f, 0.8f), Shot.Noise) });
	}
	for (int32 Index = 0; Index < FMath::RoundToInt32(85 * Shot.Noise); ++Index)
	{
		const double Angle = FMath::DegreesToRadians(Random.FRandRange(-1.f, 1.f) * FVoyage::SonarAngle), Range = FVoyage::SonarRange * FMath::Sqrt(Random.FRandRange(0.02f, 1.f));
		Shot.Echoes.Add({ Range * FMath::Cos(Angle), Range * FMath::Sin(Angle), Random.FRandRange(5.f, 17.f), Random.FRandRange(0.2f, 0.7f) });
	}
	const double Start = Map.Open.Project(Voyage.Boat.Place);
	for (double Along = Start; Along < FMath::Min(Start + FVoyage::SonarRange * 1.2, Map.Open.GetLength()); Along += 8.0)
	{
		const FVector2D At = ToLocal(Map.Open.GetPoint(Along));
		if (IsInSector(At.X, At.Y))
		{
			Shot.Path.Add(At);
		}
	}
}

void FSonarPicture::Dot(const FVector2D& Spot, double Radius, const FLinearColor& Color)
{
	for (int32 Y = FMath::Max(0, FMath::FloorToInt32(Spot.Y - Radius)); Y <= FMath::Min(Size - 1, FMath::CeilToInt32(Spot.Y + Radius)); ++Y)
	{
		for (int32 X = FMath::Max(0, FMath::FloorToInt32(Spot.X - Radius)); X <= FMath::Min(Size - 1, FMath::CeilToInt32(Spot.X + Radius)); ++X)
		{
			const double Share = FMath::Clamp(Radius + 0.5 - FVector2D::Distance(Spot, FVector2D(X, Y)), 0.0, 1.0);
			FLinearColor& Pixel = Light[Y * Size + X];
			Pixel = FLinearColor(FMath::Max(Pixel.R, Color.R * Share), FMath::Max(Pixel.G, Color.G * Share), FMath::Max(Pixel.B, Color.B * Share));
		}
	}
}

void FSonarPicture::Draw(double Age, bool bPath)
{
	Light.Init(FLinearColor(0.002f, 0.012f, 0.006f), Size * Size);
	const double Front = FVoyage::SonarRange * FMath::Clamp(Age / SweepTime, 0.0, 1.0);
	// Кръгове на 200, 400 и 600 м и двата края на сектора.
	for (int32 Ring = 1; Ring <= 3; ++Ring)
	{
		for (double Angle = -FVoyage::SonarAngle; Angle <= FVoyage::SonarAngle; Angle += 0.25)
		{
			const double A = FMath::DegreesToRadians(Angle), Range = FVoyage::SonarRange * Ring / 3.0;
			Dot(ToScreen(Range * FMath::Cos(A), Range * FMath::Sin(A)), 0.4, RingColor);
		}
	}
	for (double Range = 0.0; Range <= FVoyage::SonarRange; Range += 2.0)
	{
		for (const double Side : { -1.0, 0.0, 1.0 })
		{
			const double A = FMath::DegreesToRadians(Side * FVoyage::SonarAngle);
			Dot(ToScreen(Range * FMath::Cos(A), Range * FMath::Sin(A)), 0.4, Side == 0.0 ? RingColor * 0.6f : RingColor);
		}
	}
	for (int32 Index = 1; Index >= 0; --Index)
	{
		const FShot& Shot = Shots[Index];
		for (const FEcho& Echo : Shot.Echoes)
		{
			// Импулсът първо изтрива старото ехо, после показва новото.
			const double Range = FMath::Sqrt(FMath::Square(Echo.Ahead) + FMath::Square(Echo.Right));
			if ((Range < Front) != (Index == 0))
			{
				continue;
			}
			const double Since = Index == 0 ? Age - SweepTime * Range / FVoyage::SonarRange : FVoyage::PingTime;
			const double Power = Echo.Power * FMath::Lerp(1.0, 0.42, FMath::Clamp(Since / FVoyage::PingTime, 0.0, 1.0));
			// Страната към подводницата връща най-силно.
			const FVector2D Spot = ToScreen(Echo.Ahead, Echo.Right), Near = (SonarFoot - Spot).GetSafeNormal();
			const double Radius = Echo.Radius * SonarScale;
			Dot(Spot, Radius, EchoColor * static_cast<float>(Power * 0.45));
			Dot(Spot + Near * Radius * 0.4, Radius * 0.6, EchoColor * static_cast<float>(Power));
		}
	}
	// Шумът от собствения ход.
	if (Shots[0].Noise > 0.0)
	{
		FRandomStream Random(FMath::FloorToInt32(Age * 12.0) + Seed * 131);
		for (int32 Index = 0; Index < FMath::RoundToInt32(2600 * Shots[0].Noise); ++Index)
		{
			FLinearColor& Pixel = Light[Random.RandRange(0, Size * Size - 1)];
			Pixel = FLinearColor(Pixel.R, FMath::Max(Pixel.G, Random.FRandRange(0.05f, 0.4f)), Pixel.B);
		}
	}
	if (Age < SweepTime)
	{
		for (double Angle = -FVoyage::SonarAngle; Angle <= FVoyage::SonarAngle; Angle += 0.3)
		{
			const double A = FMath::DegreesToRadians(Angle);
			Dot(ToScreen(Front * FMath::Cos(A), Front * FMath::Sin(A)), 0.8, EchoColor * 0.35f);
		}
	}
	if (bPath)
	{
		for (const FVector2D& At : Shots[0].Path)
		{
			Dot(ToScreen(At.X, At.Y), 1.3, PathColor);
		}
	}
	// Самата подводница, в мащаб.
	for (double Along = -FBoatMotion::Stern; Along <= FBoatMotion::Nose; Along += 2.0)
	{
		Dot(ToScreen(Along, 0.0), 1.6, FLinearColor(0.75f, 0.9f, 0.8f));
	}
	Pixels.SetNumUninitialized(Size * Size);
	for (int32 Index = 0; Index < Light.Num(); ++Index)
	{
		Pixels[Index] = Light[Index].ToFColor(true);
	}
}
