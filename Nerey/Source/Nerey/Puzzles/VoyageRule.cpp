#include "Puzzles/VoyageRule.h"

#include "Math/RandomStream.h"

namespace
{
	/** Метри в секунда за секунда. */
	constexpr double SpeedUp = 0.38;
	constexpr double SlowDown = 0.45;
	constexpr double LockBrake = 1.3;
	/** Рулът минава от средата до края за толкова секунди. */
	constexpr double RudderTime = 2.2;
	/** Толкова закъснява корпусът след руля. */
	constexpr double TurnLag = 2.0;

	/** От началото до разклонението: 800 м открито и три завоя. */
	const FVector2D MainCorners[] = { { -60.0, 0.0 }, { 800.0, 0.0 }, { 1150.0, 150.0 }, { 1600.0, -100.0 }, { FSeaMap::ForkX, -100.0 } };
	/** Десният канал: тесен и отворен. */
	const FVector2D OpenCorners[] = { { 2250.0, 20.0 }, { 2620.0, 50.0 }, { 2950.0, -20.0 }, { 3650.0, -20.0 } };
	/** Левият: широк. Краят му е на DeadEndLength метра заедно със заоблената стена. */
	constexpr double DeadHalf = 72.0;
	const FVector2D DeadWay(0.9553, -0.2955);

	constexpr double MainHalf = 46.0;
	constexpr double OpenHalf = 34.0;

	/** Скалите се допират една до друга на толкова метра: между тях подводницата не минава. */
	constexpr double RockSpacing = 17.0;
	constexpr double RockNear = 12.0;
	constexpr double RockFar = 27.0;

	double DistanceToSegment(const FVector2D& Place, const FVector2D& From, const FVector2D& To)
	{
		const FVector2D Way = To - From;
		const double Share = FMath::Clamp(((Place - From) | Way) / FMath::Max(Way.SizeSquared(), 1e-9), 0.0, 1.0);
		return FVector2D::Distance(Place, From + Way * Share);
	}

	double TurnTo(double From, double To) { return FRotator::NormalizeAxis(To - From); }
}

FSeaPath FSeaPath::Make(TArray<FVector2D> Corners)
{
	// Всеки ъгъл става дъга от точки: носът никога не скача.
	FSeaPath Path;
	Path.Points.Add(Corners[0]);
	for (int32 Index = 1; Index + 1 < Corners.Num(); ++Index)
	{
		const FVector2D Before = Corners[Index - 1], Corner = Corners[Index], After = Corners[Index + 1];
		const double Cut = FMath::Min3(105.0, FVector2D::Distance(Before, Corner) * 0.48, FVector2D::Distance(Corner, After) * 0.48);
		const FVector2D From = Corner + (Before - Corner).GetSafeNormal() * Cut, To = Corner + (After - Corner).GetSafeNormal() * Cut;
		for (int32 Step = 0; Step <= 12; ++Step)
		{
			const double T = Step / 12.0;
			Path.Points.Add(FMath::Lerp(FMath::Lerp(From, Corner, T), FMath::Lerp(Corner, To, T), T));
		}
	}
	Path.Points.Add(Corners.Last());
	Path.Lengths.Add(0.0);
	for (int32 Index = 1; Index < Path.Points.Num(); ++Index)
	{
		Path.Lengths.Add(Path.Lengths.Last() + FVector2D::Distance(Path.Points[Index - 1], Path.Points[Index]));
	}
	return Path;
}

FVector2D FSeaPath::GetPoint(double Along) const
{
	int32 Next = 1;
	while (Next < Points.Num() - 1 && Lengths[Next] < Along)
	{
		++Next;
	}
	const double Part = Lengths[Next] - Lengths[Next - 1];
	return FMath::Lerp(Points[Next - 1], Points[Next], Part > 0.0 ? FMath::Clamp((Along - Lengths[Next - 1]) / Part, 0.0, 1.0) : 0.0);
}

double FSeaPath::GetYaw(double Along) const
{
	const double Middle = FMath::Clamp(Along, 6.0, GetLength() - 6.0);
	const FVector2D Way = GetPoint(Middle + 6.0) - GetPoint(Middle - 6.0);
	return FMath::RadiansToDegrees(FMath::Atan2(Way.Y, Way.X));
}

double FSeaPath::Project(const FVector2D& Place, double* OutDistance) const
{
	double Best = UE_BIG_NUMBER, Along = 0.0;
	for (int32 Index = 1; Index < Points.Num(); ++Index)
	{
		const FVector2D Way = Points[Index] - Points[Index - 1];
		const double Share = FMath::Clamp(((Place - Points[Index - 1]) | Way) / FMath::Max(Way.SizeSquared(), 1e-9), 0.0, 1.0);
		const double Distance = FVector2D::Distance(Place, Points[Index - 1] + Way * Share);
		if (Distance < Best)
		{
			Best = Distance;
			Along = FMath::Lerp(Lengths[Index - 1], Lengths[Index], Share);
		}
	}
	if (OutDistance)
	{
		*OutDistance = Best;
	}
	return Along;
}

const FSeaMap& FSeaMap::Get()
{
	static const FSeaMap Map;
	return Map;
}

FSeaMap::FSeaMap()
{
	TArray<FVector2D> Main(MainCorners, UE_ARRAY_COUNT(MainCorners));
	TArray<FVector2D> Right = Main, Left = Main;
	Right.Append(OpenCorners, UE_ARRAY_COUNT(OpenCorners));
	Left.Add(Main.Last() + DeadWay * (DeadEndLength - DeadHalf));
	Open = FSeaPath::Make(Right);
	Dead = FSeaPath::Make(Left);
	Fork = Open.Project(Main.Last());

	// Котловината с ракетите и откритото накрая са широки, но също са оградени: светът няма край, през който да се излезе.
	Channels.Add({ { -80.0, 0.0 }, { 550.0, 0.0 }, 250.0 });
	Channels.Add({ { 3400.0, -20.0 }, { 3700.0, -20.0 }, 430.0 });
	for (int32 Index = 1; Index < Open.Points.Num(); ++Index)
	{
		Channels.Add({ Open.Points[Index - 1], Open.Points[Index], Open.Lengths[Index] > Fork + 60.0 ? OpenHalf : MainHalf });
	}
	for (int32 Index = 1; Index < Dead.Points.Num(); ++Index)
	{
		if (Dead.Lengths[Index] > Fork + 40.0)
		{
			Channels.Add({ Dead.Points[Index - 1], Dead.Points[Index], DeadHalf });
		}
	}

	// Всяка точка от ивицата около каналите е до някоя скала, затова стената няма дупки.
	TArray<FVector2D> Spots;
	for (double X = -380.0; X <= 4190.0; X += 5.0)
	{
		for (double Y = -500.0; Y <= 500.0; Y += 5.0)
		{
			const double Room = -GetRoom({ X, Y });
			if (Room >= RockNear && Room <= RockFar)
			{
				Spots.Add({ X, Y });
			}
		}
	}
	FRandomStream Random(71);
	for (int32 Index = Spots.Num() - 1; Index > 0; --Index)
	{
		Spots.Swap(Index, Random.RandRange(0, Index));
	}
	for (const FVector2D& Spot : Spots)
	{
		if (!Rocks.ContainsByPredicate([&](const FSeaRock& Rock) { return FVector2D::DistSquared(Rock.Place, Spot) < RockSpacing * RockSpacing; }))
		{
			Rocks.Add({ Spot, -GetRoom(Spot) });
		}
	}
}

double FSeaMap::GetRoom(const FVector2D& Place) const
{
	double Room = -UE_BIG_NUMBER;
	for (const FChannel& Channel : Channels)
	{
		Room = FMath::Max(Room, Channel.Half - DistanceToSegment(Place, Channel.From, Channel.To));
	}
	return Room;
}

const FSeaRock* FSeaMap::FindHit(const FVector2D& Place, double Yaw, double Margin) const
{
	const double Angle = FMath::DegreesToRadians(Yaw);
	const FVector2D Way(FMath::Cos(Angle), FMath::Sin(Angle));
	// Краищата са заоблени: отсечката е по-къса с половината ширина.
	const FVector2D From = Place - Way * (FBoatMotion::Stern - FBoatMotion::HalfWidth), To = Place + Way * (FBoatMotion::Nose - FBoatMotion::HalfWidth);
	return Rocks.FindByPredicate([&](const FSeaRock& Rock) { return DistanceToSegment(Rock.Place, From, To) < Rock.Radius + FBoatMotion::HalfWidth + Margin; });
}

double FBoatMotion::GetRudder(int32 Wheel)
{
	return FMath::Sign(Wheel) * (FMath::Abs(Wheel) >= RudderSteps ? 1.0 : Wheel ? 0.42 : 0.0);
}

FVector2D FBoatMotion::GetForward() const
{
	return FVector2D(FMath::Cos(FMath::DegreesToRadians(Yaw)), FMath::Sin(FMath::DegreesToRadians(Yaw)));
}

double FBoatMotion::GetTurnShare() const
{
	return FMath::Clamp(TurnSpeed / FMath::RadiansToDegrees(Speeds[UE_ARRAY_COUNT(Speeds) - 1] / TurnRadius), -1.0, 1.0);
}

void FBoatMotion::Step(double DeltaTime, double WantedSpeed, double WantedRudder, bool bBrake)
{
	Speed = FMath::FInterpConstantTo(Speed, WantedSpeed, DeltaTime, bBrake ? LockBrake : WantedSpeed > Speed ? SpeedUp : SlowDown);
	Rudder = FMath::FInterpConstantTo(Rudder, WantedRudder, DeltaTime, 1.0 / RudderTime);
	// Рулът работи само докато водата тече по него.
	const double Wanted = FMath::RadiansToDegrees(Rudder * Speed / TurnRadius);
	TurnSpeed += (Wanted - TurnSpeed) * (1.0 - FMath::Exp(-DeltaTime / TurnLag));
	Yaw = FRotator::NormalizeAxis(Yaw + TurnSpeed * DeltaTime);
	Place += GetForward() * Speed * DeltaTime;
}

double FVoyage::GetSonarNoise() const
{
	return FMath::SmoothStep(FBoatMotion::Speeds[2] + 0.8, FBoatMotion::Speeds[3] - 0.5, Boat.Speed);
}

void FVoyage::PlaceAt(const FVector2D& Place, double Yaw)
{
	Boat.Halt();
	Boat.Place = Place;
	Boat.Yaw = Yaw;
	Lever = EBoatSpeed::Stop;
	Wheel = 0;
	if (State != EVoyageState::Locked)
	{
		State = EVoyageState::Sailing;
	}
}

void FVoyage::Lock()
{
	State = EVoyageState::Locked;
	Lever = EBoatSpeed::Stop;
	Wheel = 0;
}

void FVoyage::StartHit(const FSeaRock& Rock)
{
	++Hits;
	State = EVoyageState::Hit;
	Clock = 0.0;
	const FVector2D Forward = Boat.GetForward();
	const FVector2D Spine = Boat.Place + Forward * FMath::Clamp((Rock.Place - Boat.Place) | Forward, FBoatMotion::HalfWidth - FBoatMotion::Stern, FBoatMotion::Nose - FBoatMotion::HalfWidth);
	HitPlace = Spine + (Rock.Place - Spine).GetSafeNormal() * FBoatMotion::HalfWidth;
	Boat.Halt();
	Lever = EBoatSpeed::Stop;
	Wheel = 0;

	const FSeaMap& Map = FSeaMap::Get();
	double OpenDistance = 0.0, DeadDistance = 0.0;
	const double OpenAlong = Map.Open.Project(Boat.Place, &OpenDistance), DeadAlong = Map.Dead.Project(Boat.Place, &DeadDistance);
	const bool bDead = DeadDistance < OpenDistance;
	const FSeaPath& Path = bDead ? Map.Dead : Map.Open;
	// Малко по-назад, за да има място пред носа.
	const double Along = FMath::Max(0.0, (bDead ? DeadAlong : OpenAlong) - 40.0);
	const FVector2D Middle = Path.GetPoint(Along);
	FromPlace = Boat.Place;
	FromYaw = Boat.Yaw;
	ToYaw = Path.GetYaw(Along);
	// В канала това е средата му. На широкото не я влачи през цялата котловина, а само докато около нея стане свободно.
	const double Far = FVector2D::Distance(FromPlace, Middle);
	double Way = FMath::Min(Far, 70.0);
	while (Way < Far && Map.FindHit(FromPlace + (Middle - FromPlace) / Far * Way, ToYaw, 15.0))
	{
		Way += 10.0;
	}
	ToPlace = Far > 0.0 ? FromPlace + (Middle - FromPlace) / Far * FMath::Min(Way, Far) : Middle;
}

void FVoyage::StartReturn()
{
	++Returns;
	State = EVoyageState::Returning;
	Clock = 0.0;
	const FSeaPath& Path = FSeaMap::Get().Dead;
	FromAlong = Path.Project(Boat.Place);
	FromPlace = Boat.Place - Path.GetPoint(FromAlong);
	FromYaw = TurnTo(Path.GetYaw(FromAlong), Boat.Yaw);
	Boat.Halt();
	Lever = EBoatSpeed::Stop;
	Wheel = 0;
}

void FVoyage::Move(double DeltaTime)
{
	const FSeaMap& Map = FSeaMap::Get();
	const FBoatMotion Before = Boat;
	const bool bLocked = State == EVoyageState::Locked;
	Boat.Step(DeltaTime, bLocked ? 0.0 : FBoatMotion::Speeds[static_cast<int32>(Lever)], FBoatMotion::GetRudder(Wheel), bLocked);
	const FSeaRock* Rock = IsMoving() || Boat.TurnSpeed != 0.0 ? Map.FindHit(Boat.Place, Boat.Yaw) : nullptr;
	double OpenDistance = 0.0, DeadDistance = 0.0;
	const double OpenAlong = Map.Open.Project(Boat.Place, &OpenDistance), DeadAlong = Map.Dead.Project(Boat.Place, &DeadDistance);
	if (Rock)
	{
		Boat = Before;
		if (bLocked)
		{
			// Краят вече е избран: просто спира.
			Boat.Halt();
			return;
		}
		StartHit(*Rock);
		return;
	}
	if (bLocked)
	{
		return;
	}
	Best = FMath::Max(Best, DeadDistance < OpenDistance - 1.0 ? Map.Fork : OpenAlong);
	// Носът е почти до стената на задънения канал.
	if (DeadDistance < OpenDistance && DeadAlong + FBoatMotion::Nose > Map.Dead.GetLength() + DeadHalf - 45.0)
	{
		StartReturn();
	}
}

void FVoyage::Step(double DeltaTime)
{
	for (double Left = DeltaTime; Left > 1e-9; Left -= 0.05)
	{
		const double Part = FMath::Min(Left, 0.05);
		Clock += Part;
		if (State == EVoyageState::Hit)
		{
			const double Share = FMath::SmoothStep(HitRest, HitTime - 0.3, Clock);
			Boat.Place = FMath::Lerp(FromPlace, ToPlace, Share);
			Boat.Yaw = FRotator::NormalizeAxis(FromYaw + TurnTo(FromYaw, ToYaw) * Share);
			if (Clock >= HitTime)
			{
				State = EVoyageState::Sailing;
			}
		}
		else if (State == EVoyageState::Returning)
		{
			const FSeaMap& Map = FSeaMap::Get();
			// Спира точно пред разклонението, с носа напред: двата канала са пред сонара.
			const double End = Map.Fork - 60.0, Length = FromAlong - End;
			const double Time = Length / ReturnSpeed + 4.0;
			const double Share = FMath::SmoothStep(0.0, Time, Clock);
			const double Along = FromAlong - Length * Share, Keep = 1.0 - FMath::SmoothStep(0.0, 0.3, Share);
			Boat.Place = Map.Dead.GetPoint(Along) + FromPlace * Keep;
			Boat.Yaw = FRotator::NormalizeAxis(Map.Dead.GetYaw(Along) + FromYaw * Keep);
			if (Clock >= Time)
			{
				State = EVoyageState::Sailing;
			}
		}
		else
		{
			Move(Part);
		}
	}
}

int32 FTestPilot::ChooseWheel(const FVoyage& Voyage, const FSeaPath& Path)
{
	const FBoatMotion& Boat = Voyage.Boat;
	const double Ahead = Path.Project(Boat.Place) + 45.0 + Boat.Speed * 3.5;
	const FVector2D Way = Path.GetPoint(Ahead) - Boat.Place;
	// Гледа и колко още ще се завърти сама.
	const double Wrong = TurnTo(Boat.Yaw + Boat.TurnSpeed * 2.6, FMath::RadiansToDegrees(FMath::Atan2(Way.Y, Way.X)));
	return FMath::Abs(Wrong) < 2.0 ? 0 : FMath::Sign(Wrong) * (FMath::Abs(Wrong) > 8.0 ? 2 : 1);
}
