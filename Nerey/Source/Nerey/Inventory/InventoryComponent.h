#pragma once

#include "Components/ActorComponent.h"
#include "InventoryComponent.generated.h"

class UItemDefinition;

DECLARE_MULTICAST_DELEGATE(FInventoryChangedSignature);

/** Предметите на играча. Един от тях е избран и се ползва при E. */
UCLASS(ClassGroup = (Nerey), meta = (BlueprintSpawnableComponent))
class NEREY_API UInventoryComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	FInventoryChangedSignature OnChanged;
	/** Само когато играчът сам избере друг предмет, не и когато изборът се премести след махане. */
	FInventoryChangedSignature OnSelected;

	void Add(UItemDefinition* Item);
	bool Remove(UItemDefinition* Item);
	bool Contains(const UItemDefinition* Item) const { return Items.Contains(Item); }

	/** Мести избора с колелцето. Превърта се в края. */
	void CycleSelection(int32 Direction);
	void Select(int32 Index);

	/** Избраният предмет, ако е от този вид. Иначе nullptr. */
	UItemDefinition* GetSelectedOfKind(FName Kind) const;

	UItemDefinition* GetSelected() const { return Items.IsValidIndex(SelectedIndex) ? Items[SelectedIndex].Get() : nullptr; }

	const TArray<TObjectPtr<UItemDefinition>>& GetItems() const { return Items; }
	int32 GetSelectedIndex() const { return SelectedIndex; }

private:
	UPROPERTY()
	TArray<TObjectPtr<UItemDefinition>> Items;

	int32 SelectedIndex = INDEX_NONE;
};
