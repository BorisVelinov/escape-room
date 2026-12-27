#pragma once

#include "Core/Saveable.h"
#include "Puzzles/PuzzleBase.h"
#include "ReactorLock.generated.h"

class ULabelComponent;
class UItemDefinition;
class UMaterialInstanceDynamic;
class UPointLightComponent;
class USoundBase;
class UStaticMeshComponent;

/** Старият телефон с копчета, без зависимост от свят: колко пъти се натиска копчето, такава буква излиза. */
struct NEREY_API FPhoneCipher
{
	/** „22“ е B, „7777“ е S. Празно: такава буква няма. */
	static FString Decode(const FString& Presses);
	/** Обратно: B е „22“. */
	static FString Encode(TCHAR Letter);
};

/** Ключалката на реактора: първо карта, после дума от 4 букви. Думата е шифрована във втората лента в радиорубката. */
UCLASS()
class NEREY_API AReactorLock : public APuzzleBase, public ISaveable
{
	GENERATED_BODY()

public:
	/** Буквите от A до Z, а последното копче изтрива. */
	static constexpr int32 LetterCount = 26;
	static constexpr int32 ClearKey = LetterCount;
	static constexpr int32 Columns = 7;

	AReactorLock();

	virtual void Tick(float DeltaTime) override;
	virtual FText GetInteractionPrompt(const ANereyCharacter& Player, const UPrimitiveComponent* Part) const override;
	virtual void Interact(ANereyCharacter& Player, UPrimitiveComponent* Part) override;
	virtual void SaveState(FActorRecord& Record) const override;
	virtual void LoadState(const FActorRecord& Record) override;

	/** false: няма карта, проверява или е блокирана. */
	bool PressKey(int32 Key);

	bool HasCard() const { return bCard; }
	bool IsShowingError() const { return Phase == EPhase::Error; }
	const FString& GetEntered() const { return Entered; }
	const FString& GetWord() const { return Word; }
	const UItemDefinition* GetCardItem() const { return CardItem; }
	FText GetShownText() const;
	UPrimitiveComponent* GetKeyPart(int32 Key) const;
	UPrimitiveComponent* GetReaderPart() const;

protected:
	virtual void BeginPlay() override;
	virtual void HandleRestored() override;

	UPROPERTY(EditAnywhere, Category = "Puzzle")
	FString Word = TEXT("MORE");

	UPROPERTY(EditAnywhere, Category = "Puzzle")
	TObjectPtr<UItemDefinition> CardItem;

	/** Колко секунди не приема букви след грешна дума. */
	UPROPERTY(EditAnywhere, Category = "Puzzle")
	float ErrorTime = 3.f;

	UPROPERTY(EditDefaultsOnly, Category = "Sound")
	TObjectPtr<USoundBase> KeySound;

	UPROPERTY(EditDefaultsOnly, Category = "Sound")
	TObjectPtr<USoundBase> CardSound;

	UPROPERTY(EditDefaultsOnly, Category = "Sound")
	TObjectPtr<USoundBase> WrongSound;

	UPROPERTY(EditDefaultsOnly, Category = "Sound")
	TObjectPtr<USoundBase> OpenSound;

	UPROPERTY(VisibleAnywhere, Category = "Parts")
	TObjectPtr<UStaticMeshComponent> Body;

	UPROPERTY(VisibleAnywhere, Category = "Parts")
	TObjectPtr<UStaticMeshComponent> Reader;

	UPROPERTY(VisibleAnywhere, Category = "Parts")
	TArray<TObjectPtr<UStaticMeshComponent>> Keys;

	UPROPERTY(VisibleAnywhere, Category = "Parts")
	TArray<TObjectPtr<ULabelComponent>> KeyLabels;

	UPROPERTY(VisibleAnywhere, Category = "Parts")
	TObjectPtr<ULabelComponent> Display;

	UPROPERTY(VisibleAnywhere, Category = "Parts")
	TObjectPtr<UStaticMeshComponent> Lamp;

	UPROPERTY(VisibleAnywhere, Category = "Parts")
	TObjectPtr<UPointLightComponent> LampLight;

private:
	enum class EPhase : uint8 { Typing, Checking, Error };

	void SetPhase(EPhase NewPhase);
	/** Червена без карта и при грешка, жълта с карта, зелена отключена. */
	void UpdateLook();

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> LampMaterial;

	FString Entered;
	EPhase Phase = EPhase::Typing;
	float PhaseTime = 0.f;
	bool bCard = false;
};
