#include "UI/HUDWidget.h"

#include "Components/Border.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/Image.h"
#include "Components/TextBlock.h"
#include "Interaction/InteractionComponent.h"
#include "Inventory/InventoryComponent.h"
#include "Inventory/ItemDefinition.h"
#include "Player/NereyCharacter.h"

#define LOCTEXT_NAMESPACE "Nerey"

void UItemSlotWidget::Setup(const FText& Name, bool bSelected)
{
	NameText->SetText(Name);
	NameText->SetColorAndOpacity(bSelected ? FLinearColor(0.02f, 0.02f, 0.02f) : FLinearColor(0.75f, 0.75f, 0.72f));
	Frame->SetBrushColor(bSelected ? FLinearColor(0.85f, 0.65f, 0.2f, 0.95f) : FLinearColor(0.02f, 0.02f, 0.02f, 0.6f));
}

void UHUDWidget::NativeTick(const FGeometry& Geometry, float DeltaTime)
{
	Super::NativeTick(Geometry, DeltaTime);

	ANereyCharacter* Current = GetOwningPlayerPawn<ANereyCharacter>();
	if (!Current)
	{
		return;
	}
	if (Player != Current)
	{
		BindPlayer(Current);
	}

	const FText& Prompt = Current->GetInteraction()->GetPrompt();
	PromptText->SetText(Prompt.IsEmpty() ? Prompt : FText::Format(LOCTEXT("Prompt", "[E]  {0}"), Prompt));
	HintText->SetText(Current->GetHint());
	Crosshair->SetVisibility(Current->IsAwake() ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Hidden);
	Crosshair->SetRenderScale(FVector2D(Prompt.IsEmpty() ? 1.0 : 2.0));

	const FVector2D Eyelid(1.0, 1.0 - Current->GetEyeOpenness());
	UpperEyelid->SetRenderScale(Eyelid);
	LowerEyelid->SetRenderScale(Eyelid);
}

void UHUDWidget::BindPlayer(ANereyCharacter* NewPlayer)
{
	Player = NewPlayer;
	NewPlayer->GetInventory()->OnChanged.AddUObject(this, &UHUDWidget::RefreshItems);
	RefreshItems();
}

void UHUDWidget::RefreshItems()
{
	ItemsBox->ClearChildren();
	if (!Player.IsValid() || !ItemSlotClass)
	{
		return;
	}
	const UInventoryComponent* Inventory = Player->GetInventory();
	for (int32 Index = 0; Index < Inventory->GetItems().Num(); ++Index)
	{
		UItemSlotWidget* Entry = CreateWidget<UItemSlotWidget>(this, ItemSlotClass);
		Entry->Setup(Inventory->GetItems()[Index]->DisplayName, Index == Inventory->GetSelectedIndex());
		ItemsBox->AddChildToHorizontalBox(Entry)->SetPadding(FMargin(6.f, 0.f));
	}
}

#undef LOCTEXT_NAMESPACE
