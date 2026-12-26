#pragma once

#include "Blueprint/UserWidget.h"
#include "ScreenWidget.generated.h"

class UButton;
class UTextBlock;

/** Един екран за пауза, край и загуба. Подредбата е в WBP_Screen. */
UCLASS(Abstract)
class NEREY_API UScreenWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	void Setup(const FText& Title, const FText& Body, bool bInCanResume);

	UButton* GetRestartButton() const { return RestartButton; }
	UButton* GetSavesButton() const { return SavesButton; }
	UButton* GetSettingsButton() const { return SettingsButton; }
	UButton* GetMenuButton() const { return MenuButton; }
	FText GetTitle() const;
	FText GetBody() const;

protected:
	virtual void NativeOnInitialized() override;
	virtual FReply NativeOnKeyDown(const FGeometry& Geometry, const FKeyEvent& KeyEvent) override;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> TitleText;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> BodyText;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UButton> ResumeButton;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UButton> RestartButton;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UButton> SavesButton;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UButton> SettingsButton;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UButton> MenuButton;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UButton> QuitButton;

private:
	UFUNCTION()
	void HandleResume();

	UFUNCTION()
	void HandleRestart();

	UFUNCTION()
	void HandleSaves();

	UFUNCTION()
	void HandleSettings();

	UFUNCTION()
	void HandleMenu();

	UFUNCTION()
	void HandleQuit();

	bool bCanResume = false;
};
