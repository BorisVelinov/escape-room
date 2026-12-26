#include "Player/NereyPlayerController.h"

#include "Core/CountdownSubsystem.h"
#include "Core/NereyGameMode.h"
#include "Core/NereySettings.h"
#include "Engine/GameViewportClient.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "InputAction.h"
#include "InputMappingContext.h"
#include "HAL/IConsoleManager.h"
#include "Inventory/InventoryComponent.h"
#include "Inventory/ItemDefinition.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Nerey.h"
#include "Player/NereyCharacter.h"
#include "UI/DocumentWidget.h"
#include "UI/HUDWidget.h"
#include "UI/IntroWidget.h"
#include "UI/InventoryWidget.h"
#include "UI/ScreenWidget.h"
#include "UnrealClient.h"

#define LOCTEXT_NAMESPACE "Nerey"

namespace
{
	const TCHAR* SkipIntroOption = TEXT("NoIntro");
}

void ANereyPlayerController::BeginPlay()
{
	Super::BeginPlay();
	SetInputMode(FInputModeGameOnly());
	SetShowMouseCursor(false);

	FViewport::ViewportResizedEvent.AddUObject(this, &ANereyPlayerController::LimitRenderSize);
	if (UGameViewportClient* Client = GetWorld()->GetGameViewport())
	{
		LimitRenderSize(Client->Viewport, 0);
	}

	if (HUDClass)
	{
		HUDWidget = CreateWidget<UHUDWidget>(this, HUDClass);
		HUDWidget->AddToViewport();
	}
	if (ANereyGameMode* GameMode = GetWorld()->GetAuthGameMode<ANereyGameMode>())
	{
		GameMode->OnPhaseChanged.AddUObject(this, &ANereyPlayerController::HandlePhaseChanged);
		// След рестарт интрото не се повтаря.
		if (IntroClass && !UGameplayStatics::HasOption(GameMode->OptionsString, SkipIntroOption))
		{
			StartIntro();
		}
	}
}

void ANereyPlayerController::StartIntro()
{
	Intro = CreateWidget<UIntroWidget>(this, IntroClass);
	Intro->OnFinished.BindUObject(this, &ANereyPlayerController::FinishIntro);
	Intro->AddToViewport(20);
	// Светът чака: нито събуждането, нито алармата тръгват под черния екран.
	SetPause(true);
	FInputModeUIOnly InputMode;
	InputMode.SetWidgetToFocus(Intro->TakeWidget());
	SetInputMode(InputMode);
}

void ANereyPlayerController::FinishIntro()
{
	if (Intro)
	{
		Intro->RemoveFromParent();
		Intro = nullptr;
		SetInputMode(FInputModeGameOnly());
		SetPause(false);
	}
}

void ANereyPlayerController::SkipIntro()
{
	if (Intro)
	{
		Intro->Skip();
	}
}

void ANereyPlayerController::EndPlay(const EEndPlayReason::Type Reason)
{
	FViewport::ViewportResizedEvent.RemoveAll(this);
	Super::EndPlay(Reason);
}

void ANereyPlayerController::LimitRenderSize(FViewport* Viewport, uint32 Unused)
{
	const UGameViewportClient* Client = GetWorld() ? GetWorld()->GetGameViewport() : nullptr;
	IConsoleVariable* Percentage = IConsoleManager::Get().FindConsoleVariable(TEXT("r.SecondaryScreenPercentage.GameViewport"));
	if (!Client || !Viewport || Viewport != Client->Viewport || !Percentage || Viewport->GetSizeXY().Y <= 0)
	{
		return;
	}
	const float Limit = 100.f * GetDefault<UNereySettings>()->MaxRenderHeight / Viewport->GetSizeXY().Y;
	Percentage->Set(FMath::Min(Limit, 100.f), ECVF_SetByCode);
	UE_LOG(LogNerey, Display, TEXT("Viewport %s, render height %.0f"), *Viewport->GetSizeXY().ToString(), Viewport->GetSizeXY().Y * FMath::Min(Limit, 100.f) / 100.f);
}

void ANereyPlayerController::SetupInputComponent()
{
	Super::SetupInputComponent();
	PauseAction = NewObject<UInputAction>(this, TEXT("Pause"));
	PauseMapping = NewObject<UInputMappingContext>(this);
	PauseMapping->MapKey(PauseAction, EKeys::Escape);
	InventoryAction = NewObject<UInputAction>(this, TEXT("Inventory"));
	PauseMapping->MapKey(InventoryAction, EKeys::I);
	if (auto* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(GetLocalPlayer()))
	{
		Subsystem->AddMappingContext(PauseMapping, 1);
	}
	UEnhancedInputComponent* Input = CastChecked<UEnhancedInputComponent>(InputComponent);
	Input->BindAction(PauseAction, ETriggerEvent::Started, this, &ANereyPlayerController::PauseGame);
	Input->BindAction(InventoryAction, ETriggerEvent::Started, this, &ANereyPlayerController::ToggleInventory);
}

void ANereyPlayerController::HandlePhaseChanged(EGamePhase Phase)
{
	if (Phase == EGamePhase::Finished)
	{
		ShowScreen(LOCTEXT("EndTitle", "Край на прототипа"),
			FText::Format(LOCTEXT("EndBody", "Оставащо време: {0}"), GetWorld()->GetSubsystem<UCountdownSubsystem>()->GetRemainingText()), false);
	}
	else if (Phase == EGamePhase::Lost || Phase == EGamePhase::Escaped)
	{
		ShowEnding(GetWorld()->GetAuthGameMode<ANereyGameMode>()->GetEnding(), GetWorld()->GetSubsystem<UStorySubsystem>()->IsLaunchStopped());
	}
}

void ANereyPlayerController::ShowEnding(EEnding Ending, bool bLaunchStopped)
{
	switch (Ending)
	{
	case EEnding::Good:
		ShowScreen(LOCTEXT("GoodTitle", "Спасен"),
			LOCTEXT("GoodBody", "Ракетите лежат обезвредени на дъното.\n„Нерей“ се взриви далеч от тях и океанът е чист.\nБрой оцелели: 1."), false);
		break;
	case EEnding::Bitter:
		ShowScreen(LOCTEXT("BitterTitle", "Спасен, но на каква цена"),
			LOCTEXT("BitterBody", "Няма ядрен взрив. Но „Нерей“ беше твърде близо до ракетите и ги разруши.\nРадиоактивното замърсяване ще остане в океана.\nБрой оцелели: 1."), false);
		break;
	case EEnding::Bad:
		ShowScreen(LOCTEXT("LostTitle", "Времето изтече"), bLaunchStopped
			? LOCTEXT("LostLateBody", "Ракетите са спрени, но „Нерей“ се самоунищожи.\nБрой оцелели: 0.")
			: LOCTEXT("LostBody", "ЦЕРБЕР изстреля ракетите. „Нерей“ се самоунищожи.\nБрой оцелели: 0."), false);
		break;
	}
}

void ANereyPlayerController::ShowDocument(const FText& Title, const FText& Body)
{
	if (Screen || !DocumentClass)
	{
		return;
	}
	CloseDocument();
	Document = CreateWidget<UDocumentWidget>(this, DocumentClass);
	Document->Setup(Title, Body);
	Document->AddToViewport(5);
	UpdateFreeze();
}

void ANereyPlayerController::ReadSelected()
{
	const ANereyCharacter* Hero = GetPawn<ANereyCharacter>();
	const UItemDefinition* Item = Hero ? Hero->GetInventory()->GetSelected() : nullptr;
	if (Item && !Item->Document.IsEmpty())
	{
		ShowDocument(Item->DisplayName, Item->Document);
	}
}

void ANereyPlayerController::ToggleInventory()
{
	const ANereyCharacter* Hero = GetPawn<ANereyCharacter>();
	if (InventoryPanel || Screen || !InventoryClass || !Hero || !Hero->IsAwake())
	{
		CloseDocument();
		CloseInventory();
		return;
	}
	CloseDocument();
	InventoryPanel = CreateWidget<UInventoryWidget>(this, InventoryClass);
	InventoryPanel->AddToViewport(4);
	UpdateFreeze();
}

void ANereyPlayerController::CloseInventory()
{
	if (InventoryPanel)
	{
		InventoryPanel->RemoveFromParent();
		InventoryPanel = nullptr;
		UpdateFreeze();
	}
}

void ANereyPlayerController::UpdateFreeze()
{
	const bool bFreeze = Document || InventoryPanel;
	if (bFreeze != bFrozen)
	{
		bFrozen = bFreeze;
		SetIgnoreMoveInput(bFreeze);
		SetIgnoreLookInput(bFreeze);
	}
	if (InventoryPanel && !bShowMouseCursor)
	{
		// Клавишите продължават да стигат до играта, за да работят I, E и Esc.
		FInputModeGameAndUI InputMode;
		InputMode.SetHideCursorDuringCapture(false);
		SetInputMode(InputMode);
		SetShowMouseCursor(true);
	}
	else if (!InventoryPanel && bShowMouseCursor)
	{
		SetInputMode(FInputModeGameOnly());
		SetShowMouseCursor(false);
	}
}

void ANereyPlayerController::CloseDocument()
{
	if (Document)
	{
		Document->RemoveFromParent();
		Document = nullptr;
		UpdateFreeze();
	}
}

void ANereyPlayerController::PauseGame()
{
	if (Document)
	{
		CloseDocument();
		return;
	}
	if (InventoryPanel)
	{
		CloseInventory();
		return;
	}
	if (!Screen)
	{
		ShowScreen(LOCTEXT("PauseTitle", "Пауза"), LOCTEXT("PauseBody", "Таймерът е спрян."), true);
	}
}

void ANereyPlayerController::ShowScreen(const FText& Title, const FText& Body, bool bCanResume)
{
	CloseDocument();
	CloseInventory();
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
	UGameplayStatics::OpenLevel(this, FName(*UGameplayStatics::GetCurrentLevelName(this)), true, SkipIntroOption);
}

void ANereyPlayerController::QuitToWindows()
{
	UKismetSystemLibrary::QuitGame(this, this, EQuitPreference::Quit, false);
}

#undef LOCTEXT_NAMESPACE
