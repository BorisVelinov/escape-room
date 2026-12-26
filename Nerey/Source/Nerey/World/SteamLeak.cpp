#include "World/SteamLeak.h"

#include "Components/AudioComponent.h"
#include "Components/BoxComponent.h"
#include "Components/LocalFogVolumeComponent.h"
#include "Effects/DripComponent.h"
#include "Effects/SmokeComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Player/NereyCharacter.h"

namespace
{
	/** Къде е пробивът спрямо нулата. */
	const FVector LeakPoint(0.0, -60.0, 137.0);
}

ASteamLeak::ASteamLeak()
{
	PrimaryActorTick.bCanEverTick = true;
	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));

	const auto MakeBox = [this](FName Name, const FVector& Extent)
	{
		UBoxComponent* Box = CreateDefaultSubobject<UBoxComponent>(Name);
		Box->SetupAttachment(RootComponent);
		Box->SetRelativeLocation(FVector(0.0, 0.0, 120.0));
		Box->SetBoxExtent(Extent);
		Box->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
		Box->SetCollisionResponseToAllChannels(ECR_Ignore);
		return Box;
	};
	PushZone = MakeBox(TEXT("PushZone"), FVector(70.0, 110.0, 130.0));
	PushZone->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
	Barrier = MakeBox(TEXT("Barrier"), FVector(20.0, 110.0, 130.0));
	Barrier->SetCollisionResponseToChannel(ECC_Pawn, ECR_Block);
	Barrier->SetGenerateOverlapEvents(false);

	Fog = CreateDefaultSubobject<ULocalFogVolumeComponent>(TEXT("Fog"));
	Fog->SetupAttachment(RootComponent);
	Fog->SetRelativeLocation(FVector(15.0, 0.0, 125.0));
	Fog->SetRelativeScale3D(FVector(190.0 / ULocalFogVolumeComponent::GetBaseVolumeSize()));
	Fog->RadialFogExtinction = FogDensity;
	Fog->HeightFogExtinction = 0.f;
	Fog->FogPhaseG = 0.35f;

	const auto MakeSteam = [this](FName Name, const FVector& Place, const FSteamLook& Look)
	{
		USmokeComponent* Steam = CreateDefaultSubobject<USmokeComponent>(Name);
		Steam->SetupAttachment(RootComponent);
		Steam->SetRelativeLocation(Place);
		Steam->Setup(Look);
		return Steam;
	};
	Curtain = MakeSteam(TEXT("Curtain"), FVector(0.0, 5.0, 100.0), { 20.f, 3.2f, 26.f, FVector2D(60.0, 150.0), FVector(40.0, 66.0, 85.0), FVector(0.0, 8.0, 0.0), 22.f, 0.f, 3.4f });
	Jet = MakeSteam(TEXT("Jet"), LeakPoint, { 46.f, 0.9f, 0.f, FVector2D(8.0, 90.0), FVector(2.0, 1.0, 1.5), FVector(-25.0, 360.0, -45.0), 45.f, 2.6f, 4.2f });
	Burst = MakeSteam(TEXT("Burst"), LeakPoint, { 46.f, 1.5f, 0.f, FVector2D(12.0, 170.0), FVector(3.0, 2.0, 4.0), FVector(-430.0, 230.0, 10.0), 95.f, 2.1f, 3.4f });
	Burst->SetEmitting(false);

	Drips = CreateDefaultSubobject<UDripComponent>(TEXT("Drips"));
	Drips->SetupAttachment(RootComponent);

	Hiss = CreateDefaultSubobject<UAudioComponent>(TEXT("Hiss"));
	Hiss->SetupAttachment(RootComponent);
	Hiss->SetRelativeLocation(FVector(0.0, -30.0, 140.0));
	Hiss->bAutoActivate = false;
}

void ASteamLeak::BeginPlay()
{
	Super::BeginPlay();
	Fog->SetRadialFogExtinction(FogDensity);
	Hiss->FadeIn(2.f, HissVolume);
}

bool ASteamLeak::IsHissing() const { return Hiss->IsPlaying(); }

void ASteamLeak::Stop()
{
	bActive = false;
	BurstTime = 0.f;
	Burst->SetEmitting(false);
	PushZone->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Barrier->SetCollisionEnabled(ECollisionEnabled::NoCollision);
}

void ASteamLeak::OnPuzzleRestored()
{
	Stop();
	Hiss->Stop();
	Thickness = 0.f;
	Jet->Stop();
	Curtain->Stop();
	Fog->SetRadialFogExtinction(0.f);
}

void ASteamLeak::OnPuzzleResult(EPuzzleResult Result)
{
	if (Result == EPuzzleResult::Solved)
	{
		Stop();
		Hiss->FadeOut(1.4f, 0.f);
		UGameplayStatics::PlaySoundAtLocation(this, StopSound, Hiss->GetComponentLocation());
	}
	else if (Result == EPuzzleResult::TooHigh && bActive)
	{
		BurstTime = BurstDuration;
		Burst->SetEmitting(true);
		if (ANereyCharacter* Hero = Cast<ANereyCharacter>(UGameplayStatics::GetPlayerPawn(this, 0)))
		{
			Hero->Shake(BurstDuration);
		}
	}
}

void ASteamLeak::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	if (BurstTime > 0.f)
	{
		BurstTime -= DeltaTime;
		if (BurstTime <= 0.f)
		{
			Burst->SetEmitting(false);
		}
	}
	if (bActive)
	{
		PushBack();
	}
	else if (Thickness > 0.f)
	{
		// Струята секва първа, после спират валмата, а мъглата се разнася последна.
		Thickness = FMath::Max(0.f, Thickness - DeltaTime / FMath::Max(ClearingTime, 0.1f));
		Jet->SetRateScale(FMath::Clamp((Thickness - 0.85f) / 0.15f, 0.f, 1.f));
		Curtain->SetRateScale(FMath::Clamp((Thickness - 0.5f) / 0.5f, 0.f, 1.f));
		Fog->SetRadialFogExtinction(FogDensity * FMath::Square(Thickness));
	}
}

void ASteamLeak::PushBack()
{
	TArray<AActor*> Inside;
	PushZone->GetOverlappingActors(Inside, ANereyCharacter::StaticClass());
	for (AActor* Actor : Inside)
	{
		// Винаги натам, откъдето е дошъл.
		const FVector Forward = GetActorForwardVector();
		const double Side = FVector::DotProduct(Actor->GetActorLocation() - GetActorLocation(), Forward) > 0.0 ? 1.0 : -1.0;
		UCharacterMovementComponent* Movement = CastChecked<ANereyCharacter>(Actor)->GetCharacterMovement();
		Movement->Velocity = Forward * Side * PushSpeed + FVector(0.0, 0.0, Movement->Velocity.Z);
	}
}
