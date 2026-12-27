#include "World/MissileHall.h"

#include "Components/AudioComponent.h"
#include "Core/StorySubsystem.h"
#include "Effects/SmokeComponent.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/ReverbEffect.h"

namespace
{
	const FName HallEchoTag(TEXT("MissileHall"));
	constexpr float HumRise = 6.f;
}

AMissileHall::AMissileHall()
{
	PrimaryActorTick.bCanEverTick = true;
	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));

	Hum = CreateDefaultSubobject<UAudioComponent>(TEXT("Hum"));
	Hum->SetupAttachment(RootComponent);
	Hum->bAutoActivate = false;

	Mist = CreateDefaultSubobject<USmokeComponent>(TEXT("Mist"));
	Mist->SetupAttachment(RootComponent);
	// Нулата е на пода. Тънък е: шахтите и табелите трябва да се четат през него.
	Mist->Setup({ 2.2f, 11.f, 9.f, FVector2D(50.0, 170.0), FVector(300.0, 250.0, 4.0), FVector::ZeroVector, 5.f, 0.f, 0.3f });
}

void AMissileHall::BeginPlay()
{
	Super::BeginPlay();
	if (UStorySubsystem* Story = GetWorld()->GetSubsystem<UStorySubsystem>())
	{
		Story->OnProgress.AddUObject(this, &AMissileHall::HandleProgress);
		HandleProgress(Story->GetProgress());
	}
}

void AMissileHall::EndPlay(const EEndPlayReason::Type Reason)
{
	if (bEcho)
	{
		UGameplayStatics::DeactivateReverbEffect(this, HallEchoTag);
	}
	Super::EndPlay(Reason);
}

bool AMissileHall::IsHumming() const { return Hum->IsPlaying(); }

void AMissileHall::HandleProgress(int32 Progress)
{
	if (Progress >= PoweredAfterPuzzle && !Hum->IsPlaying())
	{
		Hum->FadeIn(HumRise, HumVolume);
	}
}

void AMissileHall::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	const APawn* Player = UGameplayStatics::GetPlayerPawn(this, 0);
	const bool bInside = Player && FBox(-HalfSize, HalfSize).IsInside(Player->GetActorLocation() - GetActorLocation());
	if (bInside != bEcho && Echo)
	{
		bEcho = bInside;
		bEcho ? UGameplayStatics::ActivateReverbEffect(this, Echo, HallEchoTag, 2.f, 0.7f, 1.2f) : UGameplayStatics::DeactivateReverbEffect(this, HallEchoTag);
	}
}
