#pragma once

#include "UObject/Interface.h"
#include "Saveable.generated.h"

struct FActorRecord;

UINTERFACE(MinimalAPI, meta = (CannotImplementInterfaceInBlueprint))
class USaveable : public UInterface
{
	GENERATED_BODY()
};

/** Актьор, чието състояние влиза в записа. Решените загадки се възстановяват отделно (APuzzleBase::RestoreSolved). */
class NEREY_API ISaveable
{
	GENERATED_BODY()

public:
	virtual void SaveState(FActorRecord& Record) const = 0;
	virtual void LoadState(const FActorRecord& Record) = 0;
};
