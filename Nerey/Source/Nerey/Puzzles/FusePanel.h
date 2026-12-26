#pragma once

#include "Core/Saveable.h"
#include "Puzzles/PuzzleBase.h"
#include "FusePanel.generated.h"

class UItemDefinition;
class ULabelComponent;
class USparkComponent;
class UPointLightComponent;
class USoundBase;
class UStaticMeshComponent;

/** Правилото на таблото, без зависимост от свят: всички гнезда пълни и точен сбор. */
struct NEREY_API FFuseRule
{
	static EPuzzleResult Evaluate(TConstArrayView<int32> Fuses, int32 SlotCount, int32 RequiredLoad);
};

/** Загадка 1: ел. табло с три гнезда за бушони и главен лост. */
UCLASS()
class NEREY_API AFusePanel : public APuzzleBase, public ISaveable
{
	GENERATED_BODY()

public:
	static constexpr int32 SlotCount = 3;

	AFusePanel();

	virtual void Tick(float DeltaTime) override;
	virtual FText GetInteractionPrompt(const ANereyCharacter& Player, const UPrimitiveComponent* Part) const override;
	virtual void Interact(ANereyCharacter& Player, UPrimitiveComponent* Part) override;

	virtual void SaveState(FActorRecord& Record) const override;
	virtual void LoadState(const FActorRecord& Record) override;

	const TArray<TObjectPtr<UItemDefinition>>& GetFuses() const { return Fuses; }

	/** Слага бушон в празно гнездо. false: гнездото е заето или таблото е заключено. */
	bool InsertFuse(int32 Slot, UItemDefinition* Fuse);
	UItemDefinition* RemoveFuse(int32 Slot);

	/** Дърпа лоста. Резултатът идва, когато лостът стигне долу. */
	void PullLever();

	/** Проверява бушоните веднага. */
	EPuzzleResult Evaluate() const;

	UPrimitiveComponent* GetSlotPart(int32 Slot) const;
	UPrimitiveComponent* GetLeverPart() const;

protected:
	virtual void BeginPlay() override;
	virtual void HandleRestored() override;

	UPROPERTY(EditAnywhere, Category = "Puzzle")
	int32 RequiredLoad = 100;

	UPROPERTY(EditAnywhere, Category = "Puzzle")
	FName FuseKind = TEXT("Fuse");

	UPROPERTY(EditDefaultsOnly, Category = "Sound")
	TObjectPtr<USoundBase> FuseSound;

	UPROPERTY(EditDefaultsOnly, Category = "Sound")
	TObjectPtr<USoundBase> LeverSound;

	UPROPERTY(EditDefaultsOnly, Category = "Sound")
	TObjectPtr<USoundBase> SparkSound;

	/** Токът се връща. */
	UPROPERTY(EditDefaultsOnly, Category = "Sound")
	TObjectPtr<USoundBase> PowerSound;

	UPROPERTY(VisibleAnywhere, Category = "Parts")
	TObjectPtr<UStaticMeshComponent> Cabinet;

	UPROPERTY(VisibleAnywhere, Category = "Parts")
	TArray<TObjectPtr<UStaticMeshComponent>> Sockets;

	UPROPERTY(VisibleAnywhere, Category = "Parts")
	TArray<TObjectPtr<UStaticMeshComponent>> FuseMeshes;

	UPROPERTY(VisibleAnywhere, Category = "Parts")
	TArray<TObjectPtr<ULabelComponent>> FuseLabels;

	UPROPERTY(VisibleAnywhere, Category = "Parts")
	TObjectPtr<ULabelComponent> LoadSign;

	UPROPERTY(VisibleAnywhere, Category = "Parts")
	TObjectPtr<ULabelComponent> LeverSign;

	UPROPERTY(VisibleAnywhere, Category = "Parts")
	TObjectPtr<USceneComponent> LeverPivot;

	UPROPERTY(VisibleAnywhere, Category = "Parts")
	TObjectPtr<UStaticMeshComponent> Lever;

	UPROPERTY(VisibleAnywhere, Category = "Parts")
	TObjectPtr<USparkComponent> Sparks;

	UPROPERTY(VisibleAnywhere, Category = "Parts")
	TObjectPtr<UPointLightComponent> SparkLight;

private:
	void UpdateSlot(int32 Slot, bool bSilent = false);
	void FinishPull();
	bool IsLocked() const { return IsSolved() || LeverTime >= 0.f; }

	UPROPERTY()
	TArray<TObjectPtr<UItemDefinition>> Fuses;

	/** Секунди от дърпането. Отрицателно: лостът е в покой. */
	float LeverTime = -1.f;
	float SparkTime = -1.f;
	bool bPullReported = false;
};
