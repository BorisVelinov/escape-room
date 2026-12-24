#include "UI/LabelComponent.h"

#include "Components/Border.h"
#include "Components/TextBlock.h"
#include "Core/NereySettings.h"
#include "Materials/MaterialInterface.h"

namespace
{
	constexpr float PixelsPerCm = 32.f;
	/** Размерите на шрифта са избрани при 16 точки на сантиметър. */
	constexpr float FontScale = PixelsPerCm / 16.f;
}

void ULabelWidget::SetLabel(const FText& Text, const FLinearColor& TextColor, const FLinearColor& BackColor, float FontSize)
{
	LabelText->SetText(Text);
	LabelText->SetColorAndOpacity(TextColor);
	FSlateFontInfo Font = LabelText->GetFont();
	Font.Size = FontSize;
	LabelText->SetFont(Font);
	Background->SetBrushColor(BackColor);
}

ULabelComponent::ULabelComponent()
{
	SetWidgetSpace(EWidgetSpace::World);
	SetBlendMode(EWidgetBlendMode::Opaque);
	SetCollisionEnabled(ECollisionEnabled::NoCollision);
	SetCastShadow(false);
	SetRelativeScale3D(FVector(1.f / PixelsPerCm));
}

void ULabelComponent::Setup(const FVector2D& SizeCm, float InFontSize)
{
	SetDrawSize(SizeCm * PixelsPerCm);
	FontSize = InFontSize;
}

void ULabelComponent::InitWidget()
{
	const UNereySettings* Settings = GetDefault<UNereySettings>();
	if (!GetWidgetClass())
	{
		SetWidgetClass(Settings->LabelWidgetClass.LoadSynchronous());
	}
	if (UMaterialInterface* Material = Settings->LabelMaterial.LoadSynchronous(); Material && OverrideMaterials.IsEmpty())
	{
		SetMaterial(0, Material);
	}
	Super::InitWidget();
	Refresh();
}

void ULabelComponent::SetText(const FText& InText)
{
	Text = InText;
	Refresh();
}

void ULabelComponent::Refresh()
{
	if (ULabelWidget* Label = Cast<ULabelWidget>(GetUserWidgetObject()))
	{
		Label->SetLabel(Text, TextColor, BackColor, FontSize * FontScale);
		RequestRenderUpdate();
	}
}
