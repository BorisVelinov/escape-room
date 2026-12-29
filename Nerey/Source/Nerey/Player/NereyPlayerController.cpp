#include "Player/NereyPlayerController.h"

#include "Camera/CameraActor.h"
#include "Checks/TestJump.h"
#include "Camera/CameraComponent.h"
#include "Core/CountdownSubsystem.h"
#include "Core/NereyGameMode.h"
#include "Core/NereyUserSettings.h"
#include "Core/SaveSubsystem.h"
#include "Core/SoundFade.h"
#include "Core/StorySubsystem.h"
#include "Engine/GameViewportClient.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "EngineUtils.h"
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
#include "Player/HeldItemComponent.h"
#include "Player/NereyCharacter.h"
#include "TimerManager.h"
#include "Puzzles/EscapeCapsule.h"
#include "UI/DocumentWidget.h"
#include "UI/EndingWidget.h"
#include "UI/HUDWidget.h"
#include "UI/IntroWidget.h"
#include "UI/InventoryWidget.h"
#include "UI/MenuWidget.h"
#include "UI/ScreenWidget.h"
#include "UnrealClient.h"
#include "World/NereyLamp.h"

#define LOCTEXT_NAMESPACE "Nerey"

namespace
{
	const TCHAR* SkipIntroOption = TEXT("NoIntro");
	const TCHAR* LoadOption = TEXT("Load");
	/** Предупреждението за мигащи светлини е веднъж на пускане. */
	bool bWarningAccepted = false;
}

void ANereyPlayerController::BeginPlay()
{
	Super::BeginPlay();
	SetInputMode(FInputModeGameOnly());
	SetShowMouseCursor(false);

	FViewport::ViewportResizedEvent.AddUObject(this, &ANereyPlayerController::LimitRenderSize);
	ApplySettings();

	if (HUDClass)
	{
		HUDWidget = CreateWidget<UHUDWidget>(this, HUDClass);
		HUDWidget->AddToViewport();
	}
	if (ANereyGameMode* GameMode = GetWorld()->GetAuthGameMode<ANereyGameMode>())
	{
		GameMode->OnPhaseChanged.AddUObject(this, &ANereyPlayerController::HandlePhaseChanged);
		const FString Slot = UGameplayStatics::ParseOption(GameMode->OptionsString, LoadOption);
		if (!Slot.IsEmpty())
		{
			// Врати и предмети още не са започнали: връщат се на следващия кадър, докато екранът е черен.
			GetWorldTimerManager().SetTimerForNextTick(FTimerDelegate::CreateUObject(this, &ANereyPlayerController::RestoreSave, Slot));
		}
#if !UE_BUILD_SHIPPING
		else if (const FString Place = UGameplayStatics::ParseOption(GameMode->OptionsString, TestJump::Option); !Place.IsEmpty())
		{
			GetWorldTimerManager().SetTimerForNextTick(FTimerDelegate::CreateWeakLambda(this, [this, Place] { TestJump::Go(*this, Place); }));
		}
#endif
		// След рестарт няма нито меню, нито интро.
		else if (!UGameplayStatics::HasOption(GameMode->OptionsString, SkipIntroOption))
		{
			OpenMainMenu();
		}
	}
}

void ANereyPlayerController::RestoreSave(FString Slot)
{
	if (!GetWorld()->GetSubsystem<USaveSubsystem>()->Restore(Slot))
	{
		OpenMainMenu();
	}
}

void ANereyPlayerController::FocusOn(UUserWidget& Widget, bool bCursor)
{
	SetPause(true);
	FInputModeUIOnly InputMode;
	InputMode.SetWidgetToFocus(Widget.TakeWidget());
	SetInputMode(InputMode);
	SetShowMouseCursor(bCursor);
}

void ANereyPlayerController::OpenMainMenu()
{
	if (!MenuClass)
	{
		StartNewGame();
		return;
	}
	MenuCamera = GetWorld()->SpawnActor<ACameraActor>(MenuViewPlace, MenuViewAngle);
	MenuCamera->GetCameraComponent()->SetFieldOfView(72.f);
	MenuCamera->GetCameraComponent()->SetConstraintAspectRatio(false);
	SetViewTarget(MenuCamera);
	if (HUDWidget)
	{
		HUDWidget->SetVisibility(ESlateVisibility::Collapsed);
	}
	// Светът чака, само сигналните лампи се въртят зад менюто.
	for (ANereyLamp* Lamp : TActorRange<ANereyLamp>(GetWorld()))
	{
		Lamp->SetTickableWhenPaused(true);
	}
	OpenMenu(bWarningAccepted ? EMenuPage::Main : EMenuPage::Warning);
}

void ANereyPlayerController::OpenMenu(EMenuPage Page)
{
	bWarningAccepted |= Page == EMenuPage::Main;
	if (!Menu && MenuClass)
	{
		Menu = CreateWidget<UMenuWidget>(this, MenuClass);
		Menu->AddToViewport(30);
	}
	if (Menu)
	{
		Menu->ShowPage(Page, MenuCamera != nullptr);
		if (Screen)
		{
			Screen->SetVisibility(ESlateVisibility::Collapsed);
		}
		FocusOn(*Menu, true);
	}
}

void ANereyPlayerController::CloseMenu()
{
	if (Menu)
	{
		Menu->RemoveFromParent();
		Menu = nullptr;
	}
	if (Screen)
	{
		Screen->SetVisibility(ESlateVisibility::Visible);
		FocusOn(*Screen, true);
	}
}

void ANereyPlayerController::StartNewGame()
{
	CloseMenu();
	if (MenuCamera)
	{
		SetViewTarget(GetPawn());
		MenuCamera->Destroy();
		MenuCamera = nullptr;
		for (ANereyLamp* Lamp : TActorRange<ANereyLamp>(GetWorld()))
		{
			Lamp->SetTickableWhenPaused(false);
		}
	}
	if (HUDWidget)
	{
		HUDWidget->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
	}
	if (IntroClass)
	{
		StartIntro();
	}
	else
	{
		ResumeGame();
	}
}

void ANereyPlayerController::ReturnToMenu()
{
	UGameplayStatics::OpenLevel(this, FName(*UGameplayStatics::GetCurrentLevelName(this)));
}

void ANereyPlayerController::LoadSave(const FString& Slot)
{
	UGameplayStatics::OpenLevel(this, FName(*UGameplayStatics::GetCurrentLevelName(this)), true, FString::Printf(TEXT("%s=%s"), LoadOption, *Slot));
}

void ANereyPlayerController::ApplySettings()
{
	UNereyUserSettings::Get().ApplyTo(*GetWorld());
	if (UGameViewportClient* Client = GetWorld()->GetGameViewport())
	{
		LimitRenderSize(Client->Viewport, 0);
	}
}

void ANereyPlayerController::StartIntro()
{
	Intro = CreateWidget<UIntroWidget>(this, IntroClass);
	Intro->OnFinished.BindUObject(this, &ANereyPlayerController::FinishIntro);
	Intro->AddToViewport(20);
	// Светът чака: нито събуждането, нито алармата тръгват под черния екран.
	FocusOn(*Intro, false);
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
	if (Menu && MenuCamera)
	{
		StartNewGame();
	}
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
	const float Limit = 100.f * UNereyUserSettings::Get().GetRenderHeight() / Viewport->GetSizeXY().Y;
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
	SkipAction = NewObject<UInputAction>(this, TEXT("Skip"));
	PauseMapping->MapKey(SkipAction, EKeys::SpaceBar);
	PauseMapping->MapKey(SkipAction, EKeys::Enter);
	if (auto* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(GetLocalPlayer()))
	{
		Subsystem->AddMappingContext(PauseMapping, 1);
	}
	UEnhancedInputComponent* Input = CastChecked<UEnhancedInputComponent>(InputComponent);
	Input->BindAction(SkipAction, ETriggerEvent::Started, this, &ANereyPlayerController::SkipScene);
	Input->BindAction(PauseAction, ETriggerEvent::Started, this, &ANereyPlayerController::PauseGame);
	Input->BindAction(InventoryAction, ETriggerEvent::Started, this, &ANereyPlayerController::ToggleInventory);
}

void ANereyPlayerController::HandlePhaseChanged(EGamePhase Phase)
{
	// При бягството капсулата сама стига до края: първо се вижда как „Нерей“ се отдалечава.
	if (Phase == EGamePhase::Lost)
	{
		StartEnding(false);
	}
}

void ANereyPlayerController::StartEnding(bool bProof)
{
	if (Ending || !EndingClass)
	{
		return;
	}
	const ANereyGameMode* GameMode = GetWorld()->GetAuthGameMode<ANereyGameMode>();
	FEndingInfo Info{ GameMode->GetEnding() };
	Info.bLaunchStopped = GetWorld()->GetSubsystem<UStorySubsystem>()->IsLaunchStopped();
	Info.bProof = bProof;
	Info.RemainingSeconds = GetWorld()->GetSubsystem<UCountdownSubsystem>()->GetRemainingSeconds();
	Info.HintsUsed = GetWorld()->GetSubsystem<USaveSubsystem>()->GetHintsUsed();

	CloseDocument();
	CloseInventory();
	if (HUDWidget)
	{
		HUDWidget->SetVisibility(ESlateVisibility::Collapsed);
	}
	SetIgnoreMoveInput(true);
	if (ANereyCharacter* Hero = GetPawn<ANereyCharacter>())
	{
		Hero->SetCinematic(true);
		if (Info.Ending == EEnding::Bad)
		{
			// Стените треперят до самия проблясък, после не се чува нищо.
			Hero->Shake(UEndingWidget::BlastDelay * 2.f);
			UGameplayStatics::PlaySound2D(this, BlastSound);
			GetWorldTimerManager().SetTimer(EndingTimer, FTimerDelegate::CreateWeakLambda(this, [this]
			{
				FadeWorldSounds(GetWorld(), 1.5f);
				UGameplayStatics::PlaySound2D(this, EndingMusic);
			}), UEndingWidget::BlastDelay + 1.6f, false);
		}
	}
	if (Info.Ending != EEnding::Bad)
	{
		UGameplayStatics::PlaySound2D(this, EndingMusic);
	}
	Ending = CreateWidget<UEndingWidget>(this, EndingClass);
	Ending->OnFinished.BindUObject(this, &ANereyPlayerController::ReturnToMenu);
	Ending->Setup(Info);
	Ending->AddToViewport(20);
}

void ANereyPlayerController::SkipScene()
{
	if (Ending)
	{
		Ending->Advance();
		return;
	}
	for (AEscapeCapsule* Capsule : TActorRange<AEscapeCapsule>(GetWorld()))
	{
		Capsule->SkipLaunch();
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
	UItemDefinition* Item = Hero ? Hero->GetInventory()->GetSelected() : nullptr;
	if (UHeldItemComponent::CanHold(Item))
	{
		CloseInventory();
		Hero->GetHeldItem()->Hold(Item);
	}
	else if (Item && !Item->Document.IsEmpty())
	{
		ShowDocument(Item->DisplayName, Item->Document);
	}
}

void ANereyPlayerController::ToggleInventory()
{
	const ANereyCharacter* Hero = GetPawn<ANereyCharacter>();
	if (InventoryPanel || Screen || !InventoryClass || !Hero || !Hero->IsAwake() || Hero->IsCinematic())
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
	if (Ending)
	{
		SkipScene();
		return;
	}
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
	if (!ScreenClass)
	{
		SetPause(true);
		return;
	}
	Screen = CreateWidget<UScreenWidget>(this, ScreenClass);
	Screen->Setup(Title, Body, bCanResume);
	Screen->AddToViewport(10);
	FocusOn(*Screen, true);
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
