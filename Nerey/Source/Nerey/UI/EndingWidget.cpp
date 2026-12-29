#include "UI/EndingWidget.h"

#include "Components/Border.h"
#include "Components/TextBlock.h"
#include "Core/CountdownSubsystem.h"
#include "Core/NereyUserSettings.h"
#include "Core/StorySubsystem.h"

#define LOCTEXT_NAMESPACE "Nerey"

namespace
{
	/** Побеляване, стоене и потъмняване след взрива. */
	constexpr float WhiteTime = 0.25f;
	constexpr float WhiteHold = 0.5f;
	constexpr float BlackTime = 2.2f;
	constexpr float LineTime = 5.5f;
	constexpr float LineFade = 0.8f;
	constexpr float ShadeTime = 2.f;
	constexpr float ResultTime = 12.f;
	/** Точки в секунда. */
	constexpr float CreditsSpeed = 62.f;
	constexpr float CreditsStart = 1100.f;
}

TArray<FText> UEndingWidget::GetWords(const FEndingInfo& Info)
{
	switch (Info.Ending)
	{
	case EEnding::Good:
	{
		TArray<FText> Lines = { LOCTEXT("GoodWords", "Войната не започна.\nНа борда бяха 84 души.") };
		if (Info.bProof)
		{
			Lines.Add(LOCTEXT("ProofWords", "Доказателствата са у теб."));
		}
		return Lines;
	}
	case EEnding::Bitter:
		return { LOCTEXT("BitterWords", "Ти оцеля.\nОкеанът няма да забрави.") };
	default:
		return { Info.bLaunchStopped ? LOCTEXT("LostLateWords", "Войната не започна.\nТи остана с екипажа.") : LOCTEXT("LostWords", "Ракетите излетяха.\nВойната започна.") };
	}
}

FText UEndingWidget::GetEndingName(EEnding Ending)
{
	switch (Ending)
	{
	case EEnding::Good: return LOCTEXT("GoodName", "ДОБЪР КРАЙ");
	case EEnding::Bitter: return LOCTEXT("BitterName", "ГОРЧИВ КРАЙ");
	default: return LOCTEXT("BadName", "ЛОШ КРАЙ");
	}
}

void UEndingWidget::Setup(const FEndingInfo& Info)
{
	Words = GetWords(Info);
	bLost = Info.Ending == EEnding::Bad;
	ResultTitle->SetText(GetEndingName(Info.Ending));
	ResultText->SetText(FText::Format(LOCTEXT("ResultBody", "Оставащо време: {0}\nПолзвани подсказки: {1}"), FText::FromString(FCountdown::Format(Info.RemainingSeconds)), Info.HintsUsed));
	SetPart(bLost ? EPart::Blast : EPart::Words);
}

FText UEndingWidget::GetLine() const { return LineText->GetText(); }
FText UEndingWidget::GetResult() const { return ResultText->GetText(); }

void UEndingWidget::SetPart(EPart NewPart)
{
	Part = NewPart;
	Time = 0.f;
	ShownLine = INDEX_NONE;
	LineText->SetText(FText::GetEmpty());
	const auto Show = [](UWidget& Widget, bool bOn) { Widget.SetVisibility(bOn ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed); };
	Show(*ResultBox, Part == EPart::Result);
	Show(*CreditsBox, Part == EPart::Credits);
	Show(*SkipText, Part == EPart::Result || Part == EPart::Credits);
	if (Part == EPart::Credits)
	{
		CreditsBox->SetRenderTranslation(FVector2D(0.0, CreditsStart));
	}
	if (Part >= EPart::Result)
	{
		Shade->SetBrushColor(FLinearColor::Black);
	}
	if (Part == EPart::Done)
	{
		OnFinished.ExecuteIfBound();
	}
}

void UEndingWidget::Advance()
{
	if (Part != EPart::Done)
	{
		SetPart(static_cast<EPart>(static_cast<uint8>(Part) + 1));
	}
}

void UEndingWidget::NativeTick(const FGeometry& Geometry, float DeltaTime)
{
	Super::NativeTick(Geometry, DeltaTime);
	Time += FMath::Min(DeltaTime, 0.1f);
	switch (Part)
	{
	case EPart::Blast:
	{
		// „Намалено мигане“: вместо бял проблясък екранът само избледнява меко към сиво и угасва.
		const bool bCalm = UNereyUserSettings::IsCalm();
		const float Since = Time - BlastDelay, Rise = bCalm ? 1.2f : WhiteTime;
		const float Alpha = FMath::Clamp(Since / Rise, 0.f, 1.f);
		const float Light = (bCalm ? 0.16f : 1.f) * (1.f - FMath::SmoothStep(Rise + WhiteHold, Rise + WhiteHold + BlackTime, Since));
		Shade->SetBrushColor(FLinearColor(Light, Light, Light, Alpha));
		if (Since > Rise + WhiteHold + BlackTime + 0.4f)
		{
			Advance();
		}
		break;
	}
	case EPart::Words:
	{
		const int32 Line = FMath::FloorToInt32(Time / LineTime);
		if (Line != ShownLine)
		{
			ShownLine = Line;
			LineText->SetText(Words.IsValidIndex(Line) ? Words[Line] : FText::GetEmpty());
		}
		const float Within = Time - Line * LineTime;
		LineText->SetRenderOpacity(FMath::Clamp(FMath::Min(Within, LineTime - Within) / LineFade, 0.f, 1.f));
		// Последната картина остава жива зад думите и угасва чак след тях. При загуба вече е черно.
		const float Dark = bLost ? 1.f : FMath::Clamp((Time - Words.Num() * LineTime) / ShadeTime, 0.f, 1.f);
		Shade->SetBrushColor(FLinearColor(0.f, 0.f, 0.f, FMath::Max(Dark, bLost ? 1.f : 0.f)));
		if (Time > Words.Num() * LineTime + (bLost ? 0.f : ShadeTime))
		{
			Advance();
		}
		break;
	}
	case EPart::Result:
		ResultBox->SetRenderOpacity(FMath::Clamp(Time / LineFade, 0.f, 1.f));
		if (Time > ResultTime)
		{
			Advance();
		}
		break;
	case EPart::Credits:
	{
		const float Shift = CreditsStart - Time * CreditsSpeed;
		CreditsBox->SetRenderTranslation(FVector2D(0.0, Shift));
		const float Height = CreditsBox->GetDesiredSize().Y;
		if (Height > 0.f && Shift < -Height)
		{
			Advance();
		}
		break;
	}
	default:
		break;
	}
}

#undef LOCTEXT_NAMESPACE
