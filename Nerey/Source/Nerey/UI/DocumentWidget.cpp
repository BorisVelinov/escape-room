#include "UI/DocumentWidget.h"

#include "Components/Image.h"
#include "Components/TextBlock.h"
#include "Engine/Texture2D.h"

void UDocumentWidget::Setup(const FText& Title, const FText& Body, UTexture2D* Picture)
{
	TitleText->SetText(Title);
	BodyText->SetText(Body);
	PictureImage->SetVisibility(Picture ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	if (Picture)
	{
		// Да се побира на екрана заедно със заглавието и текста. Размерът е в самата четка: отделно зададеният се губи при показването.
		constexpr double PictureHeight = 690.0;
		PictureImage->SetBrushFromTexture(Picture);
		FSlateBrush Brush = PictureImage->GetBrush();
		Brush.SetImageSize(FVector2D(Picture->GetImportedSize()) * PictureHeight / FMath::Max(Picture->GetImportedSize().Y, 1));
		PictureImage->SetBrush(Brush);
	}
}

bool UDocumentWidget::HasPicture() const { return PictureImage->GetVisibility() != ESlateVisibility::Collapsed; }

FText UDocumentWidget::GetBody() const { return BodyText->GetText(); }
