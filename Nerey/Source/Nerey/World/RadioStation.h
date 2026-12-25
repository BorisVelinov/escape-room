#pragma once

#include "GameFramework/Actor.h"
#include "Interaction/Interactable.h"
#include "RadioStation.generated.h"

class ULabelComponent;
class USoundBase;
class UStaticMeshComponent;

/** Радиостанцията: няма връзка и помощ не може да се извика. Отговаря само с пращене. */
UCLASS()
class NEREY_API ARadioStation : public AActor, public IInteractable
{
	GENERATED_BODY()

public:
	ARadioStation();

	virtual void Tick(float DeltaTime) override;
	virtual FText GetInteractionPrompt(const ANereyCharacter& Player, const UPrimitiveComponent* Part) const override;
	virtual void Interact(ANereyCharacter& Player, UPrimitiveComponent* Part) override;

	bool IsCalling() const { return CallTime > 0.f; }
	FText GetShownText() const;

protected:
	/** Колко секунди трае един опит. */
	UPROPERTY(EditAnywhere, Category = "Radio")
	float CallDuration = 3.f;

	UPROPERTY(EditDefaultsOnly, Category = "Sound")
	TObjectPtr<USoundBase> StaticSound;

	UPROPERTY(VisibleAnywhere, Category = "Parts")
	TObjectPtr<UStaticMeshComponent> Body;

	UPROPERTY(VisibleAnywhere, Category = "Parts")
	TObjectPtr<ULabelComponent> Display;

private:
	float CallTime = 0.f;
};
