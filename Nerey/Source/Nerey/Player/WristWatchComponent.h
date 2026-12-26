#pragma once

#include "Blueprint/UserWidget.h"
#include "Components/SceneComponent.h"
#include "WristWatchComponent.generated.h"

class UPointLightComponent;
class UStaticMesh;
class UTextBlock;
class UWidgetComponent;

/** Екранът на часовника. Самият Widget Blueprint е WBP_Watch. */
UCLASS(Abstract)
class NEREY_API UWatchWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	/** bUrgent: последните минути, всичко е червено. */
	void SetContent(const FText& Time, const FText& Message, bool bUrgent);

	/** true: и последният ред се побира на екрана. */
	bool DoesMessageFit() const;

protected:
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> TimeText;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> MessageText;

private:
	FText ShownMessage;
	bool bShownUrgent = false;
	bool bReady = false;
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
	float GetRaise() const;

	/** Последните 10 минути: екранът свети червено. */
	bool IsUrgent() const;

	UWatchWidget* GetScreenWidget() const;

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
	FVector RaisedLocation = FVector(30.5, -0.4, -0.2);

	UPROPERTY(EditDefaultsOnly, Category = "Watch")
	FVector LoweredLocation = FVector(19.0, -21.0, -33.0);

	UPROPERTY(EditDefaultsOnly, Category = "Watch")
	float GlowIntensity = 0.010f;

	/** Естествен наклон на ръката пред очите. */
	UPROPERTY(EditDefaultsOnly, Category = "Watch")
	FRotator RaisedRotation = FRotator(3.0, -5.0, -10.0);

	/**
	 * Ръката е смалена и приближена към окото със същото число: на екрана изглежда еднакво,
	 * но цялата се побира пред играча и не може да мине през стена.
	 */
	UPROPERTY(EditDefaultsOnly, Category = "Watch")
	float ViewShare = 0.72f;

	/** Ръката и корпусът на часовника. Нулата им е средата на екрана. */
	UPROPERTY(EditDefaultsOnly, Category = "Watch")
	TArray<TObjectPtr<UStaticMesh>> Parts;

private:
	UPROPERTY(Transient)
	TObjectPtr<UWidgetComponent> Screen;

	UPROPERTY(Transient)
	TObjectPtr<UPointLightComponent> Glow;

	UPROPERTY(Transient)
	TObjectPtr<UPointLightComponent> CaseGlow;

	UPointLightComponent* MakeGlow(float Intensity);
	void UpdatePose(float DeltaTime);

	/** Ръката леко изостава, когато погледът се обръща. */
	FVector2D Lag = FVector2D::ZeroVector;
	FRotator LastView = FRotator::ZeroRotator;
	float StepTime = 0.f;

	void SetPartsVisible(bool bShow);

	FText Message;
	FString RememberedCode;
	float RaiseAlpha = 0.f;
	float AutoLowerTime = 0.f;
	float SwayTime = 0.f;
	bool bRaised = false;
	bool bHint = false;
};
