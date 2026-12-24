#include "World/ReadableSign.h"

#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Player/NereyCharacter.h"
#include "Player/NereyPlayerController.h"
#include "UI/LabelComponent.h"
#include "UObject/ConstructorHelpers.h"

#define LOCTEXT_NAMESPACE "Nerey"

AReadableSign::AReadableSign()
{
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeFinder(TEXT("/Engine/BasicShapes/Cube.Cube"));
	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));

	Board = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Board"));
	Board->SetupAttachment(RootComponent);
	Board->SetStaticMesh(CubeFinder.Object);
	Board->SetRelativeLocation(FVector(0.5, 0.0, 0.0));

	Label = CreateDefaultSubobject<ULabelComponent>(TEXT("Label"));
	Label->SetupAttachment(RootComponent);
	Label->SetRelativeLocation(FVector(1.15, 0.0, 0.0));
}

void AReadableSign::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	Label->SetVisibility(Model == nullptr);
	if (Model)
	{
		Board->SetStaticMesh(Model);
		Board->SetRelativeTransform(FTransform::Identity);
		return;
	}
	Board->SetRelativeScale3D(FVector(1.0, Size.X + 2.0, Size.Y + 2.0) / 100.0);
	Label->Setup(Size, FontSize);
	Label->SetText(Text);
}

FText AReadableSign::GetInteractionPrompt(const ANereyCharacter& Player, const UPrimitiveComponent* Part) const
{
	return Document.IsEmpty() ? FText::GetEmpty() : FText::Format(LOCTEXT("ReadPrompt", "Прочети: {0}"), Title);
}

void AReadableSign::Interact(ANereyCharacter& Player, UPrimitiveComponent* Part)
{
	if (ANereyPlayerController* Controller = Player.GetController<ANereyPlayerController>(); Controller && !Document.IsEmpty())
	{
		Controller->ShowDocument(Title, Document);
	}
}

#undef LOCTEXT_NAMESPACE
