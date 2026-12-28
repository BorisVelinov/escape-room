#pragma once

#include "CoreMinimal.h"

/** Правилата на загадка 8, без зависимост от свят. Числата са от docs/GDD.md. Навсякъде са метри и секунди, X е напред от началото, Y е надясно, посоката е в градуси. */

/** Лостът за скорост. */
enum class EBoatSpeed : uint8 { Stop, Slow, Medium, Full, Count };

/** Скала: на сонара, пред камерите и при удар е една и съща. */
struct FSeaRock
{
	FVector2D Place;
	double Radius;
};

/** Линия от точки с дължина по нея. */
struct NEREY_API FSeaPath
{
	TArray<FVector2D> Points;
	TArray<double> Lengths;

	/** Заобля ъглите и мери дължината. */
	static FSeaPath Make(TArray<FVector2D> Corners);

	double GetLength() const { return Lengths.Last(); }
	FVector2D GetPoint(double Along) const;
	/** Накъде сочи каналът тук, в градуси. */
	double GetYaw(double Along) const;
	/** Най-близкото място по линията. */
	double Project(const FVector2D& Place, double* OutDistance = nullptr) const;
};

/** Дъното между ракетите и откритото море: каналите и скалите около тях. Винаги е едно и също. */
struct NEREY_API FSeaMap
{
	/** Разклонението и колко след него свършва левият канал. */
	static constexpr double ForkX = 2000.0;
	static constexpr double DeadEndLength = 400.0;

	/** От началото през десния канал до откритото. */
	FSeaPath Open;
	/** От началото през левия канал до края му. */
	FSeaPath Dead;
	TArray<FSeaRock> Rocks;
	/** Къде по двете линии е разклонението. */
	double Fork = 0.0;

	static const FSeaMap& Get();

	/** Колко метра има до най-близката стена на канала. Отрицателно: в скалите е. */
	double GetRoom(const FVector2D& Place) const;
	/** Скалата, до която корпусът се допира. nullptr: свободно е. */
	const FSeaRock* FindHit(const FVector2D& Place, double Yaw, double Margin = 0.0) const;

private:
	FSeaMap();

	/** Отсечка с половин ширина. */
	struct FChannel { FVector2D From, To; double Half; };
	TArray<FChannel> Channels;
};

/** Движението на подводницата: тежко и плавно. */
struct NEREY_API FBoatMotion
{
	static constexpr double Speeds[] = { 0.0, 5.0, 10.0, 15.0 };
	/** Крайните положения на щурвала са ±RudderSteps. */
	static constexpr int32 RudderSteps = 2;
	/** Най-малкият кръг, който може да направи. */
	static constexpr double TurnRadius = 150.0;
	/** Носът, кърмата и половината ширина спрямо нулата. */
	static constexpr double Nose = 37.0;
	static constexpr double Stern = 47.0;
	static constexpr double HalfWidth = 6.0;

	FVector2D Place = FVector2D::ZeroVector;
	double Yaw = 0.0;
	double Speed = 0.0;
	/** Градуси в секунда. */
	double TurnSpeed = 0.0;
	/** Къде е истинският рул: -1 силно ляво, 1 силно дясно. */
	double Rudder = 0.0;

	void Step(double DeltaTime, double WantedSpeed, double WantedRudder, bool bBrake = false);
	void Halt() { Speed = TurnSpeed = Rudder = 0.0; }
	FVector2D GetForward() const;
	/** -1 до 1: колко остър е завоят. Според него корпусът се накланя. */
	double GetTurnShare() const;

	/** Колко е завъртян рулът при това положение на щурвала. */
	static double GetRudder(int32 Wheel);
};

enum class EVoyageState : uint8
{
	Sailing,
	/** Ударила е скала: 10 секунди стои и се връща в средата на канала. */
	Hit,
	/** Задънен канал: сама се връща до разклонението. */
	Returning,
	/** Курсът е заключен. Окончателно е. */
	Locked
};

/** Едно пътуване: пултът дава положенията на лоста и щурвала, а то знае всичко останало. */
struct NEREY_API FVoyage
{
	static constexpr double HitTime = 10.0;
	/** Толкова стои до скалата, преди да тръгне назад. */
	static constexpr double HitRest = 3.0;
	static constexpr double ReturnSpeed = 15.0;
	static constexpr double PingTime = 4.0;
	static constexpr double SonarRange = 600.0;
	/** Сонарът вижда толкова градуса встрани от носа. */
	static constexpr double SonarAngle = 60.0;

	FBoatMotion Boat;
	EBoatSpeed Lever = EBoatSpeed::Stop;
	/** От -2 (силно ляво) до 2 (силно дясно). */
	int32 Wheel = 0;

	EVoyageState GetState() const { return State; }
	bool IsMoving() const { return Boat.Speed > 0.05; }
	bool CanSteer() const { return State == EVoyageState::Sailing; }
	int32 GetHits() const { return Hits; }
	int32 GetReturns() const { return Returns; }
	/** Колко още стои след удар. */
	double GetHitLeft() const { return State == EVoyageState::Hit ? HitTime - Clock : 0.0; }
	/** Къде корпусът е опрял последно в скала. */
	const FVector2D& GetHitPlace() const { return HitPlace; }
	/** Най-далечното място по верния път досега. */
	double GetBest() const { return Best; }

	/** 0: ясен сонар, 1: най-шумен. Гледа се истинската скорост, не лостът. */
	double GetSonarNoise() const;

	void Step(double DeltaTime);
	void Lock();
	/** Направо на това място, спряла. */
	void PlaceAt(const FVector2D& Place, double Yaw);

private:
	void Move(double DeltaTime);
	void StartHit(const FSeaRock& Rock);
	void StartReturn();

	EVoyageState State = EVoyageState::Sailing;
	double Clock = 0.0;
	double Best = 0.0;
	int32 Hits = 0;
	int32 Returns = 0;
	FVector2D HitPlace = FVector2D::ZeroVector;
	/** Откъде докъде се връща. */
	FVector2D FromPlace = FVector2D::ZeroVector;
	FVector2D ToPlace = FVector2D::ZeroVector;
	double FromYaw = 0.0;
	double ToYaw = 0.0;
	double FromAlong = 0.0;
};

/** Проста автоматика за тестовете: държи се за средата на линията с петте положения на щурвала. */
struct NEREY_API FTestPilot
{
	static int32 ChooseWheel(const FVoyage& Voyage, const FSeaPath& Path);
};
