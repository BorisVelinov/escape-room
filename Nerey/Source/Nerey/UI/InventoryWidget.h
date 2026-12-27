#pragma once

#include "Blueprint/UserWidget.h"
#include "InventoryWidget.generated.h"

class UButton;
class UImage;
class UItemDefinition;
class UItemSlotWidget;
class UTextBlock;
class UWrapBox;

/** Инвентарът на цял екран: предмети и бележки като картинки, а вдясно избраният отблизо. Подредбата е в WBP_Inventory. */
UCLASS(Abstract)
class NEREY_API UInventoryWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	/** Картинката на предмет, за да се натисне от тест. */
	UItemSlotWidget* FindSlot(const UItemDefinition* Item) const;
	FText GetSelectedName() const;

protected:
	virtual void NativeOnInitialized() override;
	virtual void NativeDestruct() override;

	UPROPERTY(EditDefaultsOnly, Category = "Inventory")
	TSubclassOf<UItemSlotWidget> ItemSlotClass;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UWrapBox> ItemsGrid;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UWrapBox> NotesGrid;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> NotesTitle;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UImage> BigIcon;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> NameText;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> DescriptionText;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UButton> ReadButton;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> ReadText;

private:
	void Refresh();
	void HandleSlotClicked(int32 Index);

	UFUNCTION()
	void HandleRead();

	UPROPERTY(Transient)
	TArray<TObjectPtr<UItemSlotWidget>> Slots;
};
