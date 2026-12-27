#pragma once

#include "Blueprint/UserWidget.h"
#include "DocumentWidget.generated.h"

class UImage;
class UTextBlock;
class UTexture2D;

/** Лист с текст на целия екран: дневник или бележка. Подредбата е в WBP_Document. */
UCLASS(Abstract)
class NEREY_API UDocumentWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	/** Picture може да липсва: тогава е само текст. */
	void Setup(const FText& Title, const FText& Body, UTexture2D* Picture = nullptr);
	bool HasPicture() const;
	FText GetBody() const;

protected:
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> TitleText;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> BodyText;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UImage> PictureImage;
};
