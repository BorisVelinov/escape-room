#pragma once

#include "Puzzles/PuzzleBase.h"
#include "CodeSafe.generated.h"

class ULabelComponent;
class UMaterialInstanceDynamic;
class UPointLightComponent;
class USoundBase;
class UStaticMeshComponent;

/** Загадка 2: сейф с цифрова клавиатура. След последната цифра кодът се проверява сам. */
UCLASS()
class NEREY_API ACodeSafe : public APuzzleBase
{
	GENERATED_BODY()

public:
	/** Бутоните са цифрите от 0 до 9, а последният изтрива. */
	static constexpr int32 ClearButton = 10;
	static constexpr int32 ButtonCount = 11;

	ACodeSafe();

	virtual void Tick(float DeltaTime) override;
	virtual FText GetInteractionPrompt(const ANereyCharacter& Player, const UPrimitiveComponent* Part) const override;
	virtual void Interact(ANereyCharacter& Player, UPrimitiveComponent* Part) override;

	/** false: сейфът проверява код или вече е отворен. */
	bool PressButton(int32 Button);

	const FString& GetEntered() const { return Entered; }
	bool IsShowingError() const { return Phase == EPhase::Error; }
	bool IsFullyOpen() const { return OpenAlpha >= 1.f; }
	UPrimitiveComponent* GetButtonPart(int32 Button) const;

protected:
	virtual void BeginPlay() override;

	UPROPERTY(EditAnywhere, Category = "Puzzle")
	FString Code = TEXT("1409");

	UPROPERTY(EditDefaultsOnly, Category = "Sound")
	TObjectPtr<USoundBase> ButtonSound;

	UPROPERTY(EditDefaultsOnly, Category = "Sound")
	TObjectPtr<USoundBase> WrongSound;

	UPROPERTY(EditDefaultsOnly, Category = "Sound")
	TObjectPtr<USoundBase> OpenSound;

	UPROPERTY(VisibleAnywhere, Category = "Parts")
	TArray<TObjectPtr<UStaticMeshComponent>> Body;

	UPROPERTY(VisibleAnywhere, Category = "Parts")
	TObjectPtr<USceneComponent> Hinge;

	UPROPERTY(VisibleAnywhere, Category = "Parts")
	TObjectPtr<UStaticMeshComponent> Door;

	UPROPERTY(VisibleAnywhere, Category = "Parts")
	TArray<TObjectPtr<UStaticMeshComponent>> Buttons;

	UPROPERTY(VisibleAnywhere, Category = "Parts")
	TArray<TObjectPtr<ULabelComponent>> ButtonLabels;

	UPROPERTY(VisibleAnywhere, Category = "Parts")
	TObjectPtr<ULabelComponent> Display;

	UPROPERTY(VisibleAnywhere, Category = "Parts")
	TObjectPtr<UStaticMeshComponent> Lamp;

	UPROPERTY(VisibleAnywhere, Category = "Parts")
	TObjectPtr<UPointLightComponent> LampLight;

private:
	enum class EPhase : uint8 { Typing, Checking, Error, Open };

	void SetPhase(EPhase NewPhase);
	void SetLamp(const FLinearColor& Color, bool bOn);
	void UpdateDisplay();

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> LampMaterial;

	FString Entered;
	EPhase Phase = EPhase::Typing;
	float PhaseTime = 0.f;
	float OpenAlpha = 0.f;
};
