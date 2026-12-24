#pragma once

#include "GameFramework/Actor.h"
#include "Interaction/Interactable.h"
#include "Puzzles/PuzzleBase.h"
#include "HingedDoor.generated.h"

class UItemDefinition;
class USoundBase;
class UStaticMeshComponent;

/** Врата на панти. Заключената се отваря от загадка или с предмет (карта), отключената с E (например шкаф). */
UCLASS()
class NEREY_API AHingedDoor : public AActor, public IInteractable, public IPuzzleReceiver
{
	GENERATED_BODY()

public:
	AHingedDoor();

	virtual void Tick(float DeltaTime) override;
	virtual FText GetInteractionPrompt(const ANereyCharacter& Player, const UPrimitiveComponent* Part) const override;
	virtual void Interact(ANereyCharacter& Player, UPrimitiveComponent* Part) override;
	virtual void OnPuzzleResult(EPuzzleResult Result) override;

	bool IsLocked() const { return bLocked; }
	const UItemDefinition* GetRequiredItem() const { return RequiredItem; }
	bool IsFullyOpen() const { return OpenAlpha >= 1.f; }

protected:
	UPROPERTY(EditAnywhere, Category = "Door")
	bool bLocked = false;

	UPROPERTY(EditAnywhere, Category = "Door")
	FText LockedText;

	/** Предмет, който отключва вратата. Остава в инвентара. Празно: отключва я само загадка. */
	UPROPERTY(EditAnywhere, Category = "Door")
	TObjectPtr<UItemDefinition> RequiredItem;

	UPROPERTY(EditAnywhere, Category = "Door")
	float OpenAngle = 100.f;

	UPROPERTY(EditAnywhere, Category = "Door")
	float OpenDuration = 0.8f;

	/** Пауза между решаването на загадката и отварянето. */
	UPROPERTY(EditAnywhere, Category = "Door")
	float UnlockDelay = 1.6f;

	UPROPERTY(EditAnywhere, Category = "Door")
	TObjectPtr<USoundBase> OpenSound;

	/** Пантата е в центъра на актьора. Крилото се мести спрямо нея. */
	UPROPERTY(VisibleAnywhere, Category = "Door")
	TObjectPtr<USceneComponent> Hinge;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Door")
	TObjectPtr<UStaticMeshComponent> Leaf;

private:
	bool CanUnlock(const ANereyCharacter& Player) const;
	void SetOpen(bool bNewOpen);

	bool bOpen = false;
	float OpenAlpha = 0.f;
	FTimerHandle UnlockTimer;
};
