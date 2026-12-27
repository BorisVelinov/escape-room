#include "UI/InventoryWidget.h"

#include "Components/Button.h"
#include "Components/Image.h"
#include "Components/TextBlock.h"
#include "Components/WrapBox.h"
#include "Engine/Texture2D.h"
#include "Inventory/InventoryComponent.h"
#include "Inventory/ItemDefinition.h"
#include "Player/HeldItemComponent.h"
#include "Player/NereyCharacter.h"
#include "Player/NereyPlayerController.h"
#include "UI/HUDWidget.h"

#define LOCTEXT_NAMESPACE "Nerey"

void UInventoryWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	ReadButton->OnClicked.AddDynamic(this, &UInventoryWidget::HandleRead);
	if (const ANereyCharacter* Player = GetOwningPlayerPawn<ANereyCharacter>())
	{
		Player->GetInventory()->OnChanged.AddUObject(this, &UInventoryWidget::Refresh);
	}
	Refresh();
}

void UInventoryWidget::NativeDestruct()
{
	if (const ANereyCharacter* Player = GetOwningPlayerPawn<ANereyCharacter>())
	{
		Player->GetInventory()->OnChanged.RemoveAll(this);
	}
	Super::NativeDestruct();
}

void UInventoryWidget::Refresh()
{
	ItemsGrid->ClearChildren();
	NotesGrid->ClearChildren();
	Slots.Reset();
	const ANereyCharacter* Player = GetOwningPlayerPawn<ANereyCharacter>();
	if (!Player || !ItemSlotClass)
	{
		return;
	}
	const UInventoryComponent* Inventory = Player->GetInventory();
	for (int32 Index = 0; Index < Inventory->GetItems().Num(); ++Index)
	{
		const UItemDefinition* Item = Inventory->GetItems()[Index];
		UItemSlotWidget* Entry = CreateWidget<UItemSlotWidget>(this, ItemSlotClass);
		Entry->Setup(Item, Index == Inventory->GetSelectedIndex());
		Entry->OnClicked.BindUObject(this, &UInventoryWidget::HandleSlotClicked, Index);
		(Item->Document.IsEmpty() ? ItemsGrid : NotesGrid)->AddChildToWrapBox(Entry);
		Slots.Add(Entry);
	}
	NotesTitle->SetVisibility(NotesGrid->HasAnyChildren() ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Hidden);

	const UItemDefinition* Selected = Inventory->GetSelected();
	NameText->SetText(Selected ? Selected->DisplayName : LOCTEXT("InventoryEmpty", "Празно"));
	DescriptionText->SetText(Selected ? Selected->Description : LOCTEXT("InventoryEmptyBody", "Още нищо не си взел."));
	UTexture2D* Picture = Selected ? Selected->Icon.Get() : nullptr;
	BigIcon->SetVisibility(Picture ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Hidden);
	BigIcon->SetBrushFromTexture(Picture);
	const bool bHold = UHeldItemComponent::CanHold(Selected);
	ReadText->SetText(bHold ? LOCTEXT("TakeInHand", "Вземи в ръка") : LOCTEXT("ReadItem", "Прочети"));
	ReadButton->SetVisibility(bHold || (Selected && !Selected->Document.IsEmpty()) ? ESlateVisibility::Visible : ESlateVisibility::Hidden);
}

void UInventoryWidget::HandleSlotClicked(int32 Index)
{
	const ANereyCharacter* Player = GetOwningPlayerPawn<ANereyCharacter>();
	if (!Player)
	{
		return;
	}
	// Второ натискане върху избраната бележка я отваря.
	UInventoryComponent* Inventory = Player->GetInventory();
	if (Inventory->GetSelectedIndex() == Index)
	{
		HandleRead();
	}
	else
	{
		Inventory->Select(Index);
	}
}

void UInventoryWidget::HandleRead()
{
	if (ANereyPlayerController* Controller = GetOwningPlayer<ANereyPlayerController>())
	{
		Controller->ReadSelected();
	}
}

UItemSlotWidget* UInventoryWidget::FindSlot(const UItemDefinition* Item) const
{
	const TObjectPtr<UItemSlotWidget>* Found = Slots.FindByPredicate([Item](const UItemSlotWidget* Entry) { return Entry->GetItem() == Item; });
	return Found ? Found->Get() : nullptr;
}

FText UInventoryWidget::GetSelectedName() const { return NameText->GetText(); }

#undef LOCTEXT_NAMESPACE
