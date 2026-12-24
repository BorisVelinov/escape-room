#include "World/NereyLamp.h"

#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"

namespace
{
	constexpr float FlickerOutDuration = 1.8f;
	constexpr float FlashOutDuration = 0.18f;
	constexpr float TurnOnDuration = 1.1f;
}

ANereyLamp::ANereyLamp()
{
	PrimaryActorTick.bCanEverTick = true;

	Glass = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Glass"));
	Glass->SetMobility(EComponentMobility::Movable);
	Glass->SetCastShadow(false);
	SetRootComponent(Glass);

	Light = CreateDefaultSubobject<UPointLightComponent>(TEXT("Light"));
	Light->SetupAttachment(Glass);
	Light->SetUsingAbsoluteScale(true);
	Light->SetIntensityUnits(ELightUnits::Candelas);
	Light->SetAttenuationRadius(900.f);
	Light->SetSourceRadius(4.f);
}

void ANereyLamp::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	Light->SetLightColor(Color);
	ApplyBrightness(bEmergency ? 1.f : 0.f);
}

void ANereyLamp::BeginPlay()
{
	Super::BeginPlay();
	GlassMaterial = Glass->CreateDynamicMaterialInstance(0);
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
	if (bEmergency)
	{
		if (Result == EPuzzleResult::Solved)
		{
			SetMode(EMode::FlashOut);
		}
		return;
	}
	switch (Result)
	{
	case EPuzzleResult::TooLow: SetMode(EMode::FlickerOut); break;
	case EPuzzleResult::TooHigh: SetMode(EMode::FlashOut); break;
	case EPuzzleResult::Solved: SetMode(EMode::TurnOn); break;
	}
}

void ANereyLamp::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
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
	else if (ModeTime >= NextFlickerTime)
	{
		const float Strength = bTurningOn ? Progress : 1.f - Progress;
		ApplyBrightness(FMath::FRand() < 0.35f + 0.5f * Strength ? FMath::FRandRange(0.15f, 0.7f) * (0.4f + Strength) : 0.f);
		NextFlickerTime = ModeTime + FMath::FRandRange(0.03f, 0.14f);
	}
}
