#include "World/SteamLeak.h"

#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Effects/SmokeComponent.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Player/NereyCharacter.h"
#include "UObject/ConstructorHelpers.h"

ASteamLeak::ASteamLeak()
{
	PrimaryActorTick.bCanEverTick = true;
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CylinderFinder(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));

	// Нулата е на пода в средата на парата.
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

	Pipe = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Pipe"));
	Pipe->SetupAttachment(RootComponent);
	Pipe->SetStaticMesh(CylinderFinder.Object);
	Pipe->SetRelativeLocation(FVector(0.0, -68.0, 120.0));
	Pipe->SetRelativeScale3D(FVector(0.14, 0.14, 2.4));

	const auto MakeSteam = [this](FName Name, const FVector& Place, const FSteamLook& Look)
	{
		USmokeComponent* Steam = CreateDefaultSubobject<USmokeComponent>(Name);
		Steam->SetupAttachment(RootComponent);
		Steam->SetRelativeLocation(Place);
		Steam->Setup(Look);
		return Steam;
	};
	Curtain = MakeSteam(TEXT("Curtain"), FVector(0.0, 0.0, 105.0), { 26.f, 2.6f, 22.f, FVector2D(80.0, 150.0), FVector(30.0, 62.0, 85.0), FVector(0.0, 12.0, 0.0), 14.f, 0.f, 3.5f });
	Jet = MakeSteam(TEXT("Jet"), FVector(0.0, -58.0, 135.0), { 30.f, 0.9f, 0.f, FVector2D(8.0, 80.0), FVector(2.0, 1.0, 3.0), FVector(-20.0, 330.0, -50.0), 40.f, 2.6f, 3.f });
	Burst = MakeSteam(TEXT("Burst"), FVector(-6.0, -56.0, 150.0), { 60.f, 1.3f, 0.f, FVector2D(12.0, 150.0), FVector(3.0, 2.0, 6.0), FVector(-420.0, 260.0, 20.0), 90.f, 2.2f, 2.5f });
	Burst->SetEmitting(false);
}

void ASteamLeak::OnPuzzleResult(EPuzzleResult Result)
{
	if (Result == EPuzzleResult::Solved)
	{
		bActive = false;
		BurstTime = 0.f;
		for (USmokeComponent* Steam : { Curtain.Get(), Jet.Get(), Burst.Get() })
		{
			Steam->SetEmitting(false);
		}
		PushZone->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Barrier->SetCollisionEnabled(ECollisionEnabled::NoCollision);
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
	if (!bActive)
	{
		return;
	}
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
