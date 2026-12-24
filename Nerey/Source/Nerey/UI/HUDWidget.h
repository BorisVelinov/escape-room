#pragma once

#include "Blueprint/UserWidget.h"
#include "HUDWidget.generated.h"

class ANereyCharacter;
class UBorder;
class UHorizontalBox;
class UImage;
class UTextBlock;

/** Един предмет в лентата долу. Подредбата е в WBP_ItemSlot. */
UCLASS(Abstract)
class NEREY_API UItemSlotWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	void Setup(const FText& Name, bool bSelected);

protected:
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> NameText;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UBorder> Frame;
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

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UHorizontalBox> ItemsBox;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UImage> UpperEyelid;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UImage> LowerEyelid;

private:
	void BindPlayer(ANereyCharacter* NewPlayer);
	void RefreshItems();

	TWeakObjectPtr<ANereyCharacter> Player;
};
