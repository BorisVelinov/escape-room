#include "World/NereyLamp.h"

#include "Components/PointLightComponent.h"
#include "Components/SpotLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Core/NereyUserSettings.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "TimerManager.h"

namespace
{
	constexpr float FlickerOutDuration = 1.8f;
	constexpr float FlashOutDuration = 0.18f;
	constexpr float TurnOnDuration = 1.1f;
}

ANereyLamp::ANereyLamp()
{
	PrimaryActorTick.bCanEverTick = true;

	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));

	const auto MakePart = [this](FName Name)
	{
		UStaticMeshComponent* Part = CreateDefaultSubobject<UStaticMeshComponent>(Name);
		Part->SetupAttachment(RootComponent);
		Part->SetMobility(EComponentMobility::Movable);
		Part->SetCastShadow(false);
		return Part;
	};
	Glass = MakePart(TEXT("Glass"));
	Housing = MakePart(TEXT("Housing"));
	Cover = MakePart(TEXT("Cover"));

	Light = CreateDefaultSubobject<UPointLightComponent>(TEXT("Light"));
	Light->SetupAttachment(RootComponent);
	Light->SetIntensityUnits(ELightUnits::Candelas);
	Light->SetAttenuationRadius(900.f);
	Light->SetSourceRadius(4.f);

	Beam = CreateDefaultSubobject<USpotLightComponent>(TEXT("Beam"));
	Beam->SetupAttachment(Glass);
	Beam->SetIntensityUnits(ELightUnits::Candelas);
	Beam->SetAttenuationRadius(1100.f);
	Beam->SetInnerConeAngle(12.f);
	Beam->SetOuterConeAngle(34.f);
	Beam->SetSourceRadius(2.f);
	Beam->SetVisibility(false);
}

void ANereyLamp::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	Light->SetLightColor(Color);
	Beam->SetLightColor(Color);
	ApplyBrightness(bEmergency ? 1.f : 0.f);
}

void ANereyLamp::BeginPlay()
{
	Super::BeginPlay();
	GlassMaterial = Glass->CreateDynamicMaterialInstance(FMath::Max(Glass->GetMaterialIndex(TEXT("Glow")), 0));
	if (GlassMaterial)
	{
		GlassMaterial->SetVectorParameterValue(TEXT("Color"), Color);
	}
	ApplyBrightness(bEmergency ? 1.f : 0.f);
}

void ANereyLamp::ApplyBrightness(float NewBrightness)
{
	Brightness = NewBrightness;
	Light->SetIntensity(Intensity * Brightness);
	Light->SetVisibility(Brightness > 0.f);
	Beam->SetIntensity(BeamIntensity * Brightness);
	Beam->SetVisibility(BeamIntensity * Brightness > 0.f);
	if (GlassMaterial)
	{
		GlassMaterial->SetScalarParameterValue(TEXT("Glow"), GlassGlow * Brightness);
	}
}

void ANereyLamp::SetMode(EMode NewMode)
{
	Mode = NewMode;
	ModeTime = 0.f;
	NextFlickerTime = 0.f;
}

void ANereyLamp::OnPuzzleResult(EPuzzleResult Result)
{
	if (Result == EPuzzleResult::Solved)
	{
		if (SolvedDelay > 0.f)
		{
			GetWorldTimerManager().SetTimer(SolvedTimer, this, &ANereyLamp::HandleSolved, SolvedDelay, false);
		}
		else
		{
			HandleSolved();
		}
		return;
	}
	if (bEmergency)
	{
		return;
	}
	switch (Result)
	{
	case EPuzzleResult::TooLow: SetMode(EMode::FlickerOut); break;
	case EPuzzleResult::TooHigh: SetMode(EMode::FlashOut); break;
	default: break;
	}
}

void ANereyLamp::HandleSolved()
{
	SetMode(bEmergency ? EMode::FlashOut : EMode::TurnOn);
}

void ANereyLamp::OnPuzzleRestored()
{
	SetMode(EMode::Steady);
	ApplyBrightness(bEmergency ? 0.f : 1.f);
}

void ANereyLamp::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	if (SpinSpeed != 0.f && Brightness > 0.f)
	{
		Glass->AddLocalRotation(FRotator(0.0, 360.0 * SpinSpeed * UNereyUserSettings::GetFlashShare() * DeltaTime, 0.0));
	}
	if (Mode == EMode::Steady)
	{
		return;
	}
	ModeTime += DeltaTime;

	if (Mode == EMode::FlashOut)
	{
		const bool bDone = ModeTime >= FlashOutDuration;
		ApplyBrightness(bDone ? 0.f : 1.f);
		Mode = bDone ? EMode::Steady : Mode;
		return;
	}

	const bool bTurningOn = Mode == EMode::TurnOn;
	const float Progress = ModeTime / (bTurningOn ? TurnOnDuration : FlickerOutDuration);
	if (Progress >= 1.f)
	{
		ApplyBrightness(bTurningOn ? 1.f : 0.f);
		Mode = EMode::Steady;
	}
	else if (UNereyUserSettings::IsCalm())
	{
		// Без примигване: плавно светва или плавно гасне.
		ApplyBrightness(bTurningOn ? Progress : 0.4f * FMath::Sin(Progress * UE_PI));
	}
	else if (ModeTime >= NextFlickerTime)
	{
		const float Strength = bTurningOn ? Progress : 1.f - Progress;
		ApplyBrightness(FMath::FRand() < 0.35f + 0.5f * Strength ? FMath::FRandRange(0.15f, 0.7f) * (0.4f + Strength) : 0.f);
		NextFlickerTime = ModeTime + FMath::FRandRange(0.03f, 0.14f);
	}
}
