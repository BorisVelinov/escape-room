#pragma once

#include "Blueprint/UserWidget.h"
#include "DocumentWidget.generated.h"

class UTextBlock;

/** Лист с текст на целия екран: дневник или бележка. Подредбата е в WBP_Document. */
UCLASS(Abstract)
class NEREY_API UDocumentWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	void Setup(const FText& Title, const FText& Body);
	FText GetBody() const;

protected:
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> TitleText;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> BodyText;
};
