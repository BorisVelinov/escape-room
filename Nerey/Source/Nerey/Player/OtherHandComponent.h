#pragma once

#include "Components/SceneComponent.h"
#include "OtherHandComponent.generated.h"

class UStaticMeshComponent;

/**
 * Дясната ръка без предмет: стиска дръжка или натиска копче с показалеца. Огледало е на лявата от UWristWatchComponent, със същите модели.
 * Предметът в ръката (UHeldItemComponent) се прибира, докато тя работи.
 */
UCLASS(ClassGroup = (Nerey))
class NEREY_API UOtherHandComponent : public USceneComponent
{
	GENERATED_BODY()

public:
	UOtherHandComponent();

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	/** Както при лявата: Offset е средата на дръжката спрямо Handle, оста ѝ е Y на Handle. */
	void Grab(USceneComponent* Handle, const FVector& Offset);
	/** Показалецът отива на копчето. Лицето му е по +X на Button, Depth е разстоянието до него. */
	void Press(USceneComponent* Button, double Depth);
	void Release() { Target.Reset(); }

	bool IsHolding(const USceneComponent* Handle) const { return Handle && !bPressing && Target == Handle && Alpha >= 1.f; }
	/** Показалецът е точно върху това копче. */
	bool IsPressing(const USceneComponent* Button) const { return Button && bPressing && Target == Button && Alpha >= 1.f && bArrived; }
	bool IsBusy() const { return Target.IsValid(); }
	float GetAlpha() const { return Alpha; }

private:
	UStaticMeshComponent* MakePart();

	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Hand;

	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Sleeve;

	TWeakObjectPtr<USceneComponent> Target;
	FVector Offset = FVector::ZeroVector;
	FVector Place = FVector::ZeroVector;
	/** Оста на дръжката или лицето на копчето. */
	FVector Axis = FVector::RightVector;
	float Alpha = 0.f;
	bool bPressing = false;
	bool bArrived = false;
};
