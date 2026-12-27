#include "Interaction/InteractionComponent.h"

#include "Camera/CameraComponent.h"
#include "Components/PrimitiveComponent.h"
#include "Engine/World.h"
#include "Interaction/Interactable.h"
#include "Player/HeldItemComponent.h"
#include "Player/NereyCharacter.h"

UInteractionComponent::UInteractionComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
}

void UInteractionComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	UpdateFocus();
}

void UInteractionComponent::SetInteractionEnabled(bool bEnabled)
{
	bInteractionEnabled = bEnabled;
	UpdateFocus();
}

void UInteractionComponent::UpdateFocus()
{
	FocusedPart.Reset();
	Prompt = FText::GetEmpty();

	const ANereyCharacter* Player = Cast<ANereyCharacter>(GetOwner());
	// Докато предмет е пред очите, зад него нищо не се ползва.
	if (!bInteractionEnabled || !Player || Player->GetHeldItem()->IsInspecting())
	{
		return;
	}

	const FVector Start = Player->GetCamera()->GetComponentLocation();
	const FVector End = Start + Player->GetCamera()->GetForwardVector() * Reach;
	const FCollisionQueryParams Params(SCENE_QUERY_STAT(NereyInteract), false, Player);

	// Първо точен лъч, после по-дебел: така съседните гнезда не се бъркат.
	FHitResult Hit;
	bool bHit = GetWorld()->LineTraceSingleByChannel(Hit, Start, End, ECC_Visibility, Params);
	if (!bHit || !Cast<IInteractable>(Hit.GetActor()))
	{
		bHit = GetWorld()->SweepSingleByChannel(Hit, Start, End, FQuat::Identity, ECC_Visibility,
			FCollisionShape::MakeSphere(AssistRadius), Params);
	}

	const IInteractable* Target = bHit ? Cast<IInteractable>(Hit.GetActor()) : nullptr;
	if (!Target)
	{
		return;
	}

	const FText NewPrompt = Target->GetInteractionPrompt(*Player, Hit.GetComponent());
	if (!NewPrompt.IsEmpty())
	{
		FocusedPart = Hit.GetComponent();
		Prompt = NewPrompt;
	}
}

void UInteractionComponent::TryInteract()
{
	UpdateFocus();
	UPrimitiveComponent* Part = FocusedPart.Get();
	ANereyCharacter* Player = Cast<ANereyCharacter>(GetOwner());
	if (!Part || !Player)
	{
		return;
	}
	if (IInteractable* Target = Cast<IInteractable>(Part->GetOwner()))
	{
		Target->Interact(*Player, Part);
		UpdateFocus();
	}
}
