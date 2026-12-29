#pragma once

#include "Blueprint/UserWidget.h"
#include "MenuWidget.generated.h"

class UAudioComponent;
class UBorder;
class UButton;
class UScrollBox;
class USlider;
class USoundBase;
class UTextBlock;
class UWidgetSwitcher;

/** Страниците са в този ред и в WBP_Menu. */
enum class EMenuPage : uint8
{
	/** Мигащи светлини: излиза преди главното меню. */
	Warning,
	Main,
	Saves,
	Settings,
	Credits
};

DECLARE_DELEGATE_OneParam(FSaveChosen, const FString&);

/** Ред от списъка със записи. Подредбата е в WBP_SaveRow. */
UCLASS(Abstract)
class NEREY_API USaveRowWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	void Setup(const FString& InSlot, const FText& Title, const FText& Details, bool bUsable);
	const FString& GetSlotName() const { return SlotName; }
	UButton* GetButton() const { return RowButton; }

	FSaveChosen OnChosen;

protected:
	virtual void NativeOnInitialized() override;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UButton> RowButton;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> TitleText;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> DetailsText;

private:
	UFUNCTION()
	void HandleClick();

	FString SlotName;
};

/** Предупреждението, главното меню, записите, настройките и авторите. Настройките и записите се отварят и от паузата. */
UCLASS(Abstract)
class NEREY_API UMenuWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	/** bMainMenu: зад страницата е главното меню, иначе играта на пауза. */
	void ShowPage(EMenuPage NewPage, bool bMainMenu);
	EMenuPage GetPage() const { return Page; }

	UScrollBox* GetSavesList() const { return SavesList; }

	/** Името на бутона, както в WBP_Menu. За тестовете. */
	UButton* FindButton(FName Name) const;

protected:
	virtual void NativeOnInitialized() override;
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;
	virtual FReply NativeOnKeyDown(const FGeometry& Geometry, const FKeyEvent& KeyEvent) override;

	UPROPERTY(EditDefaultsOnly, Category = "Menu")
	TSubclassOf<USaveRowWidget> RowClass;

	/** Далечното боботене на кораба зад главното меню. */
	UPROPERTY(EditDefaultsOnly, Category = "Menu")
	TObjectPtr<USoundBase> Ambience;

	/** Затъмнява кораба или играта зад менюто. */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UBorder> Shade;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UWidgetSwitcher> Pages;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UButton> WarningButton;

	/** Включва намаленото мигане още от предупреждението. */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UButton> WarningCalmButton;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UButton> NewGameButton;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UButton> ContinueButton;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UButton> SettingsButton;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UButton> CreditsButton;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UButton> QuitButton;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UScrollBox> SavesList;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UButton> SavesBackButton;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UButton> GraphicsButton;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> GraphicsText;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<USlider> VolumeSlider;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> VolumeText;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<USlider> MouseSlider;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> MouseText;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UButton> SubtitlesButton;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> SubtitlesText;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UButton> CalmButton;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> CalmText;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UButton> SettingsBackButton;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UButton> CreditsBackButton;

private:
#if !UE_BUILD_SHIPPING
	/** Бутоните за бърз достъп до краищата, само в тестовите билдове. */
	void AddTestButtons();
#endif

	UFUNCTION()
	void HandleWarning();

	UFUNCTION()
	void HandleWarningCalm();

	UFUNCTION()
	void HandleNewGame();

	UFUNCTION()
	void HandleContinue();

	UFUNCTION()
	void HandleSettings();

	UFUNCTION()
	void HandleCredits();

	UFUNCTION()
	void HandleQuit();

	UFUNCTION()
	void HandleBack();

	UFUNCTION()
	void HandleGraphics();

	UFUNCTION()
	void HandleVolume(float Value);

	UFUNCTION()
	void HandleMouse(float Value);

	UFUNCTION()
	void HandleSubtitles();

	UFUNCTION()
	void HandleCalm();

	void HandleSave(const FString& Slot);
	void FillSaves();
	void ShowSettings();

	UPROPERTY(Transient)
	TObjectPtr<UAudioComponent> Audio;

	EMenuPage Page = EMenuPage::Main;
	bool bFromMain = true;
};
