#pragma once

#include "GameFramework/Actor.h"
#include "Interaction/Interactable.h"
#include "Ladder.generated.h"

class AHingedDoor;
class ANereyCharacter;
class UBoxComponent;

/**
 * Отвесна стълба през люк. С E героят се качва или слиза сам. Нулата е на долния под, до стълбата.
 * Който просто стъпи в отворения люк, пак слиза по нея, вместо да пада.
 */
UCLASS()
class NEREY_API ALadder : public AActor, public IInteractable
{
	GENERATED_BODY()

public:
	ALadder();

	virtual void Tick(float DeltaTime) override;
	virtual FText GetInteractionPrompt(const ANereyCharacter& Player, const UPrimitiveComponent* Part) const override;
	virtual void Interact(ANereyCharacter& Player, UPrimitiveComponent* Part) override;

	bool IsClimbing() const { return Climber.IsValid(); }
	/** Мястото, което се цели, за да се качи героят. */
	UPrimitiveComponent* GetGrip() const;

protected:
	/** Височината на горния под. */
	UPROPERTY(EditAnywhere, Category = "Ladder")
	float Height = 300.f;

	/** Къде стъпва героят горе и долу, спрямо нулата. */
	UPROPERTY(EditAnywhere, Category = "Ladder")
	FVector TopStep = FVector(80.0, 0.0, 300.0);

	UPROPERTY(EditAnywhere, Category = "Ladder")
	FVector LowStep = FVector::ZeroVector;

	/** Средата на отвора: по нея минава катеренето. */
	UPROPERTY(EditAnywhere, Category = "Ladder")
	FVector Shaft = FVector::ZeroVector;

	/** Докато люкът е заключен, стълбата не води никъде. */
	UPROPERTY(EditInstanceOnly, Category = "Ladder")
	TObjectPtr<AHingedDoor> Hatch;

	UPROPERTY(EditAnywhere, Category = "Ladder")
	FText UpText;

	UPROPERTY(EditAnywhere, Category = "Ladder")
	FText DownText;

	UPROPERTY(EditDefaultsOnly, Category = "Ladder")
	TArray<TObjectPtr<USoundBase>> StepSounds;

	UPROPERTY(VisibleAnywhere, Category = "Ladder")
	TObjectPtr<UBoxComponent> Grip;

private:
	void Climb(ANereyCharacter& Player, bool bUp);
	bool IsAbove(const ANereyCharacter& Player) const;

	TWeakObjectPtr<ANereyCharacter> Climber;
	TArray<FVector> Path;
	float Walked = 0.f;
	float NextStep = 0.f;
	float OpenWait = 0.f;
};
