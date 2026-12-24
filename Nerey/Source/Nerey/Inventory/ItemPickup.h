#pragma once

#include "GameFramework/Actor.h"
#include "Interaction/Interactable.h"
#include "ItemPickup.generated.h"

class UItemDefinition;
class ULabelComponent;
class USoundBase;
class UStaticMeshComponent;

/** Предмет в стаята, който може да се вземе. */
UCLASS()
class NEREY_API AItemPickup : public AActor, public IInteractable
{
	GENERATED_BODY()

public:
	AItemPickup();

	virtual void OnConstruction(const FTransform& Transform) override;
	virtual FText GetInteractionPrompt(const ANereyCharacter& Player, const UPrimitiveComponent* Part) const override;
	virtual void Interact(ANereyCharacter& Player, UPrimitiveComponent* Part) override;

	UItemDefinition* GetItem() const { return Item; }

protected:
	virtual void BeginPlay() override;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Item")
	TObjectPtr<UItemDefinition> Item;

	UPROPERTY(EditDefaultsOnly, Category = "Item")
	TObjectPtr<USoundBase> PickupSound;

	UPROPERTY(VisibleAnywhere, Category = "Item")
	TObjectPtr<UStaticMeshComponent> Mesh;

	UPROPERTY(VisibleAnywhere, Category = "Item")
	TObjectPtr<ULabelComponent> Label;

private:
	void ApplyItem();
};
