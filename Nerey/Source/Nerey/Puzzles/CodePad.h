#pragma once

#include "Puzzles/PuzzleBase.h"
#include "CodePad.generated.h"

class ULabelComponent;
class UMaterialInstanceDynamic;
class UPointLightComponent;
class USoundBase;
class UStaticMeshComponent;

/** Обща клавиатура за сейфа и терминала: цифри, екранче, лампа. След последната цифра кодът се проверява сам. */
UCLASS(Abstract)
class NEREY_API ACodePad : public APuzzleBase
{
	GENERATED_BODY()

public:
	/** Бутоните са цифрите от 0 до 9, а последният изтрива. */
	static constexpr int32 ClearButton = 10;
	static constexpr int32 ButtonCount = 11;
	/** Само на клавиатура с MaxDigits: проверява въведеното число. */
	static constexpr int32 EnterButton = 11;

	ACodePad();

	virtual void Tick(float DeltaTime) override;
	virtual FText GetInteractionPrompt(const ANereyCharacter& Player, const UPrimitiveComponent* Part) const override;
	virtual void Interact(ANereyCharacter& Player, UPrimitiveComponent* Part) override;

	/** false: проверява код, блокирана е след грешка или вече е приела верния. */
	bool PressButton(int32 Button);

	const FString& GetEntered() const { return Entered; }
	bool IsShowingError() const { return Phase == EPhase::Error; }
	UPrimitiveComponent* GetButtonPart(int32 Button) const;
	FText GetShownText() const;

protected:
	/** Къде са частите спрямо Parent. Лицето е по +X, FirstButton е копчето 1. */
	struct FPadLayout
	{
		FVector Display;
		FVector2D DisplaySize;
		float DisplayFont;
		FVector FirstButton;
		FVector Lamp;
		/** Повече от 0: число с до толкова цифри, което се потвърждава с „ОК“. 0: проверява се само след последната цифра. */
		int32 MaxDigits = 0;
	};

	/** Само от конструктор. */
	void BuildPad(USceneComponent* Parent, const FPadLayout& Layout);

	virtual void BeginPlay() override;
	virtual void HandleRestored() override;

	/** Верният код е приет. Резултатът за другите актьори се праща отделно. */
	virtual void HandleAccepted() {}

	/** Кодът е проверен. По подразбиране верният решава загадката. */
	virtual void HandleChecked(bool bRight) { ReportResult(bRight ? EPuzzleResult::Solved : EPuzzleResult::Wrong); }

	/** Верен ли е въведеният код. */
	virtual bool IsRight() const { return Entered == Code; }

	/** false: клавиатурата в момента е изключена. */
	virtual bool CanType() const { return true; }

	/** Недовършеният код се забравя. */
	void ClearEntered();

	/** Какво пише на екрана. По подразбиране: въведените цифри. */
	virtual FText GetDisplayText() const;
	void UpdateDisplay();

	FString GetDigitsText() const;
	bool IsAccepted() const { return Phase == EPhase::Accepted; }
	/** Колко секунди още е блокирана след грешка. */
	float GetErrorTimeLeft() const { return IsShowingError() ? FMath::Max(0.f, ErrorTime - PhaseTime) : 0.f; }

	UPROPERTY(EditAnywhere, Category = "Puzzle")
	FString Code;

	/** Колко секунди не приема цифри след грешен код. */
	UPROPERTY(EditAnywhere, Category = "Puzzle")
	float ErrorTime = 1.3f;

	UPROPERTY(EditDefaultsOnly, Category = "Sound")
	TObjectPtr<USoundBase> ButtonSound;

	UPROPERTY(EditDefaultsOnly, Category = "Sound")
	TObjectPtr<USoundBase> WrongSound;

	UPROPERTY(EditDefaultsOnly, Category = "Sound")
	TObjectPtr<USoundBase> OpenSound;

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
	enum class EPhase : uint8 { Typing, Checking, Error, Accepted };

	void SetPhase(EPhase NewPhase);
	void SetLamp(const FLinearColor& Color, bool bOn);

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> LampMaterial;

	FString Entered;
	int32 MaxDigits = 0;
	EPhase Phase = EPhase::Typing;
	float PhaseTime = 0.f;
};
