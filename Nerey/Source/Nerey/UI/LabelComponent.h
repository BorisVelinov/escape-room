#pragma once

#include "Blueprint/UserWidget.h"
#include "Components/WidgetComponent.h"
#include "LabelComponent.generated.h"

class UBorder;
class UTextBlock;

/** Външният вид на надпис. Самият Widget Blueprint е WBP_Label. */
UCLASS(Abstract)
class NEREY_API ULabelWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	void SetLabel(const FText& Text, const FLinearColor& TextColor, const FLinearColor& BackColor, float FontSize);

protected:
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> LabelText;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UBorder> Background;
};

/**
 * Надпис върху предмет в света. Осветява се от лампите като истинска табела.
 * Ползва Widget, защото Text Render няма кирилица.
 */
UCLASS(ClassGroup = (Nerey), meta = (BlueprintSpawnableComponent))
class NEREY_API ULabelComponent : public UWidgetComponent
{
	GENERATED_BODY()

public:
	ULabelComponent();

	/** Размерът е в сантиметри. */
	void Setup(const FVector2D& SizeCm, float InFontSize);
	void SetText(const FText& InText);

	UPROPERTY(EditAnywhere, Category = "Label", meta = (MultiLine = true))
	FText Text;

	UPROPERTY(EditAnywhere, Category = "Label")
	FLinearColor TextColor = FLinearColor(0.02f, 0.02f, 0.02f);

	UPROPERTY(EditAnywhere, Category = "Label")
	FLinearColor BackColor = FLinearColor(0.8f, 0.72f, 0.45f);

	UPROPERTY(EditAnywhere, Category = "Label")
	float FontSize = 40.f;

	virtual void InitWidget() override;

private:
	void Refresh();
};
