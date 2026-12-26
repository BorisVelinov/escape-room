#pragma once

#include "GameFramework/PlayerController.h"
#include "NereyPlayerController.generated.h"

class UDocumentWidget;
class UHUDWidget;
class UIntroWidget;
class UInputAction;
class UInputMappingContext;
class UInventoryWidget;
class UScreenWidget;
enum class EEnding : uint8;
enum class EGamePhase : uint8;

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

	/** Показва текст за четене. Времето продължава да тече, а играчът стои на място. */
	void ShowDocument(const FText& Title, const FText& Body);
	void CloseDocument();
	UDocumentWidget* GetDocument() const { return Document; }

	/** Отваря избраната бележка или дневник. */
	void ReadSelected();

	/** Инвентарът с I. Времето тече и докато е отворен. */
	void ToggleInventory();
	void CloseInventory();
	UInventoryWidget* GetInventoryPanel() const { return InventoryPanel; }

	UScreenWidget* GetScreen() const { return Screen; }

	/** Интрото, докато върви. */
	UIntroWidget* GetIntro() const { return Intro; }
	void SkipIntro();

	/** Екранът за един от трите края. */
	void ShowEnding(EEnding Ending, bool bLaunchStopped);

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

private:
	/** Слага таван на рисуваната резолюция (виж MaxRenderHeight). */
	void LimitRenderSize(FViewport* Viewport, uint32 Unused);
	/** При четене и в инвентара героят стои и не се оглежда. В инвентара има и мишка. */
	void UpdateFreeze();
	void HandlePhaseChanged(EGamePhase Phase);
	void StartIntro();
	void FinishIntro();
	void ShowScreen(const FText& Title, const FText& Body, bool bCanResume);

	UPROPERTY(Transient)
	TObjectPtr<UHUDWidget> HUDWidget;

	UPROPERTY(Transient)
	TObjectPtr<UIntroWidget> Intro;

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
	TObjectPtr<UInputMappingContext> PauseMapping;
};
