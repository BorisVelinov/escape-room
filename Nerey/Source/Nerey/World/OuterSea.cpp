#include "World/OuterSea.h"

#include "Components/SceneCaptureComponent2D.h"
#include "Components/SpotLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Core/HullSubsystem.h"
#include "Core/NereySave.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Engine/World.h"
#include "World/SeaParticles.h"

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
		{ FVector(520.0, 0.0, 1010.0), FVector(-1050.0, 0.0, 830.0), 70.f },
		{ FVector(-330.0, -640.0, -260.0), FVector(-1010.0, -1300.0, -2400.0), 64.f },
		{ FVector(-330.0, 640.0, -260.0), FVector(-1010.0, 1300.0, -2400.0), 64.f } };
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
	Hull = CreateDefaultSubobject<USceneComponent>(TEXT("Hull"));
	Hull->SetupAttachment(RootComponent);
	HullShape = MakeShape(TEXT("HullShape"), Hull, FVector::ZeroVector);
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
		USpotLightComponent* Light = MakeLight(FString::Printf(TEXT("Floodlight%d"), Index), Mount, Index ? 3400.f : 2600.f, Index ? 46.f : 44.f, 4200.f, true);
		// Прожекторът е встрани от обектива: иначе частиците заслепяват.
		Light->SetRelativeLocation(FVector(-10.0, 70.0, 35.0));
		Floodlights.Add(Light);
	}
	for (int32 Side = 0; Side < 2; ++Side)
	{
		// Лампите на палубата светят ниско и отстрани, за да личат капаците.
		const FVector Place(-430.0, Side ? 270.0 : -270.0, DeckZ + 190.0);
		USpotLightComponent* Light = MakeLight(FString::Printf(TEXT("DeckLight%d"), Side), Hull, 90.f, 60.f, 1800.f, false);
		Light->SetRelativeLocationAndRotation(Place, (FVector(-1100.0, 0.0, DeckZ) - Place).Rotation());
		DeckLights.Add(Light);
	}

	Snow = CreateDefaultSubobject<USeaParticles>(TEXT("Snow"));
	Snow->SetupAttachment(RootComponent);
	Bubbles = CreateDefaultSubobject<USeaParticles>(TEXT("Bubbles"));
	Bubbles->SetupAttachment(RootComponent);
	Silt = CreateDefaultSubobject<USeaParticles>(TEXT("Silt"));
	Silt->SetupAttachment(RootComponent);

	Eye = CreateDefaultSubobject<USceneCaptureComponent2D>(TEXT("Eye"));
	Eye->SetupAttachment(RootComponent);
	Eye->bCaptureEveryFrame = false;
	Eye->bCaptureOnMovement = false;
	Eye->CaptureSource = ESceneCaptureSource::SCS_FinalColorLDR;
	Eye->PrimitiveRenderMode = ESceneCapturePrimitiveRenderMode::PRM_UseShowOnlyList;
	// Само това, което стара камера би видяла в мътна вода: без отразена светлина и скъпи ефекти.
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
	Eye->ShowFlags.SetEyeAdaptation(true);
	FPostProcessSettings& Look = Eye->PostProcessSettings;
	Look.bOverride_DynamicGlobalIlluminationMethod = true;
	Look.DynamicGlobalIlluminationMethod = EDynamicGlobalIlluminationMethod::None;
	Look.bOverride_ReflectionMethod = true;
	Look.ReflectionMethod = EReflectionMethod::None;
	Look.bOverride_AutoExposureMethod = true;
	Look.AutoExposureMethod = EAutoExposureMethod::AEM_Manual;
	Look.bOverride_AutoExposureApplyPhysicalCameraExposure = true;
	Look.AutoExposureApplyPhysicalCameraExposure = false;
	Look.bOverride_AutoExposureBias = true;
	Look.AutoExposureBias = 2.7f;
	Look.bOverride_VignetteIntensity = true;
	Look.VignetteIntensity = 0.75f;
	Look.bOverride_FilmGrainIntensity = true;
	Look.FilmGrainIntensity = 0.f;
	Look.bOverride_BloomIntensity = true;
	Look.BloomIntensity = 0.9f;
	Look.bOverride_ColorSaturation = true;
	Look.ColorSaturation = FVector4(1.0, 1.0, 1.0, 0.45);
	Look.bOverride_ColorGain = true;
	Look.ColorGain = FVector4(0.82, 1.06, 0.88, 1.0);
}

void AOuterSea::BeginPlay()
{
	Super::BeginPlay();
	Picture = NewObject<UTextureRenderTarget2D>(this);
	Picture->RenderTargetFormat = RTF_RGBA8_SRGB;
	Picture->ClearColor = FLinearColor::Black;
	Picture->InitAutoFormat(PictureSize.X, PictureSize.Y);
	Picture->UpdateResourceImmediate(true);
	Eye->TextureTarget = Picture;
	Eye->ShowOnlyActors = { this };
	if (WaterMaterial)
	{
		Eye->PostProcessSettings.WeightedBlendables.Array = { FWeightedBlendable(1.f, WaterMaterial) };
	}
	bAwake = true;
	SetAwake(false);
}

FText AOuterSea::GetCameraName(EOuterCamera Camera)
{
	return Camera == EOuterCamera::Deck ? LOCTEXT("CameraDeck", "КАМ 1  ПАЛУБА") : LOCTEXT("CameraSea", "КАМ 2  ДЪНО");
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
		Light->SetVisibility(bAwake);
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

void AOuterSea::Arrange()
{
	const UHullSubsystem* Motion = GetWorld()->GetSubsystem<UHullSubsystem>();
	const FQuat Tilt = Motion ? FHullTilt::ToQuat(Motion->GetTilt()) : FQuat::Identity;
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
	for (int32 Index = 0; Index < Floodlights.Num(); ++Index)
	{
		Floodlights[Index]->SetVisibility(Index == GetMount());
	}
	for (USpotLightComponent* Light : DeckLights)
	{
		Light->SetVisibility(Shown == EOuterCamera::Deck);
	}

	const USceneComponent* Mount = Mounts[GetMount()];
	Eye->SetWorldLocationAndRotation(Mount->GetComponentLocation(), Mount->GetComponentQuat());
	Eye->FOVAngle = MountPlaces[GetMount()].Angle;
	const FVector Eyes = Mount->GetComponentLocation();
	Snow->ShowSnow(Eyes, WaterTime);
	if (LastMissile > 0 && ReleaseTime < FReleaseTimeline::End)
	{
		Bubbles->ShowBubbles(Eyes, Hull->GetComponentTransform().TransformPosition(FVector(OuterShaftX[LastMissile - 1], OuterShaftY[LastMissile - 1], DeckZ)), ReleaseTime - FReleaseTimeline::Eject);
		Silt->ShowSilt(Eyes, GetActorTransform().TransformPosition(Rests[LastMissile - 1].Place - FVector(0.0, 0.0, 40.0)), ReleaseTime - FReleaseTimeline::Impact);
	}
	else
	{
		Bubbles->Clear();
		Silt->Clear();
	}
}

void AOuterSea::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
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
	PictureTime += DeltaTime;
	if (PictureTime >= 1.f / PictureRate)
	{
		PictureTime = FMath::Fmod(PictureTime, 1.f / PictureRate);
		Arrange();
		Eye->CaptureScene();
	}
}

#undef LOCTEXT_NAMESPACE
