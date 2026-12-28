#include "World/ShaftGauge.h"

#include "Components/StaticMeshComponent.h"
#include "Core/StorySubsystem.h"
#include "Engine/World.h"
#include "Puzzles/BallastConsole.h"
#include "UI/LabelComponent.h"

#define LOCTEXT_NAMESPACE "Nerey"

AShaftGauge::AShaftGauge()
{
	PrimaryActorTick.bCanEverTick = true;
	// Промяната е рядка: стига две проверки в секунда.
	PrimaryActorTick.TickInterval = 0.5f;
	Fill = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Fill"));
	SetRootComponent(Fill);
	Fill->SetMobility(EComponentMobility::Movable);
	Fill->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Fill->SetCastShadow(false);
	Label = CreateDefaultSubobject<ULabelComponent>(TEXT("Label"));
	Label->SetupAttachment(Fill);
	Label->SetRelativeLocation(FVector(0.6, 0.0, 22.0));
	Label->Setup(FVector2D(26.0, 4.6), 32.f);
	Label->TextColor = FLinearColor(1.f, 0.55f, 0.12f);
	Label->BackColor = FLinearColor(0.01f, 0.01f, 0.01f);
}

void AShaftGauge::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	const UStorySubsystem* Story = GetWorld()->GetSubsystem<UStorySubsystem>();
	bPower = Story && Story->GetProgress() >= PoweredAfterPuzzle;
	bEmpty = Console && Console->IsShaftEmpty(Missile);
	Fill->SetVisibility(!bEmpty);
	const FText Text = !bPower ? FText::GetEmpty() : bEmpty ? LOCTEXT("ShaftEmpty", "ШАХТАТА Е ПРАЗНА") : LOCTEXT("ShaftFull", "РАКЕТА НА БОРДА");
	if (!Text.EqualTo(Label->Text))
	{
		Label->SetText(Text);
	}
}

#undef LOCTEXT_NAMESPACE
