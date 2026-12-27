#pragma once

#include "Puzzles/CodePad.h"
#include "MissileConsole.generated.h"

class UAudioComponent;
class UBoxComponent;
class UItemDefinition;

/** Редът на ракетите, без зависимост от свят. Числата са от docs/GDD.md. */
struct NEREY_API FLaunchRule
{
	static constexpr int32 MissileCount = 4;

	/** Редът на изстрелване, както е на екрана. */
	static constexpr int32 LaunchOrder[MissileCount] = { 3, 1, 4, 2 };

	/** Спират се в обратен ред: 2, 4, 1, 3. Непълен ред не е верен. */
	static bool IsRightOrder(const TArray<int32>& Missiles);

	/** „3 – 1 – 4 – 2“. */
	static FString GetLaunchText();
};

/** Какво се е случило с двата ключа. */
enum class ELaunchEvent : uint8
{
	None,
	/** И двата са завъртени достатъчно дълго. */
	Unlocked,
	/** Времето за работа изтече. */
	Locked
};

/** Двата ключа и времето за работа, без зависимост от свят. */
struct NEREY_API FLaunchLock
{
	static constexpr float HoldTime = 3.f;
	static constexpr float OpenTime = 60.f;

	/** Откога двата ключа са завъртени едновременно. */
	float Held = 0.f;
	/** Колко още работи пултът. 0: заключен е. */
	float Left = 0.f;

	bool IsOpen() const { return Left > 0.f; }

	/** bPaused: играчът работи с превключвателите и времето не тече. */
	ELaunchEvent Advance(bool bBothTurned, bool bPaused, float DeltaTime);
};

/** С какво играчът се опитва да закрепи ключ 1. */
UENUM()
enum class EKeyHolder : uint8 { None, Strap, Screwdriver, Spring };

/**
 * Загадка 6: ракетният пулт. Двата ключа се държат едновременно, но са на 4 метра един от друг.
 * Ключ 1 се закрепва с пружина, после идват кодът и четирите превключвателя.
 */
UCLASS()
class NEREY_API AMissileConsole : public ACodePad
{
	GENERATED_BODY()

public:
	static constexpr int32 LockCount = 2;

	AMissileConsole();

	virtual void Tick(float DeltaTime) override;
	virtual FText GetInteractionPrompt(const ANereyCharacter& Player, const UPrimitiveComponent* Part) const override;
	virtual void Interact(ANereyCharacter& Player, UPrimitiveComponent* Part) override;

	/** Играчът посяга: превключвателят се мести, щом ръката го хване. Още натискания се помнят. */
	void ReachFor(ANereyCharacter& Player, int32 Missile);
	/** Ръката още мести превключвател. */
	bool IsHandBusy() const { return !SwitchQueue.IsEmpty(); }

	/** Мести превключвателя на ракета от 1 до 4 веднага, без ръка. false: пултът не приема. */
	bool FlipSwitch(int32 Missile);

	bool HasPower() const { return bPower; }
	bool HasKey(int32 Lock) const { return Keys[Lock].bIn; }
	/** Ключът е завъртян докрай. */
	bool IsTurned(int32 Lock) const { return Keys[Lock].Turn >= 1.f; }
	EKeyHolder GetHolder() const { return Holder; }
	/** Около какво се върти ключът. */
	USceneComponent* GetKeyPivot(int32 Lock) const { return KeyPivots[Lock]; }
	USceneComponent* GetSwitchPivot(int32 Missile) const { return SwitchPivots[Missile - 1]; }
	/** Краят на пружината, докато ръката я носи. */
	USceneComponent* GetHook() const { return Hook; }
	/** Двете секунди тишина след отмяната. */
	bool IsSilent() const;
	const FLaunchLock& GetLaunchLock() const { return LaunchLock; }
	/** Кодът е приет. Остава приет и ако времето изтече. */
	bool IsCodeAccepted() const { return IsAccepted(); }
	bool IsSwitchUp(int32 Missile) const { return Order.Contains(Missile); }
	const TArray<int32>& GetOrder() const { return Order; }
	const UItemDefinition* GetKeyItem(int32 Lock) const { return KeyItems.IsValidIndex(Lock) ? KeyItems[Lock].Get() : nullptr; }

	UPrimitiveComponent* GetLockPart(int32 Lock) const;
	UPrimitiveComponent* GetSwitchPart(int32 Missile) const;
	/** Текстът на големия екран с ракетите. */
	FText GetStatusText() const;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;
	virtual void HandleRestored() override;
	virtual FText GetDisplayText() const override;
	virtual bool CanType() const override { return bPower && LaunchLock.IsOpen(); }
	/** Верният код само позволява превключвателите: загадката свършва с тях. */
	virtual void HandleChecked(bool bRight) override {}

	/** Ключ 1 и ключ 2. */
	UPROPERTY(EditAnywhere, Category = "Puzzle")
	TArray<TObjectPtr<UItemDefinition>> KeyItems;

	/** Пултът има ток, когато историята стигне дотук. */
	UPROPERTY(EditAnywhere, Category = "Puzzle")
	int32 PoweredAfterPuzzle = 5;

	/** Толкова секунди след отмяната не се чува нищо. */
	UPROPERTY(EditAnywhere, Category = "Sound")
	float SilenceDuration = 2.f;

	UPROPERTY(EditDefaultsOnly, Category = "Sound")
	TObjectPtr<USoundBase> KeyInSound;

	UPROPERTY(EditDefaultsOnly, Category = "Sound")
	TObjectPtr<USoundBase> KeyTurnSound;

	/** Пуснатият ключ се връща. */
	UPROPERTY(EditDefaultsOnly, Category = "Sound")
	TObjectPtr<USoundBase> KeyBackSound;

	UPROPERTY(EditDefaultsOnly, Category = "Sound")
	TObjectPtr<USoundBase> GuardSound;

	UPROPERTY(EditDefaultsOnly, Category = "Sound")
	TObjectPtr<USoundBase> SwitchSound;

	UPROPERTY(EditDefaultsOnly, Category = "Sound")
	TObjectPtr<USoundBase> StrapSound;

	UPROPERTY(EditDefaultsOnly, Category = "Sound")
	TObjectPtr<USoundBase> ScrewdriverSound;

	UPROPERTY(EditDefaultsOnly, Category = "Sound")
	TObjectPtr<USoundBase> SpringSound;

	UPROPERTY(EditDefaultsOnly, Category = "Sound")
	TObjectPtr<USoundBase> CancelSound;

	UPROPERTY(VisibleAnywhere, Category = "Parts")
	TObjectPtr<UStaticMeshComponent> Body;

	/** Невидимите зони на двете ключалки. */
	UPROPERTY(VisibleAnywhere, Category = "Parts")
	TArray<TObjectPtr<UBoxComponent>> LockGrips;

	UPROPERTY(VisibleAnywhere, Category = "Parts")
	TArray<TObjectPtr<USceneComponent>> KeyPivots;

	/** Червената дръжка на ключалката. Върти се заедно с ключа. */
	UPROPERTY(VisibleAnywhere, Category = "Parts")
	TArray<TObjectPtr<UStaticMeshComponent>> Handles;

	UPROPERTY(VisibleAnywhere, Category = "Parts")
	TArray<TObjectPtr<UStaticMeshComponent>> KeyParts;

	UPROPERTY(VisibleAnywhere, Category = "Parts")
	TArray<TObjectPtr<UStaticMeshComponent>> LockLamps;

	/** Невидимите зони на превключвателите: по-големи са от самите тях. */
	UPROPERTY(VisibleAnywhere, Category = "Parts")
	TArray<TObjectPtr<UBoxComponent>> SwitchGrips;

	UPROPERTY(VisibleAnywhere, Category = "Parts")
	TArray<TObjectPtr<USceneComponent>> SwitchPivots;

	UPROPERTY(VisibleAnywhere, Category = "Parts")
	TArray<TObjectPtr<UStaticMeshComponent>> Switches;

	/** Предпазните капачета. Нулата им е пантата. */
	UPROPERTY(VisibleAnywhere, Category = "Parts")
	TArray<TObjectPtr<UStaticMeshComponent>> Guards;

	UPROPERTY(VisibleAnywhere, Category = "Parts")
	TArray<TObjectPtr<UStaticMeshComponent>> SwitchLamps;

	/** Каиш, отвертка и пружина между парапета и ключ 1. Вижда се само едното. */
	UPROPERTY(VisibleAnywhere, Category = "Parts")
	TArray<TObjectPtr<UStaticMeshComponent>> HolderParts;

	/** Свободният край на пружината. Него държи ръката. */
	UPROPERTY(VisibleAnywhere, Category = "Parts")
	TObjectPtr<USceneComponent> Hook;

	UPROPERTY(VisibleAnywhere, Category = "Parts")
	TObjectPtr<ULabelComponent> StatusScreen;

	/** Тиха, докато пултът е заключен, и гласна, докато работи. Спира при отмяната. */
	UPROPERTY(VisibleAnywhere, Category = "Sound")
	TObjectPtr<UAudioComponent> Alarm;

private:
	/** Как се закрепва ключ 1: ръката носи края до дръжката, завърта ключа и пуска. */
	enum class EHolderStage : uint8 { Carry, Turn, Hold };

	struct FKeyState
	{
		bool bIn = false;
		/** 0: прав, 1: завъртян докрай. */
		float Turn = 0.f;
		bool bWanted = false;
	};

	/** Който ползва пулта, иначе играчът. */
	ANereyCharacter* GetHero() const;
	void HandleProgress(int32 Progress);
	void UpdateKeys(float DeltaTime);
	void UpdateHolder(float DeltaTime);
	/** Слага каиша, отвертката или пружината между парапета и ключа. */
	void PlaceHolder();
	void UpdateSwitches(float DeltaTime);
	void UpdateSound(float DeltaTime);
	void UpdateLook();
	void StartHolder(ANereyCharacter& Player, UItemDefinition& Item, EKeyHolder Kind);
	void Finish();
	bool CanFlip(int32 Missile) const;
	/** Ръката е стиснала дръжката или вече е чакала достатъчно. */
	bool IsHandReady(const USceneComponent* Handle, float Waited) const;
	void ReleaseHand();
	static EKeyHolder GetHolderKind(const UItemDefinition* Item);

	UPROPERTY(Transient)
	TArray<TObjectPtr<UMaterialInstanceDynamic>> LockLampMaterials;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UMaterialInstanceDynamic>> SwitchLampMaterials;

	/** Предметът, който в момента държи ключ 1. Грешният се връща в инвентара. */
	UPROPERTY(Transient)
	TObjectPtr<UItemDefinition> HolderItem;

	TWeakObjectPtr<ANereyCharacter> Operator;
	/** Ключът, който играчът държи с E. */
	int32 HandLock = INDEX_NONE;
	FKeyState Keys[LockCount];
	EKeyHolder Holder = EKeyHolder::None;
	EHolderStage HolderStage = EHolderStage::Hold;
	/** Секунди от началото на стъпката. */
	float HolderTime = 0.f;
	/** 0: краят е още при парапета, 1: закачен е за ключа. */
	float HookShare = 1.f;
	/** Колко се е изплъзнал или паднал предметът. */
	float Slip = 0.f;
	float HandTime = 0.f;
	TArray<int32> SwitchQueue;
	float SwitchTime = 0.f;
	/** Къде са превключвателите и капачетата в момента, от 0 до 1. */
	float SwitchShown[FLaunchRule::MissileCount] = {};
	float GuardShown[FLaunchRule::MissileCount] = {};
	float AlarmVolume = 0.f;
	float SilenceTime = 0.f;
	FTimerHandle MessageTimer;
	FLaunchLock LaunchLock;
	/** Преместените превключватели, в реда на натискане. */
	TArray<int32> Order;
	/** Секунди от последното пипане на превключвател. */
	float SwitchIdle = 1000.f;
	bool bPower = false;
	/** След загадка 7 ракетите вече не са на борда. */
	bool bEmpty = false;
};
