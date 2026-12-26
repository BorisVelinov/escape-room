#pragma once

#include "Blueprint/UserWidget.h"
#include "Components/SceneComponent.h"
#include "WristWatchComponent.generated.h"

class UStaticMesh;
class UTextBlock;
class UWidgetComponent;

/** Екранът на часовника. Самият Widget Blueprint е WBP_Watch. */
UCLASS(Abstract)
class NEREY_API UWatchWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	void SetContent(const FText& Time, const FText& Message);

protected:
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> TimeText;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> MessageText;
};

/** Лявата ръка с часовника. Вдига се с Tab или сама, когато ЦЕРБЕР прати съобщение. */
UCLASS(ClassGroup = (Nerey))
class NEREY_API UWristWatchComponent : public USceneComponent
{
	GENERATED_BODY()

public:
	UWristWatchComponent();

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	void Toggle();

	/** Вдига ръката със съобщение и сама я сваля след малко. */
	void ShowMessage(const FText& NewMessage);

	/** Съобщението, което стои на екрана, без да се вдига ръката. */
	void SetMessage(const FText& NewMessage) { Message = NewMessage; }

	/** Вдига ръката с подсказка. Текстът е от UHintSubsystem. */
	void ShowHint();
	/** true: на екрана в момента е подсказка. */
	bool IsShowingHint() const { return bHint && bRaised; }

	/** Пише кода на екрана на мястото на старото съобщение. */
	void RememberCode(const FString& Code);
	const FString& GetRememberedCode() const { return RememberedCode; }

	/** Текстът под времето. */
	FText GetShownMessage() const;

	bool IsRaised() const { return bRaised; }

	/** 0: ръката е свалена, 1: часовникът е пред очите. */
	float GetRaise() const { return FMath::SmoothStep(0.f, 1.f, RaiseAlpha); }

protected:
	virtual void BeginPlay() override;

	UPROPERTY(EditDefaultsOnly, Category = "Watch")
	TSubclassOf<UWatchWidget> ScreenClass;

	UPROPERTY(EditDefaultsOnly, Category = "Watch")
	float MessageDuration = 8.f;

	/** Подсказката е по-дълга за четене. */
	UPROPERTY(EditDefaultsOnly, Category = "Watch")
	float HintDuration = 16.f;

	/** Спрямо камерата. */
	UPROPERTY(EditDefaultsOnly, Category = "Watch")
	FVector RaisedLocation = FVector(25.0, -3.6, -0.6);

	UPROPERTY(EditDefaultsOnly, Category = "Watch")
	FVector LoweredLocation = FVector(20.0, -17.0, -30.0);

	UPROPERTY(EditDefaultsOnly, Category = "Watch")
	float GlowIntensity = 0.004f;

	/** Естествен наклон на ръката пред очите. */
	UPROPERTY(EditDefaultsOnly, Category = "Watch")
	FRotator RaisedRotation = FRotator(3.0, -5.0, -7.0);

	/** Ръката и корпусът на часовника. Нулата им е средата на екрана. */
	UPROPERTY(EditDefaultsOnly, Category = "Watch")
	TArray<TObjectPtr<UStaticMesh>> Parts;

private:
	UPROPERTY(Transient)
	TObjectPtr<UWidgetComponent> Screen;

	void SetPartsVisible(bool bShow);

	FText Message;
	FString RememberedCode;
	float RaiseAlpha = 0.f;
	float AutoLowerTime = 0.f;
	float SwayTime = 0.f;
	bool bRaised = false;
	bool bHint = false;
};
