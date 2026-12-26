#include "World/NereyAtmosphere.h"

#include "Components/AudioComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/ReverbEffect.h"

ANereyAtmosphere::ANereyAtmosphere()
{
	PrimaryActorTick.bCanEverTick = true;

	Fog = CreateDefaultSubobject<UExponentialHeightFogComponent>(TEXT("Fog"));
	SetRootComponent(Fog);

	const auto MakeLoop = [this](FName Name)
	{
		UAudioComponent* Loop = CreateDefaultSubobject<UAudioComponent>(Name);
		Loop->SetupAttachment(Fog);
		Loop->bAllowSpatialization = false;
		Loop->bAutoActivate = false;
		return Loop;
	};
	Rumble = MakeLoop(TEXT("Rumble"));
	Hum = MakeLoop(TEXT("Hum"));
}

void ANereyAtmosphere::BeginPlay()
{
	Super::BeginPlay();
	Fog->SetFogDensity(HazeDensity);
	Rumble->FadeIn(6.f, RumbleVolume);
	if (Reverb)
	{
		UGameplayStatics::ActivateReverbEffect(this, Reverb, TEXT("Compartment"), 1.f, 0.6f);
	}
}

void ANereyAtmosphere::OnPuzzleResult(EPuzzleResult Result)
{
	if (Result == EPuzzleResult::Solved && !bPower)
	{
		bPower = true;
		Hum->FadeIn(5.f, HumVolume);
	}
}

void ANereyAtmosphere::OnPuzzleRestored()
{
	bPower = true;
	Clearing = 1.f;
	Fog->SetFogDensity(HazeDensity * ClearShare);
	Hum->FadeIn(1.f, HumVolume);
}

void ANereyAtmosphere::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (bPower && Clearing < 1.f)
	{
		Clearing = FMath::Min(1.f, Clearing + DeltaTime / FMath::Max(ClearingTime, 0.1f));
		Fog->SetFogDensity(HazeDensity * FMath::Lerp(1.f, ClearShare, FMath::SmoothStep(0.f, 1.f, Clearing)));
	}

	NextCreak -= DeltaTime;
	if (NextCreak <= 0.f && !CreakSounds.IsEmpty())
	{
		// Идва от случайно място по корпуса около играча.
		const APawn* Player = UGameplayStatics::GetPlayerPawn(this, 0);
		const FVector Center = Player ? Player->GetActorLocation() : GetActorLocation();
		const FVector Where = Center + FVector(FMath::FRandRange(-1.0, 1.0), FMath::FRandRange(-1.0, 1.0), 0.4).GetSafeNormal() * 400.0;
		UGameplayStatics::PlaySoundAtLocation(this, CreakSounds[FMath::RandHelper(CreakSounds.Num())], Where,
			FMath::FRandRange(0.6f, 1.f), FMath::FRandRange(0.85f, 1.1f));
		NextCreak = FMath::FRandRange(CreakPause.X, CreakPause.Y);
	}
}
