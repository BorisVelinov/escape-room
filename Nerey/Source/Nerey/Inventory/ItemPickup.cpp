#include "Inventory/ItemPickup.h"

#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Inventory/ItemDefinition.h"
#include "Kismet/GameplayStatics.h"
#include "Player/NereyCharacter.h"
#include "UI/LabelComponent.h"

#define LOCTEXT_NAMESPACE "Nerey"

namespace
{
	/** Най-малкото разстояние от средата на предмета, на което той още се хваща. */
	constexpr double GripRadius = 2.5;
}

AItemPickup::AItemPickup()
{
	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	Mesh->SetMobility(EComponentMobility::Movable);
	Mesh->SetCollisionProfileName(TEXT("OverlapAllDynamic"));
	Mesh->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
	SetRootComponent(Mesh);

	Grip = CreateDefaultSubobject<UBoxComponent>(TEXT("Grip"));
	Grip->SetupAttachment(Mesh);
	Grip->SetUsingAbsoluteScale(true);
	Grip->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	Grip->SetCollisionResponseToAllChannels(ECR_Ignore);
	Grip->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);

	Label = CreateDefaultSubobject<ULabelComponent>(TEXT("Label"));
	Label->SetupAttachment(Mesh);
	Label->SetUsingAbsoluteScale(true);
	Label->Setup(FVector2D(5.0, 4.0), 30.f);
}

void AItemPickup::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	ApplyItem();
}

void AItemPickup::BeginPlay()
{
	Super::BeginPlay();
	ApplyItem();
}

void AItemPickup::ApplyItem()
{
	if (!Item)
	{
		return;
	}
	Mesh->SetStaticMesh(Item->Mesh);
	Mesh->EmptyOverrideMaterials();
	if (Item->Material)
	{
		Mesh->SetMaterial(0, Item->Material);
	}
	Mesh->SetWorldScale3D(Item->MeshScale);
	if (Item->Mesh)
	{
		const FBox Bounds = Item->Mesh->GetBoundingBox();
		Grip->SetRelativeLocation(Bounds.GetCenter());
		Grip->SetBoxExtent((Bounds.GetExtent() * Item->MeshScale).ComponentMax(FVector(GripRadius)));
	}
	// Надписът стои точно пред предната страна (+X).
	Label->SetRelativeLocation(FVector(Item->GetFrontOffset() / FMath::Max(Item->MeshScale.X, 0.01), 0.0, 0.0));
	Label->SetVisibility(!Item->Label.IsEmpty());
	Label->SetText(Item->Label);
}

FText AItemPickup::GetInteractionPrompt(const ANereyCharacter& Player, const UPrimitiveComponent* Part) const
{
	return Item ? FText::Format(LOCTEXT("PickupPrompt", "Вземи: {0}"), Item->DisplayName) : FText::GetEmpty();
}

void AItemPickup::Interact(ANereyCharacter& Player, UPrimitiveComponent* Part)
{
	Player.ReceiveItem(Item);
	UGameplayStatics::PlaySoundAtLocation(this, PickupSound, GetActorLocation());
	Destroy();
}

#undef LOCTEXT_NAMESPACE
