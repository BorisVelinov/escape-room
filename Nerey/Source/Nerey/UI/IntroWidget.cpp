#include "UI/IntroWidget.h"

#include "Components/AudioComponent.h"
#include "Components/TextBlock.h"
#include "Kismet/GameplayStatics.h"

#define LOCTEXT_NAMESPACE "Nerey"

namespace
{
	struct FIntroLine
	{
		float Start;
		float End;
		FText Text;
	};

	/** Текстовете в секунди. Звуците в make_sounds.py са по същите времена. */
	const TArray<FIntroLine>& GetIntroLines()
	{
		static const TArray<FIntroLine> Lines =
		{
			{ 1.5f, 6.0f, LOCTEXT("Intro1", "Подводница „Нерей“. Екипаж: 84 души.") },
			{ 7.0f, 11.5f, LOCTEXT("Intro2", "Таен патрул. Ден 71.") },
			{ 12.5f, 17.0f, LOCTEXT("Intro3", "Казвам се Виктор Данев. Електроинженер съм.") },
			{ 18.0f, 23.0f, LOCTEXT("Intro4", "Този ден изпитвахме ЦЕРБЕР:\nсистемата за автоматичен ответен удар.") },
			{ 24.0f, 28.5f, LOCTEXT("Intro5", "Аз бях на ремонт в електроотсека,\nс дихателен апарат.") },
			{ 29.5f, 33.0f, LOCTEXT("Intro6", "Избухна пожар.") },
			{ 34.0f, 38.5f, LOCTEXT("Intro7", "Гасителната система пусна газ\nпо целия кораб.") },
			{ 40.5f, 44.0f, LOCTEXT("Intro8", "После всичко утихна.") },
		};
		return Lines;
	}

	constexpr float IntroTail = 2.f;
	constexpr float IntroFade = 0.8f;
}

float UIntroWidget::GetDuration()
{
	return GetIntroLines().Last().End + IntroTail;
}

void UIntroWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	SetIsFocusable(true);
	LineText->SetText(FText::GetEmpty());
}

void UIntroWidget::NativeConstruct()
{
	Super::NativeConstruct();
	Audio = Sound ? UGameplayStatics::CreateSound2D(this, Sound) : nullptr;
	if (Audio)
	{
		// Светът е на пауза, докато върви интрото.
		Audio->bIsUISound = true;
		Audio->Play();
	}
}

FText UIntroWidget::GetLine() const { return LineText->GetText(); }

void UIntroWidget::NativeTick(const FGeometry& Geometry, float DeltaTime)
{
	Super::NativeTick(Geometry, DeltaTime);
	// Първият кадър може да е дълъг, докато нивото зарежда.
	Time += FMath::Min(DeltaTime, 0.1f);
	const TArray<FIntroLine>& Lines = GetIntroLines();
	const int32 Current = Lines.IndexOfByPredicate([this](const FIntroLine& Line) { return Time >= Line.Start && Time < Line.End; });
	if (Current != Shown)
	{
		Shown = Current;
		LineText->SetText(Lines.IsValidIndex(Current) ? Lines[Current].Text : FText::GetEmpty());
	}
	if (Lines.IsValidIndex(Current))
	{
		LineText->SetRenderOpacity(FMath::Clamp(FMath::Min(Time - Lines[Current].Start, Lines[Current].End - Time) / IntroFade, 0.f, 1.f));
	}
	if (Time >= GetDuration())
	{
		Skip();
	}
}

void UIntroWidget::Skip()
{
	if (bDone)
	{
		return;
	}
	bDone = true;
	if (Audio)
	{
		Audio->FadeOut(0.4f, 0.f);
	}
	OnFinished.ExecuteIfBound();
}

FReply UIntroWidget::NativeOnKeyDown(const FGeometry& Geometry, const FKeyEvent& KeyEvent)
{
	const FKey Key = KeyEvent.GetKey();
	if ((Key == EKeys::SpaceBar || Key == EKeys::Enter || Key == EKeys::Escape) && !KeyEvent.IsRepeat())
	{
		Skip();
	}
	return FReply::Handled();
}

#undef LOCTEXT_NAMESPACE
