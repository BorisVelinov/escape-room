#include "World/Ladder.h"

#include "Components/BoxComponent.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Player/NereyCharacter.h"
#include "World/HingedDoor.h"

#define LOCTEXT_NAMESPACE "Nerey"

namespace
{
	/** Сантиметри в секунда. */
	constexpr float ClimbSpeed = 115.f;
	/** Разстояние между стъпалата, от които се чува стъпка. */
	constexpr float RungStep = 50.f;
	/** Който е толкова близо до средата на отвора, вече е в него. */
	constexpr double ShaftReach = 40.0;
}

ALadder::ALadder()
{
	PrimaryActorTick.bCanEverTick = true;
	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));
	Grip = CreateDefaultSubobject<UBoxComponent>(TEXT("Grip"));
	Grip->SetupAttachment(RootComponent);
	Grip->SetRelativeLocation(FVector(0.0, 0.0, 150.0));
	Grip->SetBoxExtent(FVector(20.0, 6.0, 138.0));
	Grip->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	Grip->SetCollisionResponseToAllChannels(ECR_Ignore);
	Grip->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
	UpText = LOCTEXT("ClimbUp", "Качи се");
	DownText = LOCTEXT("ClimbDown", "Слез");
}

UPrimitiveComponent* ALadder::GetGrip() const { return Grip; }

bool ALadder::IsAbove(const ANereyCharacter& Player) const
{
	return Player.GetActorLocation().Z > GetActorLocation().Z + Height * 0.75;
}

FText ALadder::GetInteractionPrompt(const ANereyCharacter& Player, const UPrimitiveComponent* Part) const
{
	if (IsClimbing())
	{
		return FText::GetEmpty();
	}
	if (Hatch && Hatch->IsLocked())
	{
		return Hatch->GetInteractionPrompt(Player, nullptr);
	}
	return IsAbove(Player) ? DownText : UpText;
}

void ALadder::Interact(ANereyCharacter& Player, UPrimitiveComponent* Part)
{
	if (!IsClimbing() && !(Hatch && Hatch->IsLocked()))
	{
		Climb(Player, !IsAbove(Player));
	}
}

void ALadder::Climb(ANereyCharacter& Player, bool bUp)
{
	const double Half = Player.GetCapsuleComponent()->GetScaledCapsuleHalfHeight() + 2.5;
	const FVector Base = GetActorLocation() + FVector(0.0, 0.0, Half);
	const FVector Low = Base + Shaft, High = Base + Shaft + FVector(0.0, 0.0, TopStep.Z);
	const FVector Now = Player.GetActorLocation();
	// Първо до отвора, после по стълбата и накрая встрани на пода.
	Path = bUp ? TArray<FVector>{ Now, Low, High, Base + TopStep } : TArray<FVector>{ Now, FVector(High.X, High.Y, FMath::Max(Now.Z, Low.Z)), Low, Base + LowStep };
	Climber = &Player;
	Walked = 0.f;
	NextStep = RungStep;
	OpenWait = 0.f;
	Player.GetCharacterMovement()->StopMovementImmediately();
	Player.GetCharacterMovement()->DisableMovement();
	if (Hatch && !Hatch->IsFullyOpen())
	{
		if (Hatch->IsFullyClosed())
		{
			Hatch->Interact(Player, nullptr);
		}
		OpenWait = 6.f;
	}
}

void ALadder::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	ANereyCharacter* Player = Climber.Get();
	if (!Player)
	{
		Player = Cast<ANereyCharacter>(UGameplayStatics::GetPlayerPawn(this, 0));
		if (!Player || !Player->GetCharacterMovement()->IsFalling())
		{
			return;
		}
		const FVector Offset = Player->GetActorLocation() - GetActorLocation() - Shaft;
		if (Offset.Size2D() < ShaftReach && Offset.Z > 130.0 && Offset.Z < Height + 100.0)
		{
			Climb(*Player, false);
		}
		return;
	}
	if (OpenWait > 0.f)
	{
		OpenWait -= DeltaTime;
		if (Hatch->IsFullyOpen())
		{
			OpenWait = 0.f;
		}
		return;
	}
	Walked += ClimbSpeed * DeltaTime;
	if (Walked >= NextStep && !StepSounds.IsEmpty())
	{
		NextStep += RungStep;
		UGameplayStatics::PlaySoundAtLocation(this, StepSounds[FMath::RandRange(0, StepSounds.Num() - 1)], Player->GetActorLocation(), 0.6f, FMath::FRandRange(1.05f, 1.2f));
	}
	float Left = Walked;
	for (int32 Index = 1; Index < Path.Num(); ++Index)
	{
		const float Length = FVector::Dist(Path[Index - 1], Path[Index]);
		if (Left < Length)
		{
			Player->SetActorLocation(FMath::Lerp(Path[Index - 1], Path[Index], Left / Length), false, nullptr, ETeleportType::TeleportPhysics);
			return;
		}
		Left -= Length;
	}
	Player->SetActorLocation(Path.Last(), false, nullptr, ETeleportType::TeleportPhysics);
	Player->GetCharacterMovement()->SetMovementMode(MOVE_Falling);
	Climber.Reset();
}

#undef LOCTEXT_NAMESPACE
