#include "World/OuterSea.h"

#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SceneCaptureComponent2D.h"
#include "Components/SpotLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Core/HullSubsystem.h"
#include "Core/NereySave.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "UObject/ConstructorHelpers.h"
#include "Puzzles/VoyageRule.h"
#include "World/SeaParticles.h"
#include "World/SeaSurface.h"

#define LOCTEXT_NAMESPACE "Nerey"

namespace
{
	// Мерките са същите като в Tools/models/ballast_layout.py: сменят се заедно.
	/** Шахтите са като в ракетния отсек: 1 нос-ляво, 2 нос-дясно, 3 кърма-ляво, 4 кърма-дясно. */
	constexpr double OuterShaftX[] = { -800.0, -800.0, -1200.0, -1200.0 };
	constexpr double OuterShaftY[] = { -170.0, 170.0, -170.0, 170.0 };
	constexpr double DeckZ = 655.0;
	constexpr double LidRadius = 118.0;
	constexpr double SeabedZ = -2550.0;
	constexpr double MissileLength = 600.0;
	constexpr double MissileRadius = 88.0;
	/** Накланя се около оста на корпуса. */
	constexpr double HullAxisZ = 50.0;
	/** Толкова встрани пада ракетата. */
	constexpr double RestY = 1350.0;
	/** Ракетата вече е изцяло над палубата. */
	constexpr double ClearZ = DeckZ + MissileLength / 2.0 + 130.0;
	/** Не повече: срещуположните капаци биха се допрели. */
	constexpr double LidAngle = 90.0;
	/** Дъното е на 250 м (docs/GDD.md). */
	constexpr double SeabedDepth = 250.0;
	/** Корпусът виси на толкова сантиметра над дъното, мерено от най-ниското му място. */
	constexpr double KeelZ = -550.0;

	struct FMountPlace { FVector Place; FVector Target; float Angle; };
	const FMountPlace MountPlaces[] = {
		{ FVector(520.0, 0.0, 1010.0), FVector(-1050.0, 0.0, 795.0), 70.f },
		{ FVector(-330.0, -640.0, -260.0), FVector(-1010.0, -1300.0, -2400.0), 64.f },
		{ FVector(-330.0, 640.0, -260.0), FVector(-1010.0, 1300.0, -2400.0), 64.f },
		// Мостикът: нос напред, кърма към винта и дъното зад него, кула покрай борда надолу.
		{ FVector(3560.0, 0.0, -365.0), FVector(6000.0, 0.0, -1010.0), 88.f },
		{ FVector(-4010.0, -860.0, -120.0), FVector(-5260.0, 60.0, -520.0), 100.f },
		{ FVector(2440.0, -480.0, 860.0), FVector(3350.0, -760.0, -900.0), 80.f } };
	/** Вторите прожектори на трите камери от мостика: мястото и накъде светят. */
	const FMountPlace KeelPlaces[] = {
		{ FVector(3050.0, 420.0, -430.0), FVector(5500.0, -60.0, -2500.0), 58.f },
		{ FVector(-3500.0, 260.0, -560.0), FVector(-5200.0, -640.0, -2550.0), 58.f },
		{ FVector(2250.0, -470.0, -400.0), FVector(3250.0, -980.0, -2550.0), 58.f } };
	constexpr int32 FirstBridgeMount = 3;
	/** Силата на прожекторите на мостика в кандели. По-силни са: там се гледа по-надалеч. */
	constexpr float BridgeLight[] = { 60000.f, 1100.f, 260.f };
	constexpr float KeelLight[] = { 30000.f, 90000.f, 60000.f };
	/** Толкова светла да е най-близката скала, колкото и близо да е. */
	constexpr double IrisGoal = 2.5;
	constexpr double IrisReach = 6000.0;

	/** Парче дъно: квадрат с толкова сантиметра страна (SM_Sea_Floor). Напасват се едно до друго. */
	constexpr double FloorTile = 6000.0;
	/** Толкова встрани от подводницата има дъно и скали. По-далеч водата не пуска. */
	constexpr double FloorReach = 11000.0;
	constexpr double RockReach = 12500.0;
	constexpr double LoadStep = 1000.0;
	/** Докъде стига голямото дъно с ракетите (SM_Outer_Seabed). */
	const FBox2D MissileField(FVector2D(-13500.0, -13500.0), FVector2D(11800.0, 13500.0));
	/** Радиусът на модела на скалата на височината на корпуса (SM_Sea_Cliff_1 до 3). Височината не се мащабира много: винаги е над корпуса. */
	constexpr double RockModel = 1900.0;
	constexpr int32 RockKinds = 3;
	constexpr double PropellerX = -4735.0;
	constexpr double RudderX = -4400.0;
	constexpr double RudderAngle = 27.0;
	/** Градуси за метър път. */
	constexpr double PropellerTurn = 20.0;

	/** Лампите по палубата, гледани от капсулата: X по корпуса. Всяка втора е на другия борд. */
	constexpr double HullLampX[] = { 3250.0, 1700.0, 700.0, -350.0, -1650.0, -2750.0, -3700.0 };
	constexpr double HullLampY = 250.0;
	constexpr float HullLampCandelas = 700.f;
	/** Горе на кулата, откъдето е излязла капсулата. */
	const FVector TowerMouth(2620.0, 0.0, 1052.0);
}

AOuterSea::AOuterSea()
{
	PrimaryActorTick.bCanEverTick = true;
	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));

	const auto MakeShape = [this](const FString& Name, USceneComponent* Parent, const FVector& Place)
	{
		UStaticMeshComponent* Part = CreateDefaultSubobject<UStaticMeshComponent>(*Name);
		Part->SetupAttachment(Parent);
		Part->SetRelativeLocation(Place);
		Part->SetMobility(EComponentMobility::Movable);
		Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Part->bAffectDistanceFieldLighting = false;
		Part->bAffectDynamicIndirectLighting = false;
		return Part;
	};
	const auto MakeLight = [this](const FString& Name, USceneComponent* Parent, float Candelas, float Cone, float Reach, bool bShadows)
	{
		USpotLightComponent* Light = CreateDefaultSubobject<USpotLightComponent>(*Name);
		Light->SetupAttachment(Parent);
		Light->SetIntensityUnits(ELightUnits::Candelas);
		Light->SetIntensity(Candelas);
		Light->SetInnerConeAngle(1.f);
		Light->SetOuterConeAngle(Cone);
		Light->SetAttenuationRadius(Reach);
		Light->SetSourceRadius(9.f);
		Light->SetLightColor(FLinearColor(0.82f, 1.f, 0.86f));
		Light->SetCastShadows(bShadows);
		Light->SetVolumetricScatteringIntensity(0.f);
		return Light;
	};

	Seabed = MakeShape(TEXT("Seabed"), RootComponent, FVector(0.0, 0.0, SeabedZ));
	const auto MakeMany = [this](const FName Name)
	{
		UInstancedStaticMeshComponent* Many = CreateDefaultSubobject<UInstancedStaticMeshComponent>(Name);
		Many->SetupAttachment(RootComponent);
		Many->SetMobility(EComponentMobility::Movable);
		Many->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Many->bAffectDistanceFieldLighting = false;
		Many->bAffectDynamicIndirectLighting = false;
		return Many;
	};
	SeaFloor = MakeMany(TEXT("SeaFloor"));
	for (int32 Kind = 0; Kind < RockKinds; ++Kind)
	{
		Cliffs.Add(MakeMany(*FString::Printf(TEXT("Cliffs%d"), Kind)));
	}
	Hull = CreateDefaultSubobject<USceneComponent>(TEXT("Hull"));
	Hull->SetupAttachment(RootComponent);
	HullShape = MakeShape(TEXT("HullShape"), Hull, FVector::ZeroVector);
	Propeller = MakeShape(TEXT("Propeller"), Hull, FVector(PropellerX, 0.0, HullAxisZ));
	Tail = MakeShape(TEXT("Tail"), Hull, FVector::ZeroVector);
	Rudder = MakeShape(TEXT("Rudder"), Hull, FVector(RudderX, 0.0, HullAxisZ));
	for (int32 Index = 0; Index < FBallastRule::MissileCount; ++Index)
	{
		// Пантата е откъм средата на палубата: така отвореният капак не закрива ракетата, която пада навън.
		const double Side = FMath::Sign(OuterShaftY[Index]);
		UStaticMeshComponent* Lid = MakeShape(FString::Printf(TEXT("Lid%d"), Index + 1), Hull, FVector(OuterShaftX[Index], OuterShaftY[Index] - Side * LidRadius, DeckZ));
		Lids.Add(Lid);
		Missiles.Add(MakeShape(FString::Printf(TEXT("Missile%d"), Index + 1), RootComponent, FVector::ZeroVector));
		Missiles[Index]->SetVisibility(false);
	}
	for (int32 Index = 0; Index < UE_ARRAY_COUNT(MountPlaces); ++Index)
	{
		const FMountPlace& Where = MountPlaces[Index];
		USceneComponent* Mount = CreateDefaultSubobject<USceneComponent>(*FString::Printf(TEXT("Mount%d"), Index));
		Mount->SetupAttachment(Hull);
		Mount->SetRelativeLocationAndRotation(Where.Place, (Where.Target - Where.Place).Rotation());
		Mounts.Add(Mount);
		USpotLightComponent* Light = MakeLight(FString::Printf(TEXT("Floodlight%d"), Index), Mount, Index >= FirstBridgeMount ? BridgeLight[Index - FirstBridgeMount] : Index ? 3400.f : 2600.f, Index ? 46.f : 44.f, Index >= FirstBridgeMount ? 6000.f : 4200.f, true);
		// Прожекторът е встрани от обектива: иначе частиците заслепяват.
		Light->SetRelativeLocation(FVector(-10.0, 70.0, 35.0));
		Floodlights.Add(Light);
	}
	for (int32 Index = 0; Index < UE_ARRAY_COUNT(KeelPlaces); ++Index)
	{
		const FMountPlace& Where = KeelPlaces[Index];
		USpotLightComponent* Light = MakeLight(FString::Printf(TEXT("KeelLight%d"), Index), Hull, KeelLight[Index], Where.Angle, 5000.f, true);
		Light->SetRelativeLocationAndRotation(Where.Place, (Where.Target - Where.Place).Rotation());
		KeelLights.Add(Light);
	}
	for (int32 Side = 0; Side < 2; ++Side)
	{
		// Лампите на палубата светят ниско и отстрани, за да личат капаците.
		const FVector Place(-430.0, Side ? 270.0 : -270.0, DeckZ + 190.0);
		USpotLightComponent* Light = MakeLight(FString::Printf(TEXT("DeckLight%d"), Side), Hull, 90.f, 60.f, 1800.f, false);
		Light->SetRelativeLocationAndRotation(Place, (FVector(-1100.0, 0.0, DeckZ) - Place).Rotation());
		DeckLights.Add(Light);
	}

	static ConstructorHelpers::FObjectFinder<UStaticMesh> Ball(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	for (int32 Index = 0; Index <= UE_ARRAY_COUNT(HullLampX); ++Index)
	{
		// Последната е на върха на кулата.
		const bool bTower = Index == UE_ARRAY_COUNT(HullLampX);
		const FVector Place = bTower ? FVector(2330.0, 0.0, 1110.0) : FVector(HullLampX[Index], Index % 2 ? HullLampY : -HullLampY, DeckZ + 95.0);
		UStaticMeshComponent* Lamp = MakeShape(FString::Printf(TEXT("HullLamp%d"), Index), Hull, Place);
		Lamp->SetStaticMesh(Ball.Object);
		Lamp->SetRelativeScale3D(FVector(0.34));
		Lamp->SetCastShadow(false);
		Lamp->SetVisibility(false);
		HullLamps.Add(Lamp);
		UPointLightComponent* Light = CreateDefaultSubobject<UPointLightComponent>(*FString::Printf(TEXT("HullLight%d"), Index));
		Light->SetupAttachment(Hull);
		Light->SetRelativeLocation(Place + FVector(0.0, 0.0, 130.0));
		Light->SetIntensityUnits(ELightUnits::Candelas);
		Light->SetIntensity(bTower ? HullLampCandelas * 0.4f : HullLampCandelas);
		Light->SetAttenuationRadius(2200.f);
		Light->SetSourceRadius(12.f);
		Light->SetLightColor(FLinearColor(0.82f, 1.f, 0.86f));
		Light->SetCastShadows(false);
		Light->SetVolumetricScatteringIntensity(0.f);
		Light->SetVisibility(false);
		HullLights.Add(Light);
	}
	Detail = MakeShape(TEXT("Detail"), Hull, FVector::ZeroVector);
	Detail->SetVisibility(false);
	MouthLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("MouthLight"));
	MouthLight->SetupAttachment(Hull);
	MouthLight->SetRelativeLocation(TowerMouth + FVector(0.0, 0.0, 16.0));
	MouthLight->SetIntensityUnits(ELightUnits::Candelas);
	MouthLight->SetIntensity(60.f);
	MouthLight->SetLightColor(FLinearColor(1.f, 0.07f, 0.03f));
	MouthLight->SetAttenuationRadius(420.f);
	MouthLight->SetSourceRadius(20.f);
	MouthLight->SetCastShadows(false);
	MouthLight->SetVisibility(false);

	Snow = CreateDefaultSubobject<USeaParticles>(TEXT("Snow"));
	Snow->SetupAttachment(RootComponent);
	Bubbles = CreateDefaultSubobject<USeaParticles>(TEXT("Bubbles"));
	Bubbles->SetupAttachment(RootComponent);
	Silt = CreateDefaultSubobject<USeaParticles>(TEXT("Silt"));
	Silt->SetupAttachment(RootComponent);
	Wake = CreateDefaultSubobject<USeaParticles>(TEXT("Wake"));
	Wake->SetupAttachment(RootComponent);

	Eye = CreateDefaultSubobject<USceneCaptureComponent2D>(TEXT("Eye"));
	Eye->SetupAttachment(RootComponent);
	Eye->bCaptureEveryFrame = false;
	Eye->bCaptureOnMovement = false;
	// Суров цвят и разстояние до всяка точка. Водата, експонацията и цветовете са в материала на екрана (M_CameraFeed):
	// крайната обработка на Unreal не се изпълнява за тази камера.
	Eye->CaptureSource = ESceneCaptureSource::SCS_SceneColorSceneDepth;
	Eye->PrimitiveRenderMode = ESceneCapturePrimitiveRenderMode::PRM_UseShowOnlyList;
	// Без отразена светлина и скъпи ефекти.
	Eye->ShowFlags.SetGlobalIllumination(false);
	Eye->ShowFlags.SetLumenGlobalIllumination(false);
	Eye->ShowFlags.SetLumenReflections(false);
	Eye->ShowFlags.SetScreenSpaceReflections(false);
	Eye->ShowFlags.SetAmbientOcclusion(false);
	Eye->ShowFlags.SetDistanceFieldAO(false);
	Eye->ShowFlags.SetFog(false);
	Eye->ShowFlags.SetVolumetricFog(false);
	Eye->ShowFlags.SetAtmosphere(false);
	Eye->ShowFlags.SetSkyLighting(false);
	Eye->ShowFlags.SetMotionBlur(false);
	Eye->ShowFlags.SetTemporalAA(false);
}

void AOuterSea::BeginPlay()
{
	Super::BeginPlay();
	Picture = NewObject<UTextureRenderTarget2D>(this);
	Picture->RenderTargetFormat = RTF_RGBA16f;
	Picture->ClearColor = FLinearColor::Black;
	Picture->InitAutoFormat(PictureSize.X, PictureSize.Y);
	Picture->UpdateResourceImmediate(true);
	Eye->TextureTarget = Picture;
	Eye->ShowOnlyActors = { this };
	bAwake = true;
	SetAwake(false);
}

FText AOuterSea::GetCameraName(EOuterCamera Camera)
{
	switch (Camera)
	{
	case EOuterCamera::Deck: return LOCTEXT("CameraDeck", "КАМ 1  ПАЛУБА");
	case EOuterCamera::Sea: return LOCTEXT("CameraSea", "КАМ 2  ДЪНО");
	case EOuterCamera::Bow: return LOCTEXT("CameraBow", "КАМ 1  НОС");
	case EOuterCamera::Stern: return LOCTEXT("CameraStern", "КАМ 2  КЪРМА");
	default: return LOCTEXT("CameraTower", "КАМ 3  КУЛА");
	}
}

void AOuterSea::Watch()
{
	WatchFrame = GFrameCounter;
	SetAwake(true);
}

void AOuterSea::SetAwake(bool bNewAwake)
{
	if (bAwake == bNewAwake)
	{
		return;
	}
	bAwake = bNewAwake;
	SetActorHiddenInGame(!bAwake);
	TArray<USpotLightComponent*> Lights;
	GetComponents(Lights);
	for (USpotLightComponent* Light : Lights)
	{
		Light->SetVisibility(bAwake && !bFromCapsule);
	}
	if (bAwake)
	{
		// Първата картина излиза веднага.
		PictureTime = 1.f;
	}
}

int32 AOuterSea::GetMount() const
{
	if (Shown == EOuterCamera::Deck)
	{
		return 0;
	}
	if (Shown >= EOuterCamera::Bow)
	{
		return FirstBridgeMount + static_cast<int32>(Shown) - static_cast<int32>(EOuterCamera::Bow);
	}
	// Камерата гледа към борда, от който пада последната ракета.
	return LastMissile > 0 && OuterShaftY[LastMissile - 1] > 0.0 ? 2 : 1;
}

FTransform AOuterSea::GetMissilePose(int32 Missile, float Time) const
{
	const int32 Index = Missile - 1;
	const double Side = FMath::Sign(OuterShaftY[Index]);
	const FVector Tube = Boat.TransformPosition(FVector(OuterShaftX[Index], OuterShaftY[Index], DeckZ - 12.0 - MissileLength / 2.0));
	const FVector Clear = Boat.TransformPosition(FVector(OuterShaftX[Index], OuterShaftY[Index], ClearZ));
	const FQuat Upright = FRotator(0.0, Boat.Rotator().Yaw, 0.0).Quaternion();
	const FRest& Rest = Rests[Index];
	if (Time < FReleaseTimeline::Free)
	{
		// Въздухът я изхвърля рязко, после водата я спира.
		const double Share = FMath::Clamp((Time - FReleaseTimeline::Eject) / (FReleaseTimeline::Free - FReleaseTimeline::Eject), 0.f, 1.f);
		return FTransform(Upright, FMath::Lerp(Tube, Clear, 1.0 - FMath::Pow(1.0 - Share, 2.4)));
	}
	const double Share = FMath::Clamp((Time - FReleaseTimeline::Free) / (FReleaseTimeline::Impact - FReleaseTimeline::Free), 0.f, 1.f);
	const double Out = FMath::SmoothStep(0.0, 0.42, Share);
	FVector Place = FMath::Lerp(Clear, Rest.Place, Out);
	Place.Z = FMath::Lerp(Clear.Z, Rest.Place.Z, FMath::Pow(Share, 2.5));
	// Накланя се навън, ляга настрани и бавно се извърта до посоката, в която ще остане.
	const double Lean = 90.0 * FMath::SmoothStep(0.0, 0.42, Share) + 7.0 * FMath::Sin(Share * 14.0) * Share * (1.0 - Share) * 4.0;
	const double Turn = Rest.Yaw * FMath::SmoothStep(0.25, 1.0, Share);
	const FQuat Fallen = FQuat(FVector::XAxisVector, FMath::DegreesToRadians(-Side * Lean));
	return FTransform(FQuat(FVector::UpVector, FMath::DegreesToRadians(Turn)) * Upright * Fallen, Place);
}

void AOuterSea::Launch(int32 Missile)
{
	const int32 Index = Missile - 1;
	const double Side = FMath::Sign(OuterShaftY[Index]);
	FRest& Rest = Rests[Index];
	Rest.bLaunched = true;
	// Мястото е постоянно: оттук загадка 8 мери разстоянието.
	Rest.Place = Boat.TransformPosition(FVector(OuterShaftX[Index] + 35.0 * (Index - 1.5), Side * RestY, 0.0));
	Rest.Place.Z = SeabedZ + MissileRadius - 16.0;
	const double Yaws[] = { 14.0, -9.0, -17.0, 11.0 };
	Rest.Yaw = Yaws[Index];
	LastMissile = Missile;
	ReleaseTime = 0.f;
}

double AOuterSea::GetDistanceToMissilesKm() const
{
	double Nearest = -1.0;
	for (const FRest& Rest : Rests)
	{
		if (Rest.bLaunched)
		{
			const double Distance = FVector::Dist2D(Rest.Place, Boat.GetLocation());
			Nearest = Nearest < 0.0 ? Distance : FMath::Min(Nearest, Distance);
		}
	}
	return FMath::Max(0.0, Nearest) / 100000.0;
}

int32 AOuterSea::GetDepth() const
{
	return FMath::RoundToInt32(SeabedDepth - (Boat.GetLocation().Z + KeelZ - SeabedZ) / 100.0);
}

void AOuterSea::SaveState(FActorRecord& Record) const
{
	const FVector Place = Boat.GetLocation();
	Record.Numbers = { LastMissile, FMath::RoundToInt32(Place.X), FMath::RoundToInt32(Place.Y), FMath::RoundToInt32(Place.Z), FMath::RoundToInt32(Boat.Rotator().Yaw * 100.0) };
	for (const FRest& Rest : Rests)
	{
		Record.Numbers.Append({ Rest.bLaunched ? 1 : 0, FMath::RoundToInt32(Rest.Place.X), FMath::RoundToInt32(Rest.Place.Y), FMath::RoundToInt32(Rest.Place.Z), FMath::RoundToInt32(Rest.Yaw * 100.0) });
	}
}

void AOuterSea::LoadState(const FActorRecord& Record)
{
	const TArray<int32>& N = Record.Numbers;
	if (N.Num() != 5 + 5 * FBallastRule::MissileCount)
	{
		return;
	}
	LastMissile = N[0];
	Boat = FTransform(FRotator(0.0, N[4] / 100.0, 0.0), FVector(N[1], N[2], N[3]));
	for (int32 Index = 0; Index < FBallastRule::MissileCount; ++Index)
	{
		const int32 At = 5 + 5 * Index;
		Rests[Index] = { N[At] != 0, FVector(N[At + 1], N[At + 2], N[At + 3]), N[At + 4] / 100.0 };
	}
	FinishRelease();
}

void AOuterSea::StrikeRock(const FVector2D& Place)
{
	StrikePlace = FVector(Place, HullAxisZ);
	StrikeTime = 0.f;
}

int32 AOuterSea::GetRockCount() const
{
	int32 Count = 0;
	for (const UInstancedStaticMeshComponent* Kind : Cliffs)
	{
		Count += Kind->GetInstanceCount();
	}
	return Count;
}
int32 AOuterSea::GetFloorCount() const { return SeaFloor->GetInstanceCount(); }

void AOuterSea::LoadAround()
{
	const FVector2D Here(Boat.GetLocation());
	if (FVector2D::DistSquared(Here, LoadedAt) < LoadStep * LoadStep)
	{
		return;
	}
	LoadedAt = Here;
	Seabed->SetVisibility(MissileField.ExpandBy(FloorReach).IsInside(Here));

	TArray<FTransform> Tiles;
	const auto GetCell = [](double Value) { return FMath::FloorToInt32(Value / FloorTile + 0.5); };
	for (int32 X = GetCell(Here.X - FloorReach); X <= GetCell(Here.X + FloorReach); ++X)
	{
		for (int32 Y = GetCell(Here.Y - FloorReach); Y <= GetCell(Here.Y + FloorReach); ++Y)
		{
			const FVector2D Middle(X * FloorTile, Y * FloorTile);
			// Там, където са ракетите, дъното е отделен голям модел.
			if (!MissileField.ExpandBy(-FloorTile / 2.0).IsInside(Middle))
			{
				Tiles.Emplace(FQuat::Identity, FVector(Middle, SeabedZ));
			}
		}
	}
	SeaFloor->ClearInstances();
	SeaFloor->AddInstances(Tiles, false);

	TArray<FTransform> Shapes[RockKinds];
	const TArray<FSeaRock>& Rocks = FSeaMap::Get().Rocks;
	for (int32 Index = 0; Index < Rocks.Num(); ++Index)
	{
		const FVector2D Place = Rocks[Index].Place * 100.0;
		const double Radius = Rocks[Index].Radius * 100.0;
		if (FVector2D::Distance(Place, Here) < RockReach + Radius)
		{
			// На височината на корпуса скалата е точно толкова широка, колкото при удар и на сонара.
			Shapes[(Index * 7 / 3) % RockKinds].Emplace(FRotator(0.0, Index * 77.0, 0.0), FVector(Place, HullAxisZ), FVector(Radius / RockModel, Radius / RockModel, 0.88 + 0.06 * (Index % 5)));
		}
	}
	for (int32 Kind = 0; Kind < RockKinds; ++Kind)
	{
		Cliffs[Kind]->ClearInstances();
		Cliffs[Kind]->AddInstances(Shapes[Kind], false);
	}
}

void AOuterSea::UpdateIris()
{
	const int32 Mount = GetMount();
	if (Mount < FirstBridgeMount)
	{
		return;
	}
	const FVector Lens = GetActorTransform().InverseTransformPosition(Mounts[Mount]->GetComponentLocation());
	const FVector2D Forward = FVector2D(Mounts[Mount]->GetForwardVector()).GetSafeNormal();
	double Nearest = IrisReach;
	for (const FSeaRock& Rock : FSeaMap::Get().Rocks)
	{
		const FVector2D Way = Rock.Place * 100.0 - FVector2D(Lens);
		const double Distance = Way.Size() - Rock.Radius * 100.0;
		if (Distance < Nearest && (Way.GetSafeNormal() | Forward) > 0.45)
		{
			Nearest = Distance;
		}
	}
	// Светлината отслабва с квадрата на разстоянието, а мътната вода изяжда половината на всеки 10 метра.
	const double Meters = FMath::Max(Nearest / 100.0, 0.7);
	const auto Close = [Meters](double Candelas) { return FMath::Clamp(IrisGoal * Meters * Meters / (Candelas * FMath::Pow(0.5, Meters / 10.0)), 0.00001, 1.0); };
	const float Wanted = Close(BridgeLight[0]);
	Iris = Mount == IrisMount ? FMath::FInterpTo(Iris, Wanted, 1.f / PictureRate, 5.f) : Wanted;
	IrisMount = Mount;
	const int32 Index = Mount - FirstBridgeMount;
	// Кърмата и кулата светят слабо по самия корпус: там прегаря само силният прожектор към дъното.
	Floodlights[Mount]->SetIntensity(BridgeLight[Index] * (Index == 0 ? Iris : 1.f));
	KeelLights[Index]->SetIntensity(KeelLight[Index] * FMath::Lerp(Iris, 1.f, Index == 0 ? FMath::Clamp((Nearest - 800.0) / 60000.0, 0.0, 0.03) : 0.15f));
}

void AOuterSea::DimHull(float Share)
{
	for (UPointLightComponent* Light : HullLights)
	{
		Light->SetIntensity(HullLampCandelas * (Light == HullLights.Last() ? 0.4f : 1.f) * Share);
	}
}

void AOuterSea::WatchFrom(const FTransform& Eyes, float Angle, const FIntPoint& Size, ASeaSurface* Surface)
{
	Watch();
	if (!bFromCapsule)
	{
		// От капсулата не свети нито един прожектор на камерите: само лампите на самия корпус.
		bFromCapsule = true;
		TArray<USpotLightComponent*> Spots;
		GetComponents(Spots);
		for (USpotLightComponent* Spot : Spots)
		{
			Spot->SetVisibility(false);
		}
		Wake->Clear();
		Silt->Clear();
		Bubbles->Clear();
	}
	if (!WindowPicture || WindowPicture->SizeX != Size.X || WindowPicture->SizeY != Size.Y)
	{
		WindowPicture = NewObject<UTextureRenderTarget2D>(this);
		WindowPicture->RenderTargetFormat = RTF_RGBA16f;
		WindowPicture->ClearColor = FLinearColor::Black;
		WindowPicture->InitAutoFormat(Size.X, Size.Y);
		WindowPicture->UpdateResourceImmediate(true);
	}
	for (int32 Index = 0; Index < HullLights.Num(); ++Index)
	{
		HullLights[Index]->SetVisibility(!Surface);
		HullLamps[Index]->SetVisibility(!Surface);
	}
	Detail->SetVisibility(!Surface);
	MouthLight->SetVisibility(!Surface);
	const FTransform& Base = Surface ? Surface->GetActorTransform() : GetActorTransform();
	const FTransform World = Eyes * Base;
	Eye->ShowOnlyActors = { Surface ? static_cast<AActor*>(Surface) : this };
	Eye->TextureTarget = WindowPicture;
	Eye->FOVAngle = Angle;
	Eye->SetWorldLocationAndRotation(World.GetLocation(), World.GetRotation());
	if (!Surface)
	{
		LoadAround();
		ArrangeHull(FQuat::Identity);
		Snow->ShowSnow(World.GetLocation(), WaterTime);
		TArray<FVector> Glows;
		for (const UStaticMeshComponent* Lamp : HullLamps)
		{
			Glows.Add(Lamp->GetComponentLocation());
		}
		Silt->ShowHalos(World.GetLocation(), Glows);
	}
	Eye->CaptureScene();
}

void AOuterSea::ArrangeHull(const FQuat& Tilt)
{
	const FVector Axis(-300.0, 0.0, HullAxisZ);
	Hull->SetRelativeTransform(FTransform(-Axis) * FTransform(Tilt, Axis) * Boat);
	for (int32 Index = 0; Index < FBallastRule::MissileCount; ++Index)
	{
		const bool bFlying = Index + 1 == LastMissile && ReleaseTime < FReleaseTimeline::End;
		const float Time = bFlying ? ReleaseTime : FReleaseTimeline::End;
		const float Open = Rests[Index].bLaunched ? FMath::SmoothStep(0.f, FReleaseTimeline::HatchOpen, Time) : 0.f;
		// Моделът е за десния борд, за левия е обърнат.
		Lids[Index]->SetRelativeRotation(FRotator(0.0, OuterShaftY[Index] > 0.0 ? 0.0 : 180.0, -LidAngle * Open));
		Missiles[Index]->SetVisibility(Rests[Index].bLaunched);
		if (Rests[Index].bLaunched)
		{
			Missiles[Index]->SetRelativeTransform(GetMissilePose(Index + 1, Time));
		}
	}
	Propeller->SetRelativeRotation(FRotator(0.0, 0.0, PropellerAngle));
	// При десен завой задният ръб на руля отива надясно.
	Rudder->SetRelativeRotation(FRotator(0.0, -RudderAngle * RudderShare, 0.0));
}

void AOuterSea::Arrange()
{
	LoadAround();
	const UHullSubsystem* Motion = GetWorld()->GetSubsystem<UHullSubsystem>();
	ArrangeHull(Motion ? FHullTilt::ToQuat(Motion->GetTilt()) : FQuat::Identity);
	for (int32 Index = 0; Index < Floodlights.Num(); ++Index)
	{
		Floodlights[Index]->SetVisibility(Index == GetMount());
	}
	for (USpotLightComponent* Light : DeckLights)
	{
		Light->SetVisibility(Shown == EOuterCamera::Deck);
	}
	for (int32 Index = 0; Index < KeelLights.Num(); ++Index)
	{
		KeelLights[Index]->SetVisibility(FirstBridgeMount + Index == GetMount());
	}
	UpdateIris();
	const USceneComponent* Mount = Mounts[GetMount()];
	Eye->SetWorldLocationAndRotation(Mount->GetComponentLocation(), Mount->GetComponentQuat());
	Eye->FOVAngle = MountPlaces[GetMount()].Angle;
	const FVector Eyes = Mount->GetComponentLocation();
	Snow->ShowSnow(Eyes, WaterTime);
	if (Shown == EOuterCamera::Stern && Speed > 0.3)
	{
		Wake->ShowWake(Eyes, Propeller->GetComponentLocation(), Hull->GetForwardVector(), Speed, WaterTime);
	}
	else
	{
		Wake->Clear();
	}
	if (LastMissile > 0 && ReleaseTime < FReleaseTimeline::End)
	{
		Bubbles->ShowBubbles(Eyes, Hull->GetComponentTransform().TransformPosition(FVector(OuterShaftX[LastMissile - 1], OuterShaftY[LastMissile - 1], DeckZ)), ReleaseTime - FReleaseTimeline::Eject);
		Silt->ShowSilt(Eyes, GetActorTransform().TransformPosition(Rests[LastMissile - 1].Place - FVector(0.0, 0.0, 40.0)), ReleaseTime - FReleaseTimeline::Impact);
	}
	else
	{
		Bubbles->Clear();
		// След удар в скала: облакът тръгва от мястото на допира.
		if (StrikeTime < 27.f)
		{
			Silt->ShowSilt(Eyes, GetActorTransform().TransformPosition(StrikePlace), StrikeTime);
		}
		else
		{
			Silt->Clear();
		}
	}
}

void AOuterSea::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	StrikeTime += DeltaTime;
	PropellerAngle = FMath::Fmod(PropellerAngle + Speed * PropellerTurn * DeltaTime, 360.0);
	if (!bAwake)
	{
		return;
	}
	if (GFrameCounter > WatchFrame + 2)
	{
		SetAwake(false);
		return;
	}
	WaterTime += DeltaTime;
	if (bFromCapsule)
	{
		// Картината я иска самата капсула, след като погледът на героя е на мястото си.
		return;
	}
	PictureTime += DeltaTime;
	if (PictureTime >= 1.f / PictureRate)
	{
		PictureTime = FMath::Fmod(PictureTime, 1.f / PictureRate);
		Arrange();
		Eye->CaptureScene();
	}
}

#undef LOCTEXT_NAMESPACE
