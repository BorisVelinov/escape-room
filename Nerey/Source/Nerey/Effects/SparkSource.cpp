#include "Effects/SparkSource.h"

#include "Components/PointLightComponent.h"
#include "Core/NereyUserSettings.h"
#include "Effects/SmokeComponent.h"
#include "Effects/SparkComponent.h"
#include "Kismet/GameplayStatics.h"

ASparkSource::ASparkSource()
{
	PrimaryActorTick.bCanEverTick = true;
	Sparks = CreateDefaultSubobject<USparkComponent>(TEXT("Sparks"));
	SetRootComponent(Sparks);

	Smoke = CreateDefaultSubobject<USmokeComponent>(TEXT("Smoke"));
	Smoke->SetupAttachment(Sparks);

	Light = CreateDefaultSubobject<UPointLightComponent>(TEXT("Light"));
	Light->SetupAttachment(Sparks);
	Light->SetIntensityUnits(ELightUnits::Candelas);
	Light->SetIntensity(0.f);
	Light->SetLightColor(FLinearColor(0.6f, 0.78f, 1.f));
	Light->SetAttenuationRadius(500.f);
	Light->SetVisibility(false);
}

void ASparkSource::OnPuzzleResult(EPuzzleResult Result)
{
	if (Result == EPuzzleResult::Solved)
	{
		bActive = false;
		Smoke->Stop();
	}
	else if (Result == EPuzzleResult::TooHigh)
	{
		Repeats = 3;
		NextSpark = 0.f;
	}
}

void ASparkSource::OnPuzzleRestored()
{
	bActive = false;
	Smoke->Stop();
}

void ASparkSource::Spark()
{
	Sparks->Burst(FMath::RandRange(10, 28), FVector(-0.1, -0.5, -0.6), 55.f, 260.f);
	Flash = 1.f;
	if (!Sounds.IsEmpty())
	{
		UGameplayStatics::PlaySoundAtLocation(this, Sounds[FMath::RandHelper(Sounds.Num())], GetActorLocation(),
			FMath::FRandRange(0.8f, 1.f), FMath::FRandRange(0.9f, 1.15f));
	}
}

void ASparkSource::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	NextSpark -= DeltaTime;
	if (bActive && NextSpark <= 0.f)
	{
		Spark();
		Repeats = Repeats > 0 ? Repeats - 1 : FMath::RandRange(0, 3);
		NextSpark = Repeats > 0 ? FMath::FRandRange(0.08f, 0.3f) : FMath::FRandRange(Pause.X, Pause.Y);
	}
	if (Flash > 0.f)
	{
		const bool bCalm = UNereyUserSettings::IsCalm();
		Flash = FMath::Max(0.f, Flash - DeltaTime * (bCalm ? 2.f : 7.f));
		Light->SetIntensity(LightIntensity * Flash * (bCalm ? UNereyUserSettings::GetFlashShare() : FMath::FRandRange(0.4f, 1.f)));
		Light->SetVisibility(Flash > 0.f);
	}
}
