#pragma once

#include "GameFramework/Actor.h"
#include "Core/Saveable.h"
#include "Interaction/Interactable.h"
#include "Puzzles/PuzzleBase.h"
#include "HingedDoor.generated.h"

class UItemDefinition;
class USoundBase;
class UStaticMeshComponent;

/** Врата на панти, капак или чекмедже. Заключената се отваря от загадка или с предмет (карта), отключената с E (например шкаф). */
UCLASS()
class NEREY_API AHingedDoor : public AActor, public IInteractable, public IPuzzleReceiver, public ISaveable
{
	GENERATED_BODY()

public:
	AHingedDoor();

	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;
	virtual FText GetInteractionPrompt(const ANereyCharacter& Player, const UPrimitiveComponent* Part) const override;
	virtual void Interact(ANereyCharacter& Player, UPrimitiveComponent* Part) override;
	virtual void OnPuzzleResult(EPuzzleResult Result) override;
	virtual void OnPuzzleRestored() override;
	virtual void SaveState(FActorRecord& Record) const override;
	virtual void LoadState(const FActorRecord& Record) override;

	bool IsLocked() const { return bLocked; }
	const UItemDefinition* GetRequiredItem() const { return RequiredItem; }
	bool IsOpen() const { return bOpen; }
	int32 GetOpensAfterPuzzle() const { return OpensAfterPuzzle; }
	UStaticMeshComponent* GetLeaf() const { return Leaf; }
	bool IsFullyOpen() const { return OpenAlpha >= 1.f; }
	bool IsFullyClosed() const { return OpenAlpha <= 0.f; }

protected:
	UPROPERTY(EditAnywhere, Category = "Door")
	bool bLocked = false;

	UPROPERTY(EditAnywhere, Category = "Door")
	FText LockedText;

	/** Предмет, който отключва вратата. Остава в инвентара. Празно: отключва я само загадка. */
	UPROPERTY(EditAnywhere, Category = "Door")
	TObjectPtr<UItemDefinition> RequiredItem;

	/** Отключва се, когато историята стигне дотук (решени са загадките от 1 до това число). 0: не зависи от историята. */
	UPROPERTY(EditAnywhere, Category = "Door")
	int32 OpensAfterPuzzle = 0;

	UPROPERTY(EditAnywhere, Category = "Door")
	float OpenAngle = 100.f;

	UPROPERTY(EditAnywhere, Category = "Door")
	float OpenDuration = 0.8f;

	/** Не е нула: чекмедже, което се плъзга толкова вместо да се върти. */
	UPROPERTY(EditAnywhere, Category = "Door")
	FVector SlideOffset = FVector::ZeroVector;

	/** Капак: отваря се нагоре вместо настрани. */
	UPROPERTY(EditAnywhere, Category = "Door")
	bool bLid = false;

	/** Тези се затварят, преди тази да мръдне, защото са на пътя ѝ. */
	UPROPERTY(EditInstanceOnly, Category = "Door")
	TArray<TObjectPtr<AHingedDoor>> CloseFirst;

	/** Отворена още в началото. */
	UPROPERTY(EditAnywhere, Category = "Door")
	bool bStartOpen = false;

	/** Вратичките на мебелите не спират играча, за да не го заклещят. */
	UPROPERTY(EditAnywhere, Category = "Door")
	bool bBlocksPlayer = true;

	/** Пауза между решаването на загадката и отварянето. */
	UPROPERTY(EditAnywhere, Category = "Door")
	float UnlockDelay = 1.6f;

	UPROPERTY(EditAnywhere, Category = "Door")
	TObjectPtr<USoundBase> OpenSound;

	/** Празно: същият звук като при отваряне. */
	UPROPERTY(EditAnywhere, Category = "Door")
	TObjectPtr<USoundBase> CloseSound;

	/** Пантата е в центъра на актьора. Крилото се мести спрямо нея. */
	UPROPERTY(VisibleAnywhere, Category = "Door")
	TObjectPtr<USceneComponent> Hinge;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Door")
	TObjectPtr<UStaticMeshComponent> Leaf;

private:
	bool CanUnlock(const ANereyCharacter& Player) const;
	void SetOpen(bool bNewOpen);
	/** Веднага, без звук и движение. */
	void PlaceOpen(bool bNewOpen);
	void ApplyOpen();
	void HandleProgress(int32 Progress);

	/** Крилото е върху играча. Тогава чака, за да не го затисне. */
	bool TouchesPlayer() const;

	/** Колко още чака другите да се затворят. */
	float Wait = 0.f;

	bool bOpen = false;
	float OpenAlpha = 0.f;
	FTimerHandle UnlockTimer;
};
