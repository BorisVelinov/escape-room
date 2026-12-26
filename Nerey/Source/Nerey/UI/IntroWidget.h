#pragma once

#include "Blueprint/UserWidget.h"
#include "IntroWidget.generated.h"

class UAudioComponent;
class USoundBase;
class UTextBlock;

/** Интрото: черен екран, звуци и кратки текстове. Прескача се с интервал, Enter или Esc. Подредбата е в WBP_Intro. */
UCLASS(Abstract)
class NEREY_API UIntroWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	/** Свършило е или е прескочено. */
	FSimpleDelegate OnFinished;

	void Skip();

	FText GetLine() const;
	float GetTime() const { return Time; }

	/** Цялата дължина в секунди. */
	static float GetDuration();

protected:
	virtual void NativeOnInitialized() override;
	virtual void NativeConstruct() override;
	virtual void NativeTick(const FGeometry& Geometry, float DeltaTime) override;
	virtual FReply NativeOnKeyDown(const FGeometry& Geometry, const FKeyEvent& KeyEvent) override;

	/** Готов запис, направен по времената на текстовете (intro() в Tools/make_sounds.py). */
	UPROPERTY(EditDefaultsOnly, Category = "Sound")
	TObjectPtr<USoundBase> Sound;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> LineText;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> SkipText;

private:
	UPROPERTY(Transient)
	TObjectPtr<UAudioComponent> Audio;

	float Time = 0.f;
	int32 Shown = INDEX_NONE;
	bool bDone = false;
};
