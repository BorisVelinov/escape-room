#pragma once

#include "GameFramework/PlayerController.h"
#include "NereyPlayerController.generated.h"

class UDocumentWidget;
class UEndingWidget;
class UHUDWidget;
class UIntroWidget;
class UInputAction;
class UInputMappingContext;
class UInventoryWidget;
class UMenuWidget;
class ACameraActor;
class UScreenWidget;
enum class EGamePhase : uint8;
enum class EMenuPage : uint8;

/** Интерфейсът на играча: HUD, пауза и крайните екрани. */
UCLASS()
class NEREY_API ANereyPlayerController : public APlayerController
{
	GENERATED_BODY()

public:
	void PauseGame();
	void ResumeGame();
	void RestartGame();
	void QuitToWindows();

	/** Страница от менюто. По средата на играта стои върху екрана за пауза. */
	void OpenMenu(EMenuPage Page);
	void CloseMenu();
	/** Главното меню: сегашната игра остава само в записите си. */
	void ReturnToMenu();
	/** От главното меню: интрото и събуждането. */
	void StartNewGame();
	/** Отваря нивото наново и връща играта до този запис. */
	void LoadSave(const FString& Slot);
	UMenuWidget* GetMenu() const { return Menu; }

	/** Настройките са сменени: прилага ги веднага. */
	void ApplySettings();

	/** Показва текст за четене. Времето продължава да тече, а играчът стои на място. */
	void ShowDocument(const FText& Title, const FText& Body);
	void CloseDocument();
	UDocumentWidget* GetDocument() const { return Document; }

	/** Отваря избраната бележка, а предмет за гледане взима в ръката. */
	void ReadSelected();

	/** Инвентарът с I. Времето тече и докато е отворен. */
	void ToggleInventory();
	void CloseInventory();
	UInventoryWidget* GetInventoryPanel() const { return InventoryPanel; }

	UScreenWidget* GetScreen() const { return Screen; }

	/** Интрото, докато върви. */
	UIntroWidget* GetIntro() const { return Intro; }
	/** Направо към събуждането: и през главното меню, и през интрото. За тестовете. */
	void SkipIntro();

	/** Краят: думите, резултатът и авторите, после главното меню. bProof: дневникът и телеграмата са у играча. */
	void StartEnding(bool bProof);
	UEndingWidget* GetEnding() const { return Ending; }
	/** Интервал, Enter: следващата част от края или повърхността, ако изстрелването вече е гледано веднъж. */
	void SkipScene();

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;
	virtual void SetupInputComponent() override;

	UPROPERTY(EditDefaultsOnly, Category = "UI")
	TSubclassOf<UHUDWidget> HUDClass;

	UPROPERTY(EditDefaultsOnly, Category = "UI")
	TSubclassOf<UScreenWidget> ScreenClass;

	UPROPERTY(EditDefaultsOnly, Category = "UI")
	TSubclassOf<UDocumentWidget> DocumentClass;

	UPROPERTY(EditDefaultsOnly, Category = "UI")
	TSubclassOf<UInventoryWidget> InventoryClass;

	UPROPERTY(EditDefaultsOnly, Category = "UI")
	TSubclassOf<UIntroWidget> IntroClass;

	UPROPERTY(EditDefaultsOnly, Category = "UI")
	TSubclassOf<UMenuWidget> MenuClass;

	UPROPERTY(EditDefaultsOnly, Category = "UI")
	TSubclassOf<UEndingWidget> EndingClass;

	/** Самоунищожението, когато героят още е на борда. */
	UPROPERTY(EditDefaultsOnly, Category = "Sound")
	TObjectPtr<USoundBase> BlastSound;

	/** Тихата музика: само на края. */
	UPROPERTY(EditDefaultsOnly, Category = "Sound")
	TObjectPtr<USoundBase> EndingMusic;

	/** Откъде се вижда корабът зад главното меню. */
	UPROPERTY(EditDefaultsOnly, Category = "UI")
	FVector MenuViewPlace = FVector(-395.0, -95.0, -165.0);

	UPROPERTY(EditDefaultsOnly, Category = "UI")
	FRotator MenuViewAngle = FRotator(-4.0, 12.0, 0.0);

private:
	/** Слага таван на рисуваната резолюция (виж MaxRenderHeight). */
	void LimitRenderSize(FViewport* Viewport, uint32 Unused);
	/** При четене и в инвентара героят стои и не се оглежда. В инвентара има и мишка. */
	void UpdateFreeze();
	void HandlePhaseChanged(EGamePhase Phase);
	/** Светът чака, а мишката и клавиатурата са за този екран. */
	void FocusOn(UUserWidget& Widget, bool bCursor);
	void OpenMainMenu();
	void RestoreSave(FString Slot);
	void StartIntro();
	void FinishIntro();
	void ShowScreen(const FText& Title, const FText& Body, bool bCanResume);

	UPROPERTY(Transient)
	TObjectPtr<UHUDWidget> HUDWidget;

	UPROPERTY(Transient)
	TObjectPtr<UIntroWidget> Intro;

	UPROPERTY(Transient)
	TObjectPtr<UMenuWidget> Menu;

	UPROPERTY(Transient)
	TObjectPtr<UEndingWidget> Ending;

	FTimerHandle EndingTimer;

	/** Има я само докато е отворено главното меню. */
	UPROPERTY(Transient)
	TObjectPtr<ACameraActor> MenuCamera;

	UPROPERTY(Transient)
	TObjectPtr<UScreenWidget> Screen;

	UPROPERTY(Transient)
	TObjectPtr<UDocumentWidget> Document;

	UPROPERTY(Transient)
	TObjectPtr<UInventoryWidget> InventoryPanel;

	UPROPERTY(Transient)
	TObjectPtr<UInputAction> InventoryAction;

	bool bFrozen = false;

	UPROPERTY(Transient)
	TObjectPtr<UInputAction> PauseAction;

	UPROPERTY(Transient)
	TObjectPtr<UInputAction> SkipAction;

	UPROPERTY(Transient)
	TObjectPtr<UInputMappingContext> PauseMapping;
};
