#include "UI/DocumentWidget.h"

#include "Components/TextBlock.h"

void UDocumentWidget::Setup(const FText& Title, const FText& Body)
{
	TitleText->SetText(Title);
	BodyText->SetText(Body);
}

FText UDocumentWidget::GetBody() const { return BodyText->GetText(); }
