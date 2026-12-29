#pragma once

#include "GameFramework/Character.h"
#include "NereyCharacter.generated.h"

class UCameraComponent;
class UHeldItemComponent;
class UInputAction;
class UInputMappingContext;
class UInteractionComponent;
class UInventoryComponent;
class UOtherHandComponent;
class UItemDefinition;
class UNereySave;
class USoundBase;
class USpotLightComponent;
class UWristWatchComponent;
struct FInputActionValue;

/** Виктор: ходене, гледане, фенер, часовник и събуждане в началото. */
UCLASS()
class NEREY_API ANereyCharacter : public ACharacter
{
	GENERATED_BODY()

public:
	ANereyCharacter();

	virtual void Tick(float DeltaTime) override;
	virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;

	/** Предмет от стаята: фенерът отива в ръката, останалото в инвентара. */
	void ReceiveItem(UItemDefinition* Item);

	/** Всичко за героя, което влиза в записа. */
	void SaveTo(UNereySave& Save) const;
	/** Направо буден, на мястото от записа и с предметите си. */
	void RestoreFrom(const UNereySave& Save);

	/** Къса подсказка горе на екрана. */
	void ShowHint(const FText& Text, float Seconds);

	/** Тресе погледа и утихва за толкова секунди. */
	void Shake(float Seconds);
	bool IsShaking() const { return ShakeTime > 0.f; }

	/** Постоянна дребна вибрация, 0 до 1: двигателите според скоростта. */
	void SetRumble(float Power) { Rumble = Power; }
	float GetRumble() const { return Rumble; }

	UCameraComponent* GetCamera() const { return Camera; }
	UInventoryComponent* GetInventory() const { return Inventory; }
	UInteractionComponent* GetInteraction() const { return Interaction; }
	UWristWatchComponent* GetWatch() const { return Watch; }
	UHeldItemComponent* GetHeldItem() const { return HeldItem; }
	UOtherHandComponent* GetOtherHand() const { return OtherHand; }

	bool HasFlashlight() const { return bHasFlashlight; }
	bool IsFlashlightOn() const;
	bool IsAwake() const { return bAwake; }
	int32 GetStepCount() const { return StepCount; }

	/** 0: затворени очи, 1: отворени. */
	float GetEyeOpenness() const { return EyeOpenness; }
	void SetEyeOpenness(float Openness) { EyeOpenness = Openness; }

	/** Сцена на живо: играчът само гледа. Мерникът, предметите и клавишите за тях чакат. */
	void SetCinematic(bool bOn);
	bool IsCinematic() const { return bCinematic; }

	/** Къса подсказка на екрана, например за фенера. */
	const FText& GetHint() const { return Hint; }

	/** Какво се говори в момента. Празно: няма субтитри. */
	void SetSubtitle(const FText& Text) { Subtitle = Text; }
	const FText& GetSubtitle() const { return Subtitle; }

	/** Кратка бележка на мястото на субтитрите. Изчаква, докато някой говори. */
	void ShowNote(const FText& Text, float Seconds);
	const FText& GetNote() const { return Note; }
	/** Това, което се вижда долу на екрана. */
	const FText& GetShownSubtitle() const;

	/** true: играчът държи E натиснат. На пауза и при загубен фокус само по себе си става false. */
	bool IsUseHeld() const { return GFrameCounter <= UseFrame + 2; }
	/** Вика се на всеки кадър, докато E е натиснат. */
	void HoldUse() { UseFrame = GFrameCounter; }

	/** Часовникът записва кода, защото трябва и по-късно. */
	void RememberCode(const FString& Code);

protected:
	virtual void BeginPlay() override;

	/** Множител. Самият Unreal вече дава 0.07 градуса на стъпка на мишката (AxisConfig). */
	UPROPERTY(EditDefaultsOnly, Category = "Look")
	float MouseSensitivity = 1.f;

	/** Ъгъл на камерата в градуси: обикновено и когато гледа часовника. */
	UPROPERTY(EditDefaultsOnly, Category = "Look")
	float ViewAngle = 80.f;

	UPROPERTY(EditDefaultsOnly, Category = "Look")
	float WatchViewAngle = 54.f;

	/** Накъде надолу гледа героят, когато вдигне ръката. */
	UPROPERTY(EditDefaultsOnly, Category = "Look")
	float WatchGazePitch = -30.f;

	/** Най-силното тресене в градуси. */
	UPROPERTY(EditDefaultsOnly, Category = "Look")
	float ShakeAngle = 1.6f;

	/** Вибрацията на пълен ход, в градуси. */
	UPROPERTY(EditDefaultsOnly, Category = "Look")
	float RumbleAngle = 0.07f;

	/** Колко секунди трае събуждането. */
	UPROPERTY(EditDefaultsOnly, Category = "Wake Up")
	float WakeUpDuration = 9.f;

	UPROPERTY(EditDefaultsOnly, Category = "Items")
	FName FlashlightKind = TEXT("Flashlight");

	UPROPERTY(EditDefaultsOnly, Category = "Sound")
	TObjectPtr<USoundBase> FlashlightSound;

	UPROPERTY(EditDefaultsOnly, Category = "Sound")
	TArray<TObjectPtr<USoundBase>> StepSounds;

	/** Стъпки по мек под. Подът е актьор с етикет SoftFloor. */
	UPROPERTY(EditDefaultsOnly, Category = "Sound")
	TArray<TObjectPtr<USoundBase>> SoftStepSounds;

	/** Дължина на крачката в сантиметри. */
	UPROPERTY(EditDefaultsOnly, Category = "Sound")
	float StepLength = 78.f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Parts")
	TObjectPtr<UCameraComponent> Camera;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Parts")
	TObjectPtr<USpotLightComponent> Flashlight;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Parts")
	TObjectPtr<UWristWatchComponent> Watch;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Parts")
	TObjectPtr<UHeldItemComponent> HeldItem;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Parts")
	TObjectPtr<UOtherHandComponent> OtherHand;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Parts")
	TObjectPtr<UInteractionComponent> Interaction;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Parts")
	TObjectPtr<UInventoryComponent> Inventory;

private:
	void CreateInput();
	void Move(const FInputActionValue& Value);
	void Look(const FInputActionValue& Value);
	void ScrollInventory(const FInputActionValue& Value);
	void Interact();
	void ToggleFlashlight();
	void ToggleWatch();
	void ReadSelected();
	void Inspect();
	void HandleSelected();
	bool IsReading() const;

	void UpdateWakeUp(float DeltaTime);
	void FinishWakeUp();
	void UpdateSteps(float DeltaTime);
	void UpdateGaze();
	void UpdateHands();
	void UpdateNote(float DeltaTime);
	void UpdateShake(float DeltaTime);
	void UpdateSafePlace(float DeltaTime);
	void AskForHint();

	UPROPERTY(Transient)
	TObjectPtr<UInputMappingContext> InputMapping;

	UPROPERTY(Transient)
	TMap<FName, TObjectPtr<UInputAction>> InputActions;

	/** Къде е стоял на твърд под: сега и преди около секунда. */
	FVector SafePlaces[2] = { FVector::ZeroVector, FVector::ZeroVector };
	float SafeTime = 0.f;
	bool bHasSafePlace = false;

	uint64 UseFrame = 0;

	FText Hint;
	FText Subtitle;
	FText Note;
	float NoteTime = 0.f;
	FTimerHandle HintTimer;
	float WakeUpTime = 0.f;
	float ShakeTime = 0.f;
	float Rumble = 0.f;
	float RumbleTime = 0.f;
	float ShakeDuration = 1.f;
	float StepDistance = 0.f;
	int32 LastStep = INDEX_NONE;
	int32 StepCount = 0;
	float EyeOpenness = 0.f;
	bool bAwake = false;
	bool bHasFlashlight = false;
	bool bCinematic = false;
};
