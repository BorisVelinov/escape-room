#pragma once

#include "Components/ActorComponent.h"
#include "InteractionComponent.generated.h"

/** Намира какво гледа играчът и го ползва при E. */
UCLASS(ClassGroup = (Nerey), meta = (BlueprintSpawnableComponent))
class NEREY_API UInteractionComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UInteractionComponent();

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	void TryInteract();
	void SetInteractionEnabled(bool bEnabled);

	const FText& GetPrompt() const { return Prompt; }
	UPrimitiveComponent* GetFocusedPart() const { return FocusedPart.Get(); }

protected:
	/** Колко далеч стига ръката, в сантиметри. */
	UPROPERTY(EditDefaultsOnly, Category = "Interaction")
	float Reach = 190.f;

	/** Дебелина на лъча, за да се хващат и малки предмети. */
	UPROPERTY(EditDefaultsOnly, Category = "Interaction")
	float AssistRadius = 5.f;

private:
	void UpdateFocus();

	TWeakObjectPtr<UPrimitiveComponent> FocusedPart;
	FText Prompt;
	bool bInteractionEnabled = false;
};
