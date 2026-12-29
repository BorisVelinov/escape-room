#pragma once

#include "GameFramework/Actor.h"
#include "Interaction/Interactable.h"
#include "Puzzles/EvacPlan.h"
#include "PlanTable.generated.h"

class UItemDefinition;
class ULabelComponent;
class UPointLightComponent;
class USoundBase;
class UStaticMeshComponent;

/**
 * Светещото табло на площадката в кулата: на него двата прозрачни листа се наслагват.
 * Първият лежи неподвижно, вторият се върти на 90 градуса и се обръща. Съвпаднат ли, таблото ги задържа.
 * Гледа по +X, нулата е в средата му.
 */
UCLASS()
class NEREY_API APlanTable : public AActor, public IInteractable
{
	GENERATED_BODY()

public:
	APlanTable();

	virtual void Tick(float DeltaTime) override;
	virtual FText GetInteractionPrompt(const ANereyCharacter& Player, const UPrimitiveComponent* Part) const override;
	virtual void Interact(ANereyCharacter& Player, UPrimitiveComponent* Part) override;

	bool HasSheet(int32 Index) const { return bSheets[Index]; }
	bool HasBoth() const { return bSheets[0] && bSheets[1]; }
	bool IsMatched() const { return bMatched; }
	const FPlanTurn& GetTurn() const { return Turn; }
	/** false: липсва лист или вече съвпадат. */
	bool TurnSheet();
	bool FlipSheet();
	UItemDefinition* GetSheetItem(int32 Index) const { return Index == 0 ? FirstItem : SecondItem; }

	UPrimitiveComponent* GetBoardPart() const;
	UPrimitiveComponent* GetTurnPart() const { return TurnButton; }
	UPrimitiveComponent* GetFlipPart() const { return FlipButton; }

protected:
	virtual void BeginPlay() override;

	UPROPERTY(EditDefaultsOnly, Category = "Puzzle")
	TObjectPtr<UItemDefinition> FirstItem;

	UPROPERTY(EditDefaultsOnly, Category = "Puzzle")
	TObjectPtr<UItemDefinition> SecondItem;

	UPROPERTY(EditDefaultsOnly, Category = "Sound")
	TObjectPtr<USoundBase> SheetSound;

	UPROPERTY(EditDefaultsOnly, Category = "Sound")
	TObjectPtr<USoundBase> MatchSound;

	UPROPERTY(VisibleAnywhere, Category = "Parts")
	TObjectPtr<UStaticMeshComponent> Board;

	UPROPERTY(VisibleAnywhere, Category = "Parts")
	TObjectPtr<UStaticMeshComponent> Light;

	/** Средата на втория лист: около нея се върти. */
	UPROPERTY(VisibleAnywhere, Category = "Parts")
	TObjectPtr<USceneComponent> SheetPivot;

	UPROPERTY(VisibleAnywhere, Category = "Parts")
	TArray<TObjectPtr<UStaticMeshComponent>> Sheets;

	UPROPERTY(VisibleAnywhere, Category = "Parts")
	TObjectPtr<UStaticMeshComponent> TurnButton;

	UPROPERTY(VisibleAnywhere, Category = "Parts")
	TObjectPtr<UStaticMeshComponent> FlipButton;

	UPROPERTY(VisibleAnywhere, Category = "Parts")
	TArray<TObjectPtr<ULabelComponent>> Plates;

	UPROPERTY(VisibleAnywhere, Category = "Parts")
	TObjectPtr<UPointLightComponent> Glow;

private:
	void CheckMatch(ANereyCharacter* Player);
	FQuat GetPose() const;
	void UpdateLook(float DeltaTime);

	FPlanTurn Turn;
	bool bSheets[2] = { false, false };
	bool bMatched = false;
	/** Показаното положение: движи се плавно към истинското. */
	FQuat ShownPose = FQuat::Identity;
};
