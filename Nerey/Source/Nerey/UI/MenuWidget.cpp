#include "UI/MenuWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Checks/TestJump.h"
#include "Components/AudioComponent.h"
#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/ScrollBox.h"
#include "Components/ScrollBoxSlot.h"
#include "Components/Slider.h"
#include "Components/TextBlock.h"
#include "Components/WidgetSwitcher.h"
#include "Core/CountdownSubsystem.h"
#include "Core/NereyUserSettings.h"
#include "Core/SaveSubsystem.h"
#include "Core/StorySubsystem.h"
#include "Kismet/GameplayStatics.h"
#include "Player/NereyPlayerController.h"

#define LOCTEXT_NAMESPACE "Nerey"

namespace
{
	/** Плъзгачът за мишката: от 0.2 до 3, а 1 е точно в средата. */
	constexpr float MouseSlowest = 0.2f;
	constexpr float MouseFastest = 3.f;

	float SliderToMouse(float Value)
	{
		return Value < 0.5f ? FMath::Lerp(MouseSlowest, 1.f, Value * 2.f) : FMath::Lerp(1.f, MouseFastest, Value * 2.f - 1.f);
	}

	float MouseToSlider(float Speed)
	{
		return FMath::Clamp(Speed < 1.f ? (Speed - MouseSlowest) / (1.f - MouseSlowest) * 0.5f : 0.5f + (Speed - 1.f) / (MouseFastest - 1.f) * 0.5f, 0.f, 1.f);
	}

	FText OnOff(bool bOn) { return bOn ? LOCTEXT("SettingOn", "Да") : LOCTEXT("SettingOff", "Не"); }
}

void USaveRowWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	RowButton->OnClicked.AddDynamic(this, &USaveRowWidget::HandleClick);
}

void USaveRowWidget::Setup(const FString& InSlot, const FText& Title, const FText& Details, bool bUsable)
{
	SlotName = InSlot;
	TitleText->SetText(Title);
	DetailsText->SetText(Details);
	RowButton->SetIsEnabled(bUsable);
}

void USaveRowWidget::HandleClick()
{
	OnChosen.ExecuteIfBound(SlotName);
}

void UMenuWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	SetIsFocusable(true);
	WarningButton->OnClicked.AddDynamic(this, &UMenuWidget::HandleWarning);
	WarningCalmButton->OnClicked.AddDynamic(this, &UMenuWidget::HandleWarningCalm);
	NewGameButton->OnClicked.AddDynamic(this, &UMenuWidget::HandleNewGame);
	ContinueButton->OnClicked.AddDynamic(this, &UMenuWidget::HandleContinue);
	SettingsButton->OnClicked.AddDynamic(this, &UMenuWidget::HandleSettings);
	CreditsButton->OnClicked.AddDynamic(this, &UMenuWidget::HandleCredits);
	QuitButton->OnClicked.AddDynamic(this, &UMenuWidget::HandleQuit);
	SavesBackButton->OnClicked.AddDynamic(this, &UMenuWidget::HandleBack);
	SettingsBackButton->OnClicked.AddDynamic(this, &UMenuWidget::HandleBack);
	CreditsBackButton->OnClicked.AddDynamic(this, &UMenuWidget::HandleBack);
	GraphicsButton->OnClicked.AddDynamic(this, &UMenuWidget::HandleGraphics);
	VolumeSlider->OnValueChanged.AddDynamic(this, &UMenuWidget::HandleVolume);
	MouseSlider->OnValueChanged.AddDynamic(this, &UMenuWidget::HandleMouse);
	SubtitlesButton->OnClicked.AddDynamic(this, &UMenuWidget::HandleSubtitles);
	CalmButton->OnClicked.AddDynamic(this, &UMenuWidget::HandleCalm);
#if !UE_BUILD_SHIPPING
	AddTestButtons();
#endif
}

#if !UE_BUILD_SHIPPING
void UMenuWidget::AddTestButtons()
{
	UPanelWidget* Column = WidgetTree->FindWidget<UPanelWidget>(TEXT("MainColumn"));
	for (const TestJump::FPlace& Place : TestJump::GetPlaces())
	{
		USaveRowWidget* Row = Column && RowClass ? CreateWidget<USaveRowWidget>(this, RowClass) : nullptr;
		if (!Row)
		{
			return;
		}
		Row->Setup(Place.Name, Place.Title, LOCTEXT("TestOnly", "Няма го в готовата игра"), true);
		Row->OnChosen.BindWeakLambda(this, [this](const FString& Name)
		{
			UGameplayStatics::OpenLevel(this, FName(*UGameplayStatics::GetCurrentLevelName(this)), true, FString::Printf(TEXT("%s=%s"), TestJump::Option, *Name));
		});
		Column->AddChild(Row);
	}
}
#endif

void UMenuWidget::NativeConstruct()
{
	Super::NativeConstruct();
	Audio = Ambience ? UGameplayStatics::CreateSound2D(this, Ambience, 0.5f) : nullptr;
	if (Audio)
	{
		// Светът е на пауза, докато менюто е отворено.
		Audio->bIsUISound = true;
	}
}

void UMenuWidget::NativeDestruct()
{
	if (Audio)
	{
		Audio->Stop();
	}
	Super::NativeDestruct();
}

UButton* UMenuWidget::FindButton(FName Name) const
{
	return WidgetTree->FindWidget<UButton>(Name);
}

void UMenuWidget::ShowPage(EMenuPage NewPage, bool bMainMenu)
{
	Page = NewPage;
	bFromMain = bMainMenu;
	Pages->SetActiveWidgetIndex(static_cast<int32>(Page));
	// На главната страница корабът се вижда, на другите текстът е по-важен.
	Shade->SetBrushColor(FLinearColor(0.f, 0.f, 0.f, Page == EMenuPage::Warning ? 1.f : Page == EMenuPage::Main ? 0.25f : 0.9f));
	if (Audio && bFromMain && Page != EMenuPage::Warning && !Audio->IsPlaying())
	{
		Audio->FadeIn(2.f);
	}
	if (Page == EMenuPage::Main)
	{
		ContinueButton->SetIsEnabled(USaveSubsystem::HasSaves());
	}
	else if (Page == EMenuPage::Saves)
	{
		FillSaves();
	}
	else if (Page == EMenuPage::Settings)
	{
		ShowSettings();
	}
}

void UMenuWidget::FillSaves()
{
	SavesList->ClearChildren();
	if (!RowClass)
	{
		return;
	}
	for (const FSaveEntry& Entry : GetWorld()->GetSubsystem<USaveSubsystem>()->ListSaves())
	{
		USaveRowWidget* Row = CreateWidget<USaveRowWidget>(this, RowClass);
		const FText Title = Entry.Part > 0
			? FText::Format(LOCTEXT("SavePartTitle", "Загадка {0}: {1}, ракети на дъното: {2}"), Entry.Progress + 1, FStoryRules::GetPuzzleName(Entry.Progress + 1), Entry.Part)
			: FText::Format(LOCTEXT("SaveTitle", "След загадка {0}: {1}"), Entry.Progress, FStoryRules::GetPuzzleName(Entry.Progress));
		const FText Date = FText::FromString(Entry.SavedAt.ToString(TEXT("%d.%m.%Y, %H:%M")));
		const FText Details = Entry.bUsable
			? FText::Format(LOCTEXT("SaveDetails", "Остават {0}     {1}"), FText::FromString(FCountdown::Format(Entry.RemainingSeconds)), Date)
			: FText::Format(LOCTEXT("SaveOld", "От по-стара версия на играта     {0}"), Date);
		Row->Setup(Entry.Slot, Title, Details, Entry.bUsable);
		Row->OnChosen.BindUObject(this, &UMenuWidget::HandleSave);
		CastChecked<UScrollBoxSlot>(SavesList->AddChild(Row))->SetPadding(FMargin(0.f, 0.f, 0.f, 8.f));
	}
}

void UMenuWidget::ShowSettings()
{
	const UNereyUserSettings& Settings = UNereyUserSettings::Get();
	GraphicsText->SetText(UNereyUserSettings::GetGraphicsName(Settings.GetGraphicsLevel()));
	VolumeSlider->SetValue(Settings.Volume);
	VolumeText->SetText(FText::AsPercent(Settings.Volume));
	MouseSlider->SetValue(MouseToSlider(Settings.MouseSpeed));
	MouseText->SetText(FText::AsPercent(Settings.MouseSpeed));
	SubtitlesText->SetText(OnOff(Settings.bSubtitles));
	CalmText->SetText(OnOff(Settings.bCalm));
}

FReply UMenuWidget::NativeOnKeyDown(const FGeometry& Geometry, const FKeyEvent& KeyEvent)
{
	if (KeyEvent.GetKey() == EKeys::Escape && !KeyEvent.IsRepeat())
	{
		HandleBack();
		return FReply::Handled();
	}
	return Super::NativeOnKeyDown(Geometry, KeyEvent);
}

void UMenuWidget::HandleBack()
{
	if (Page == EMenuPage::Warning || Page == EMenuPage::Main)
	{
		return;
	}
	if (Page == EMenuPage::Settings)
	{
		UNereyUserSettings::Get().SaveSettings();
	}
	if (bFromMain)
	{
		ShowPage(EMenuPage::Main, true);
	}
	else if (ANereyPlayerController* Player = GetOwningPlayer<ANereyPlayerController>())
	{
		Player->CloseMenu();
	}
}

void UMenuWidget::HandleWarning()
{
	GetOwningPlayer<ANereyPlayerController>()->OpenMenu(EMenuPage::Main);
}

void UMenuWidget::HandleWarningCalm()
{
	UNereyUserSettings::Get().bCalm = true;
	UNereyUserSettings::Get().SaveSettings();
	GetOwningPlayer<ANereyPlayerController>()->ApplySettings();
	HandleWarning();
}

void UMenuWidget::HandleNewGame()
{
	GetOwningPlayer<ANereyPlayerController>()->StartNewGame();
}

void UMenuWidget::HandleContinue()
{
	ShowPage(EMenuPage::Saves, bFromMain);
}

void UMenuWidget::HandleSettings()
{
	ShowPage(EMenuPage::Settings, bFromMain);
}

void UMenuWidget::HandleCredits()
{
	ShowPage(EMenuPage::Credits, bFromMain);
}

void UMenuWidget::HandleQuit()
{
	GetOwningPlayer<ANereyPlayerController>()->QuitToWindows();
}

void UMenuWidget::HandleSave(const FString& SlotName)
{
	GetOwningPlayer<ANereyPlayerController>()->LoadSave(SlotName);
}

void UMenuWidget::HandleGraphics()
{
	UNereyUserSettings& Settings = UNereyUserSettings::Get();
	Settings.SetGraphicsLevel(static_cast<EGraphicsLevel>((static_cast<int32>(Settings.GetGraphicsLevel()) + 1) % 4));
	Settings.ApplyNonResolutionSettings();
	GetOwningPlayer<ANereyPlayerController>()->ApplySettings();
	ShowSettings();
}

void UMenuWidget::HandleVolume(float Value)
{
	UNereyUserSettings::Get().Volume = Value;
	GetOwningPlayer<ANereyPlayerController>()->ApplySettings();
	VolumeText->SetText(FText::AsPercent(Value));
}

void UMenuWidget::HandleMouse(float Value)
{
	UNereyUserSettings::Get().MouseSpeed = SliderToMouse(Value);
	MouseText->SetText(FText::AsPercent(SliderToMouse(Value)));
}

void UMenuWidget::HandleSubtitles()
{
	UNereyUserSettings& Settings = UNereyUserSettings::Get();
	Settings.bSubtitles = !Settings.bSubtitles;
	ShowSettings();
}

void UMenuWidget::HandleCalm()
{
	UNereyUserSettings& Settings = UNereyUserSettings::Get();
	Settings.bCalm = !Settings.bCalm;
	GetOwningPlayer<ANereyPlayerController>()->ApplySettings();
	ShowSettings();
}

#undef LOCTEXT_NAMESPACE
