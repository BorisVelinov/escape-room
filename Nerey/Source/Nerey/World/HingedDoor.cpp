#include "World/HingedDoor.h"

#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Core/NereySave.h"
#include "Core/StorySubsystem.h"
#include "Engine/World.h"
#include "Inventory/InventoryComponent.h"
#include "Inventory/ItemDefinition.h"
#include "Kismet/GameplayStatics.h"
#include "Player/NereyCharacter.h"
#include "TimerManager.h"

#define LOCTEXT_NAMESPACE "Nerey"

AHingedDoor::AHingedDoor()
{
	PrimaryActorTick.bCanEverTick = true;
	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));

	Hinge = CreateDefaultSubobject<USceneComponent>(TEXT("Hinge"));
	Hinge->SetupAttachment(RootComponent);

	Leaf = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Leaf"));
	Leaf->SetupAttachment(Hinge);
	Leaf->SetMobility(EComponentMobility::Movable);

	LockedText = LOCTEXT("DoorLocked", "Заключена. Няма ток.");
}

void AHingedDoor::BeginPlay()
{
	Super::BeginPlay();
	if (UStorySubsystem* Story = OpensAfterPuzzle > 0 ? GetWorld()->GetSubsystem<UStorySubsystem>() : nullptr)
	{
		Story->OnProgress.AddUObject(this, &AHingedDoor::HandleProgress);
		HandleProgress(Story->GetProgress());
	}
}

void AHingedDoor::HandleProgress(int32 Progress)
{
	// Само отключва: играчът я отваря сам.
	if (Progress >= OpensAfterPuzzle)
	{
		bLocked = false;
	}
}

bool AHingedDoor::TouchesPlayer() const
{
	const ACharacter* Player = UGameplayStatics::GetPlayerCharacter(this, 0);
	if (!bBlocksPlayer || !Player || !Leaf->GetStaticMesh())
	{
		return false;
	}
	const UCapsuleComponent* Body = Player->GetCapsuleComponent();
	// Малко по-тясно от играча: допир без натиск не спира вратата.
	const FCollisionShape Shape = FCollisionShape::MakeCapsule(Body->GetScaledCapsuleRadius() - 1.5f, Body->GetScaledCapsuleHalfHeight() - 1.5f);
	return Leaf->OverlapComponent(Body->GetComponentLocation(), Body->GetComponentQuat(), Shape);
}

bool AHingedDoor::CanUnlock(const ANereyCharacter& Player) const
{
	return RequiredItem && Player.GetInventory()->Contains(RequiredItem);
}

FText AHingedDoor::GetInteractionPrompt(const ANereyCharacter& Player, const UPrimitiveComponent* Part) const
{
	if (bLocked)
	{
		return CanUnlock(Player) ? FText::Format(LOCTEXT("UnlockDoor", "Отключи: {0}"), RequiredItem->DisplayName) : LockedText;
	}
	return bOpen ? LOCTEXT("CloseDoor", "Затвори") : LOCTEXT("OpenDoor", "Отвори");
}

void AHingedDoor::Interact(ANereyCharacter& Player, UPrimitiveComponent* Part)
{
	if (bLocked && CanUnlock(Player))
	{
		bLocked = false;
	}
	if (!bLocked)
	{
		SetOpen(!bOpen);
	}
}

void AHingedDoor::OnPuzzleResult(EPuzzleResult Result)
{
	if (Result == EPuzzleResult::Solved && bLocked)
	{
		GetWorldTimerManager().SetTimer(UnlockTimer, FTimerDelegate::CreateWeakLambda(this, [this]
		{
			bLocked = false;
			SetOpen(true);
		}), FMath::Max(UnlockDelay, 0.01f), false);
	}
}

void AHingedDoor::PlaceOpen(bool bNewOpen)
{
	bOpen = bNewOpen;
	OpenAlpha = bOpen ? 1.f : 0.f;
	ApplyOpen();
	if (bOpen && TouchesPlayer())
	{
		// Ако играчът е на пътя ѝ, отваря се като всяка друга и го чака.
		OpenAlpha = 0.f;
		ApplyOpen();
	}
}

void AHingedDoor::OnPuzzleRestored()
{
	// Записът е от мига на решението, а вратата се отваря малко след него.
	if (bLocked)
	{
		bLocked = false;
		PlaceOpen(true);
	}
}

void AHingedDoor::SaveState(FActorRecord& Record) const
{
	// Ако тъкмо чака да се отвори сама, в записа остава заключена: решената загадка я отваря при връщането.
	const bool bOpening = GetWorldTimerManager().IsTimerActive(UnlockTimer);
	Record.Numbers = { bLocked || bOpening ? 1 : 0, bOpen ? 1 : 0 };
}

void AHingedDoor::LoadState(const FActorRecord& Record)
{
	if (Record.Numbers.Num() == 2)
	{
		bLocked = Record.Numbers[0] != 0;
		PlaceOpen(Record.Numbers[1] != 0);
	}
}

void AHingedDoor::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	bOpen = bStartOpen;
	OpenAlpha = bStartOpen ? 1.f : 0.f;
	Leaf->SetCollisionResponseToChannel(ECC_Pawn, bBlocksPlayer ? ECR_Block : ECR_Ignore);
	ApplyOpen();
}

void AHingedDoor::ApplyOpen()
{
	const float Eased = FMath::InterpEaseInOut(0.f, 1.f, OpenAlpha, 2.f);
	Hinge->SetRelativeLocation(SlideOffset * Eased);
	const float Angle = SlideOffset.IsZero() ? OpenAngle * Eased : 0.f;
	Hinge->SetRelativeRotation(bLid ? FRotator(Angle, 0.0, 0.0) : FRotator(0.0, Angle, 0.0));
}

void AHingedDoor::SetOpen(bool bNewOpen)
{
	bOpen = bNewOpen;
	for (AHingedDoor* Other : CloseFirst)
	{
		if (Other && Other->OpenAlpha > 0.f)
		{
			if (Other->bOpen)
			{
				Other->SetOpen(false);
			}
			Wait = Other->OpenDuration * Other->OpenAlpha;
		}
	}
	UGameplayStatics::PlaySoundAtLocation(this, bOpen || !CloseSound ? OpenSound : CloseSound, Leaf->GetComponentLocation());
}

void AHingedDoor::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	if (Wait > 0.f)
	{
		Wait -= DeltaTime;
		return;
	}
	const float Target = bOpen ? 1.f : 0.f;
	if (OpenAlpha != Target)
	{
		const float Before = OpenAlpha;
		OpenAlpha = FMath::FInterpConstantTo(OpenAlpha, Target, DeltaTime, 1.f / FMath::Max(OpenDuration, 0.01f));
		ApplyOpen();
		if (TouchesPlayer())
		{
			OpenAlpha = Before;
			ApplyOpen();
		}
	}
}

#undef LOCTEXT_NAMESPACE
