#pragma once

#include "Blueprint/UserWidget.h"
#include "Components/SceneComponent.h"
#include "Player/HandSway.h"
#include "WristWatchComponent.generated.h"

class UArmRigComponent;
class UPointLightComponent;
class USkeletalMesh;
class UStaticMesh;
class UStaticMeshComponent;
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

	/** Часовникът показва това време вместо таймера на играта: капсулата вече е далеч, а „Нерей“ още отброява. */
	void SetOwnTime(const TOptional<double>& Seconds) { OwnTime = Seconds; }
	/** Времето на екрана. */
	FText GetShownTime() const;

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

	/** Посяга към дръжка и я стиска. Offset е средата ѝ спрямо Handle, а оста ѝ е Y на Handle. Повторно викане за същата дръжка не прави нищо. */
	void Grab(USceneComponent* Handle, const FVector& Offset);
	void Release() { GripHandle.Reset(); }
	/** Пръстите са стиснали точно тази дръжка. */
	bool IsHolding(const USceneComponent* Handle) const { return Handle && GripHandle == Handle && GripAlpha >= 1.f; }
	/** 0: ръката не се вижда, 1: стиска. */
	float GetGrip() const { return GripAlpha; }
	/** Тръгнала е към дръжка, дори още да чака дясната ръка да се дръпне. */
	bool IsReaching() const { return GripHandle.IsValid(); }
	/** Дясната ръка е пред очите с предмет: тази чака, за да не минат една през друга. */
	void SetOtherHandUp(bool bUp) { bOtherHandUp = bUp; }
	/** Точка по протегнатата ръка в координатите на нивото. Along са сантиметри от дръжката към рамото. */
	FVector GetReachPoint(float Along) const;

	/** Последните 10 минути: екранът свети червено. */
	bool IsUrgent() const;

	UWatchWidget* GetScreenWidget() const;

	/** Същите модели ползва и дясната ръка, обърнати огледално. */
	const TArray<TObjectPtr<UStaticMesh>>& GetGripHands() const { return GripHands; }
	UStaticMesh* GetGripSleeve() const { return GripSleeve; }
	UStaticMesh* GetPointHand() const { return PointHand; }

	/** Новата ръка с ръкавица и кости. Същият модел, обърнат огледално, е и дясната. */
	USkeletalMesh* GetGloveMesh() const { return GloveMesh; }
	UArmRigComponent* GetGlove() const { return Glove; }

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
	FVector RaisedLocation = FVector(34.5, -5.0, -0.6);

	UPROPERTY(EditDefaultsOnly, Category = "Watch")
	FVector LoweredLocation = FVector(19.0, -21.0, -33.0);

	UPROPERTY(EditDefaultsOnly, Category = "Watch")
	float GlowIntensity = 0.010f;

	/** Мекият отблясък от екрана върху ръкавицата и ръкава: колкото да личи формата им на червена светлина. */
	UPROPERTY(EditDefaultsOnly, Category = "Watch")
	float GloveGlowIntensity = 0.036f;

	/** Естествен наклон на ръката пред очите. */
	UPROPERTY(EditDefaultsOnly, Category = "Watch")
	FRotator RaisedRotation = FRotator(3.0, -11.0, -9.0);

	/**
	 * Ръката е смалена и приближена към окото със същото число: на екрана изглежда еднакво,
	 * но цялата се побира пред играча и не може да мине през стена.
	 */
	UPROPERTY(EditDefaultsOnly, Category = "Watch")
	float ViewShare = 0.62f;

	/** Ръката с ръкавица, която показва часовника. */
	UPROPERTY(EditDefaultsOnly, Category = "Watch")
	TObjectPtr<USkeletalMesh> GloveMesh;

	/** Същият часовник с каишка по мярката на новата китка. */
	UPROPERTY(EditDefaultsOnly, Category = "Watch")
	TObjectPtr<UStaticMesh> GloveWatch;

	/** Старата ръка и часовникът ѝ. Виждат се само при лостовете, докато и те минат към новата. */
	UPROPERTY(EditDefaultsOnly, Category = "Watch")
	TArray<TObjectPtr<UStaticMesh>> Parts;

	/** Същата ръка за хващане: положенията на пръстите от протегната до стисната. Правят се от make_arm.py --grip. */
	UPROPERTY(EditDefaultsOnly, Category = "Grip")
	TArray<TObjectPtr<UStaticMesh>> GripHands;

	/** Същият ръкав, но по-дълъг. */
	UPROPERTY(EditDefaultsOnly, Category = "Grip")
	TObjectPtr<UStaticMesh> GripSleeve;

	/** Протегнат показалец за копчетата. */
	UPROPERTY(EditDefaultsOnly, Category = "Grip")
	TObjectPtr<UStaticMesh> PointHand;

private:
	/** Едно парче от ръката. bLit: огрява го екранът на часовника. */
	UStaticMeshComponent* MakePart(UStaticMesh* Mesh, bool bLit);
	void UpdateGrip(float DeltaTime);

	UPROPERTY(Transient)
	TObjectPtr<UArmRigComponent> Glove;

	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> GloveWatchPart;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UStaticMeshComponent>> OldParts;

	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> ArmPart;

	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> GripHandPart;

	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> GripSleevePart;

	TWeakObjectPtr<USceneComponent> GripHandle;
	/** Последното място на дръжката: оттам ръката се прибира. */
	FVector GripPlace = FVector::ZeroVector;
	FVector GripAxis = FVector::RightVector;
	FVector GripOffset = FVector::ZeroVector;
	float GripAlpha = 0.f;

	UPROPERTY(Transient)
	TObjectPtr<UWidgetComponent> Screen;

	UPROPERTY(Transient)
	TObjectPtr<UPointLightComponent> Glow;

	UPROPERTY(Transient)
	TObjectPtr<UPointLightComponent> CaseGlow;

	UPROPERTY(Transient)
	TObjectPtr<UPointLightComponent> GloveGlow;

	UPointLightComponent* MakeGlow(float Intensity);
	void UpdatePose(float DeltaTime);

	FHandSway Sway;
	bool bOtherHandUp = false;

	void SetPartsVisible(bool bShow);

	FText Message;
	FString RememberedCode;
	TOptional<double> OwnTime;
	float RaiseAlpha = 0.f;
	float AutoLowerTime = 0.f;
	bool bRaised = false;
	bool bHint = false;
};
