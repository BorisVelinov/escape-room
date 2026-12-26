#include "World/RadioStation.h"

#include "Components/StaticMeshComponent.h"
#include "Core/NereyUserSettings.h"
#include "Kismet/GameplayStatics.h"
#include "Puzzles/ShapeParts.h"
#include "UI/LabelComponent.h"

#define LOCTEXT_NAMESPACE "Nerey"

ARadioStation::ARadioStation()
{
	PrimaryActorTick.bCanEverTick = true;

	// Стои на бюрото и гледа по +X. Нулата е средата на гърба ѝ долу.
	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));
	Body = ShapeParts::Make(*this, TEXT("Body"), RootComponent, FVector(12.0, 0.0, 19.0), FVector(24.0, 56.0, 38.0));
	Display = CreateDefaultSubobject<ULabelComponent>(TEXT("Display"));
	Display->SetupAttachment(RootComponent);
	Display->SetRelativeLocation(FVector(24.2, 0.0, 27.0));
	Display->Setup(FVector2D(40.0, 9.0), 56.f);
	Display->Text = LOCTEXT("RadioNoLink", "НЯМА ВРЪЗКА");
	Display->TextColor = FLinearColor(1.f, 0.12f, 0.05f);
	Display->BackColor = FLinearColor(0.01f, 0.01f, 0.01f);
}

FText ARadioStation::GetShownText() const { return Display->Text; }

FText ARadioStation::GetInteractionPrompt(const ANereyCharacter& Player, const UPrimitiveComponent* Part) const
{
	return IsCalling() ? FText::GetEmpty() : LOCTEXT("RadioCall", "Повикай помощ");
}

void ARadioStation::Interact(ANereyCharacter& Player, UPrimitiveComponent* Part)
{
	if (!IsCalling())
	{
		CallTime = CallDuration;
		UGameplayStatics::PlaySoundAtLocation(this, StaticSound, Display->GetComponentLocation());
	}
}

void ARadioStation::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	if (IsCalling())
	{
		// Докато вика, надписът мига. После пак е същият: никой не отговаря.
		CallTime = FMath::Max(0.f, CallTime - DeltaTime);
		Display->SetVisibility(UNereyUserSettings::IsCalm() || FMath::Fmod(CallTime, 0.5f) < 0.3f);
	}
}

#undef LOCTEXT_NAMESPACE
