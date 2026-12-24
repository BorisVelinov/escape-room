#pragma once

#include "GameFramework/Actor.h"
#include "Interaction/Interactable.h"
#include "ReadableSign.generated.h"

class ULabelComponent;
class UStaticMeshComponent;

/** Табела, снимка или бележка в света. С Document се чете и отблизо с E. */
UCLASS()
class NEREY_API AReadableSign : public AActor, public IInteractable
{
	GENERATED_BODY()

public:
	AReadableSign();

	virtual void OnConstruction(const FTransform& Transform) override;
	virtual FText GetInteractionPrompt(const ANereyCharacter& Player, const UPrimitiveComponent* Part) const override;
	virtual void Interact(ANereyCharacter& Player, UPrimitiveComponent* Part) override;

	const FText& GetText() const { return Text; }
	const FText& GetDocument() const { return Document; }

protected:
	/** Надписът върху самия предмет. */
	UPROPERTY(EditAnywhere, Category = "Sign", meta = (MultiLine = true))
	FText Text;

	UPROPERTY(EditAnywhere, Category = "Sign")
	FText Title;

	/** Текстът на екрана при E. Празно: само се гледа. */
	UPROPERTY(EditAnywhere, Category = "Sign", meta = (MultiLine = true))
	FText Document;

	/** Ширина и височина в сантиметри. */
	UPROPERTY(EditAnywhere, Category = "Sign")
	FVector2D Size = FVector2D(30.0, 20.0);

	UPROPERTY(EditAnywhere, Category = "Sign")
	float FontSize = 30.f;

	/** Лицето е по +X, а нулата е гърбът. */
	UPROPERTY(VisibleAnywhere, Category = "Sign")
	TObjectPtr<UStaticMeshComponent> Board;

	UPROPERTY(VisibleAnywhere, Category = "Sign")
	TObjectPtr<ULabelComponent> Label;
};
