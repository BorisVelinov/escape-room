#include "UI/ScreenWidget.h"

#include "Components/Button.h"
#include "Components/TextBlock.h"
#include "Core/SaveSubsystem.h"
#include "Player/NereyPlayerController.h"
#include "UI/MenuWidget.h"

void UScreenWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	SetIsFocusable(true);
	ResumeButton->OnClicked.AddDynamic(this, &UScreenWidget::HandleResume);
	RestartButton->OnClicked.AddDynamic(this, &UScreenWidget::HandleRestart);
	SavesButton->OnClicked.AddDynamic(this, &UScreenWidget::HandleSaves);
	SettingsButton->OnClicked.AddDynamic(this, &UScreenWidget::HandleSettings);
	MenuButton->OnClicked.AddDynamic(this, &UScreenWidget::HandleMenu);
	QuitButton->OnClicked.AddDynamic(this, &UScreenWidget::HandleQuit);
}

void UScreenWidget::Setup(const FText& Title, const FText& Body, bool bInCanResume)
{
	bCanResume = bInCanResume;
	TitleText->SetText(Title);
	BodyText->SetText(Body);
	SavesButton->SetIsEnabled(USaveSubsystem::HasSaves());
	ResumeButton->SetVisibility(bCanResume ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
}

FText UScreenWidget::GetTitle() const { return TitleText->GetText(); }
FText UScreenWidget::GetBody() const { return BodyText->GetText(); }

FReply UScreenWidget::NativeOnKeyDown(const FGeometry& Geometry, const FKeyEvent& KeyEvent)
{
	if (bCanResume && KeyEvent.GetKey() == EKeys::Escape && !KeyEvent.IsRepeat())
	{
		HandleResume();
		return FReply::Handled();
	}
	return Super::NativeOnKeyDown(Geometry, KeyEvent);
}

void UScreenWidget::HandleResume()
{
	if (ANereyPlayerController* Player = GetOwningPlayer<ANereyPlayerController>())
	{
		Player->ResumeGame();
	}
}

void UScreenWidget::HandleRestart()
{
	if (ANereyPlayerController* Player = GetOwningPlayer<ANereyPlayerController>())
	{
		Player->RestartGame();
	}
}

void UScreenWidget::HandleSaves()
{
	if (ANereyPlayerController* Player = GetOwningPlayer<ANereyPlayerController>())
	{
		Player->OpenMenu(EMenuPage::Saves);
	}
}

void UScreenWidget::HandleSettings()
{
	if (ANereyPlayerController* Player = GetOwningPlayer<ANereyPlayerController>())
	{
		Player->OpenMenu(EMenuPage::Settings);
	}
}

void UScreenWidget::HandleMenu()
{
	if (ANereyPlayerController* Player = GetOwningPlayer<ANereyPlayerController>())
	{
		Player->ReturnToMenu();
	}
}

void UScreenWidget::HandleQuit()
{
	if (ANereyPlayerController* Player = GetOwningPlayer<ANereyPlayerController>())
	{
		Player->QuitToWindows();
	}
}
