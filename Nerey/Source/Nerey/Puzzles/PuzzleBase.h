#pragma once

#include "GameFramework/Actor.h"
#include "Interaction/Interactable.h"
#include "UObject/Interface.h"
#include "PuzzleBase.generated.h"

/** Какво излиза от един опит на играча. */
UENUM(BlueprintType)
enum class EPuzzleResult : uint8
{
	TooLow,
	TooHigh,
	Solved,
	/** Грешен код: няма посока като при бушоните. */
	Wrong
};

UINTERFACE(MinimalAPI, meta = (CannotImplementInterfaceInBlueprint))
class UPuzzleReceiver : public UInterface
{
	GENERATED_BODY()
};

/** Лампа, врата или друго, което реагира на загадка. */
class NEREY_API IPuzzleReceiver
{
	GENERATED_BODY()

public:
	virtual void OnPuzzleResult(EPuzzleResult Result) = 0;

	/** Играта е заредена от запис и загадката вече е решена: направо крайното състояние, без звук и чакане. */
	virtual void OnPuzzleRestored() = 0;
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FPuzzleResultSignature, EPuzzleResult, Result);

/** Обща основа на всички загадки: помни дали е решена и предава резултата нататък. */
UCLASS(Abstract)
class NEREY_API APuzzleBase : public AActor, public IInteractable
{
	GENERATED_BODY()

public:
	virtual FText GetInteractionPrompt(const ANereyCharacter& Player, const UPrimitiveComponent* Part) const override
		PURE_VIRTUAL(APuzzleBase::GetInteractionPrompt, return FText::GetEmpty(););
	virtual void Interact(ANereyCharacter& Player, UPrimitiveComponent* Part) override
		PURE_VIRTUAL(APuzzleBase::Interact, );

	UPROPERTY(BlueprintAssignable, Category = "Puzzle")
	FPuzzleResultSignature OnResult;

	UFUNCTION(BlueprintPure, Category = "Puzzle")
	bool IsSolved() const { return bSolved; }

	void AddReceiver(AActor* Receiver) { Receivers.Add(Receiver); }

	int32 GetPuzzleNumber() const { return PuzzleNumber; }

	/** От запис: загадката е решена още преди да се отвори нивото. */
	void RestoreSolved();

protected:
	/** След решена загадка следващи резултати не се приемат. */
	void ReportResult(EPuzzleResult Result);

	/** Показва самата загадка като решена. */
	virtual void HandleRestored() {}

	/** Коя поред е в историята, от 1 до 9. 0: не движи историята. */
	UPROPERTY(EditDefaultsOnly, Category = "Puzzle")
	int32 PuzzleNumber = 0;

	/** Актьорите в нивото, които реагират на тази загадка. */
	UPROPERTY(EditInstanceOnly, BlueprintReadOnly, Category = "Puzzle")
	TArray<TObjectPtr<AActor>> Receivers;

private:
	bool bSolved = false;
};
