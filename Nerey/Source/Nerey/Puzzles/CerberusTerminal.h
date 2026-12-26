#pragma once

#include "Puzzles/CodePad.h"
#include "CerberusTerminal.generated.h"

/** Загадка 4: терминалът на ЦЕРБЕР. Приема кода от записа, отваря вратата към обходния проход и часовникът запомня кода. */
UCLASS()
class NEREY_API ACerberusTerminal : public ACodePad
{
	GENERATED_BODY()

public:
	ACerberusTerminal();

	virtual void Interact(ANereyCharacter& Player, UPrimitiveComponent* Part) override;

protected:
	virtual void HandleAccepted() override;
	virtual void HandleRestored() override;
	virtual FText GetDisplayText() const override;

	UPROPERTY(VisibleAnywhere, Category = "Parts")
	TObjectPtr<UStaticMeshComponent> Body;

private:
	/** Който е натиснал последното копче. */
	TWeakObjectPtr<ANereyCharacter> User;
};
