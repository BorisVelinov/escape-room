#pragma once

#include "UObject/Interface.h"
#include "Interactable.generated.h"

class ANereyCharacter;
class UPrimitiveComponent;

UINTERFACE(MinimalAPI, meta = (CannotImplementInterfaceInBlueprint))
class UInteractable : public UInterface
{
	GENERATED_BODY()
};

/** Всичко, което играчът може да ползва с E. */
class NEREY_API IInteractable
{
	GENERATED_BODY()

public:
	/** Текстът под мерника. Празен текст: тази част не се ползва. */
	virtual FText GetInteractionPrompt(const ANereyCharacter& Player, const UPrimitiveComponent* Part) const = 0;

	virtual void Interact(ANereyCharacter& Player, UPrimitiveComponent* Part) = 0;
};
