#include "Player/NereyPlayerController.h"

#include "Core/CountdownSubsystem.h"
#include "Core/NereyGameMode.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "InputAction.h"
#include "InputMappingContext.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"
#include "UI/HUDWidget.h"
#include "UI/ScreenWidget.h"

#define LOCTEXT_NAMESPACE "Nerey"

void ANereyPlayerController::BeginPlay()
{
	Super::BeginPlay();
	SetInputMode(FInputModeGameOnly());
	SetShowMouseCursor(false);

	if (HUDClass)
	{
		HUDWidget = CreateWidget<UHUDWidget>(this, HUDClass);
		HUDWidget->AddToViewport();
	}
	if (ANereyGameMode* GameMode = GetWorld()->GetAuthGameMode<ANereyGameMode>())
	{
		GameMode->OnPhaseChanged.AddUObject(this, &ANereyPlayerController::HandlePhaseChanged);
	}
}

void ANereyPlayerController::SetupInputComponent()
{
	Super::SetupInputComponent();
	PauseAction = NewObject<UInputAction>(this, TEXT("Pause"));
	PauseMapping = NewObject<UInputMappingContext>(this);
	PauseMapping->MapKey(PauseAction, EKeys::Escape);
	if (auto* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(GetLocalPlayer()))
	{
		Subsystem->AddMappingContext(PauseMapping, 1);
	}
	CastChecked<UEnhancedInputComponent>(InputComponent)->BindAction(PauseAction, ETriggerEvent::Started, this, &ANereyPlayerController::PauseGame);
}

void ANereyPlayerController::HandlePhaseChanged(EGamePhase Phase)
{
	if (Phase == EGamePhase::Finished)
	{
		ShowScreen(LOCTEXT("EndTitle", "Край на прототипа"),
			FText::Format(LOCTEXT("EndBody", "Оставащо време: {0}"), GetWorld()->GetSubsystem<UCountdownSubsystem>()->GetRemainingText()), false);
	}
	else if (Phase == EGamePhase::Lost)
	{
		ShowScreen(LOCTEXT("LostTitle", "Загуби"), LOCTEXT("LostBody", "Времето изтече."), false);
	}
}

void ANereyPlayerController::PauseGame()
{
	if (!Screen)
	{
		ShowScreen(LOCTEXT("PauseTitle", "Пауза"), LOCTEXT("PauseBody", "Таймерът е спрян."), true);
	}
}

void ANereyPlayerController::ShowScreen(const FText& Title, const FText& Body, bool bCanResume)
{
	if (Screen)
	{
		Screen->RemoveFromParent();
		Screen = nullptr;
	}
	SetPause(true);
	if (!ScreenClass)
	{
		return;
	}
	Screen = CreateWidget<UScreenWidget>(this, ScreenClass);
	Screen->Setup(Title, Body, bCanResume);
	Screen->AddToViewport(10);

	FInputModeUIOnly InputMode;
	InputMode.SetWidgetToFocus(Screen->TakeWidget());
	SetInputMode(InputMode);
	SetShowMouseCursor(true);
}

void ANereyPlayerController::ResumeGame()
{
	if (Screen)
	{
		Screen->RemoveFromParent();
		Screen = nullptr;
	}
	SetInputMode(FInputModeGameOnly());
	SetShowMouseCursor(false);
	SetPause(false);
}

void ANereyPlayerController::RestartGame()
{
	UGameplayStatics::OpenLevel(this, FName(*UGameplayStatics::GetCurrentLevelName(this)));
}

void ANereyPlayerController::QuitToWindows()
{
	UKismetSystemLibrary::QuitGame(this, this, EQuitPreference::Quit, false);
}

#undef LOCTEXT_NAMESPACE
