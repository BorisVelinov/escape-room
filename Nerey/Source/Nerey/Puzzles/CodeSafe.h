#pragma once

#include "Puzzles/CodePad.h"
#include "CodeSafe.generated.h"

/** Загадка 2: сейф с цифрова клавиатура на вратата. */
UCLASS()
class NEREY_API ACodeSafe : public ACodePad
{
	GENERATED_BODY()

public:
	ACodeSafe();

	virtual void Tick(float DeltaTime) override;

	bool IsFullyOpen() const { return OpenAlpha >= 1.f; }

protected:
	virtual void HandleRestored() override;

	UPROPERTY(VisibleAnywhere, Category = "Parts")
	TArray<TObjectPtr<UStaticMeshComponent>> Body;

	UPROPERTY(VisibleAnywhere, Category = "Parts")
	TObjectPtr<USceneComponent> Hinge;

	UPROPERTY(VisibleAnywhere, Category = "Parts")
	TObjectPtr<UStaticMeshComponent> Door;

private:
	float OpenAlpha = 0.f;
};
