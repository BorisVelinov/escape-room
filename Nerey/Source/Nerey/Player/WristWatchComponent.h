#pragma once

#include "Blueprint/UserWidget.h"
#include "Components/SceneComponent.h"
#include "WristWatchComponent.generated.h"

class UMaterialInterface;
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

	bool IsRaised() const { return bRaised; }

protected:
	virtual void BeginPlay() override;

	UPROPERTY(EditDefaultsOnly, Category = "Watch")
	TSubclassOf<UWatchWidget> ScreenClass;

	UPROPERTY(EditDefaultsOnly, Category = "Watch")
	float MessageDuration = 8.f;

	/** Спрямо камерата. */
	UPROPERTY(EditDefaultsOnly, Category = "Watch")
	FVector RaisedLocation = FVector(30.0, -5.0, -6.0);

	UPROPERTY(EditDefaultsOnly, Category = "Watch")
	FVector LoweredLocation = FVector(24.0, -14.0, -38.0);

	UPROPERTY(EditDefaultsOnly, Category = "Watch")
	TObjectPtr<UStaticMesh> ForearmMesh;

	UPROPERTY(EditDefaultsOnly, Category = "Watch")
	TObjectPtr<UMaterialInterface> ForearmMaterial;

	UPROPERTY(EditDefaultsOnly, Category = "Watch")
	TObjectPtr<UStaticMesh> CasingMesh;

	UPROPERTY(EditDefaultsOnly, Category = "Watch")
	TObjectPtr<UMaterialInterface> CasingMaterial;

private:
	void AddMesh(UStaticMesh* Mesh, UMaterialInterface* Material, const FTransform& Placement);

	UPROPERTY(Transient)
	TObjectPtr<UWidgetComponent> Screen;

	void SetPartsVisible(bool bShow);

	FText Message;
	float RaiseAlpha = 0.f;
	float AutoLowerTime = 0.f;
	bool bRaised = false;
};
