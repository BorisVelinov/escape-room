#include "Inventory/InventoryComponent.h"

#include "Inventory/ItemDefinition.h"

void UInventoryComponent::Add(UItemDefinition* Item)
{
	if (!Item)
	{
		return;
	}
	Items.Add(Item);
	if (SelectedIndex == INDEX_NONE)
	{
		SelectedIndex = 0;
	}
	OnChanged.Broadcast();
}

bool UInventoryComponent::Remove(UItemDefinition* Item)
{
	const int32 Index = Items.IndexOfByKey(Item);
	if (Index == INDEX_NONE)
	{
		return false;
	}
	Items.RemoveAt(Index);
	if (Index < SelectedIndex)
	{
		--SelectedIndex;
	}
	SelectedIndex = Items.IsEmpty() ? INDEX_NONE : FMath::Min(SelectedIndex, Items.Num() - 1);
	OnChanged.Broadcast();
	return true;
}

void UInventoryComponent::CycleSelection(int32 Direction)
{
	if (Items.Num() > 1)
	{
		Select((SelectedIndex + Direction % Items.Num() + Items.Num()) % Items.Num());
	}
}

void UInventoryComponent::Select(int32 Index)
{
	if (Items.IsValidIndex(Index) && Index != SelectedIndex)
	{
		SelectedIndex = Index;
		OnChanged.Broadcast();
	}
}

UItemDefinition* UInventoryComponent::GetSelectedOfKind(FName Kind) const
{
	UItemDefinition* Item = Items.IsValidIndex(SelectedIndex) ? Items[SelectedIndex].Get() : nullptr;
	return Item && Item->Kind == Kind ? Item : nullptr;
}
