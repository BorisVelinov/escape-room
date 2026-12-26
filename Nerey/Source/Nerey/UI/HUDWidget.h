#pragma once

#include "Blueprint/UserWidget.h"
#include "HUDWidget.generated.h"

class ANereyCharacter;
class UBorder;
class UHorizontalBox;
class UImage;
class UItemDefinition;
class UTextBlock;

DECLARE_DELEGATE(FItemSlotClicked);

/** Квадратче с картинка на предмет: в лентата долу и в инвентара. Подредбата е в WBP_ItemSlot. */
UCLASS(Abstract)
class NEREY_API UItemSlotWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	void Setup(const UItemDefinition* InItem, bool bInSelected);
	const UItemDefinition* GetItem() const { return Item.Get(); }

	/** Само в инвентара. В лентата мишката я няма. */
	FItemSlotClicked OnClicked;

protected:
	virtual FReply NativeOnMouseButtonDown(const FGeometry& Geometry, const FPointerEvent& MouseEvent) override;
	virtual void NativeOnMouseEnter(const FGeometry& Geometry, const FPointerEvent& MouseEvent) override;
	virtual void NativeOnMouseLeave(const FPointerEvent& MouseEvent) override;

	/** Число върху картинката, например амперите. */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> LabelText;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UImage> Icon;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UBorder> Frame;

private:
	void UpdateFrame(bool bHovered);

	TWeakObjectPtr<const UItemDefinition> Item;
	bool bSelected = false;
};

/** Мерник, подсказки, инвентар и клепачи. Подредбата е в WBP_HUD. */
UCLASS(Abstract)
class NEREY_API UHUDWidget : public UUserWidget
{
	GENERATED_BODY()

protected:
	virtual void NativeTick(const FGeometry& Geometry, float DeltaTime) override;

	UPROPERTY(EditDefaultsOnly, Category = "HUD")
	TSubclassOf<UItemSlotWidget> ItemSlotClass;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UImage> Crosshair;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> PromptText;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> HintText;

	/** Субтитри. */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> SubtitleText;

	/** „Играта е записана“, долу вдясно. */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> SaveText;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UHorizontalBox> ItemsBox;

	/** Името на избрания предмет, над лентата. */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> SelectedText;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UImage> UpperEyelid;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UImage> LowerEyelid;

private:
	void BindPlayer(ANereyCharacter* NewPlayer);
	void RefreshItems();

	TWeakObjectPtr<ANereyCharacter> Player;
};
