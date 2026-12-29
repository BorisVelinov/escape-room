#pragma once

#include "Blueprint/UserWidget.h"
#include "EndingWidget.generated.h"

class UBorder;
class UTextBlock;
enum class EEnding : uint8;

/** Всичко за края, което се знае в мига, в който той идва. */
struct FEndingInfo
{
	EEnding Ending;
	bool bLaunchStopped = false;
	/** Дневникът и телеграмата са у играча. */
	bool bProof = false;
	double RemainingSeconds = 0.0;
	int32 HintsUsed = 0;
};

/**
 * Краят: думите върху последната картина (или белият проблясък и черният екран при загуба), после резултатът, авторите и лицензите.
 * Накрая се връща в главното меню. Всяка част се прескача с интервал, Enter или Esc. Подредбата е в WBP_Ending.
 */
UCLASS(Abstract)
class NEREY_API UEndingWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	enum class EPart : uint8 { Blast, Words, Result, Credits, Done };

	/** Колко секунди треперят стените, преди да побелее. */
	static constexpr float BlastDelay = 3.f;

	void Setup(const FEndingInfo& Info);
	/** Към следващата част. */
	void Advance();

	EPart GetPart() const { return Part; }
	/** Думите за този край, поред. */
	static TArray<FText> GetWords(const FEndingInfo& Info);
	static FText GetEndingName(EEnding Ending);
	FText GetLine() const;
	FText GetResult() const;

	/** Всичко е показано: към главното меню. */
	FSimpleDelegate OnFinished;

protected:
	virtual void NativeTick(const FGeometry& Geometry, float DeltaTime) override;

	/** Покрива целия екран: прозрачен върху живата картина, бял при взрива, после черен. */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UBorder> Shade;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> LineText;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UWidget> ResultBox;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> ResultTitle;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> ResultText;

	/** Авторите и лицензите: качват се бавно нагоре. */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UWidget> CreditsBox;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> SkipText;

private:
	void SetPart(EPart NewPart);

	TArray<FText> Words;
	EPart Part = EPart::Words;
	float Time = 0.f;
	int32 ShownLine = INDEX_NONE;
	bool bLost = false;
};
