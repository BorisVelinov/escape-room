#pragma once

#include "GameFramework/Actor.h"
#include "Core/Saveable.h"
#include "Interaction/Interactable.h"
#include "Puzzles/MorseCode.h"
#include "TapeRecorder.generated.h"

class UAudioComponent;
class ULabelComponent;
class UItemDefinition;
class UMaterialInstanceDynamic;
class UPointLightComponent;
class USoundBase;
class UStaticMeshComponent;

/** Една реплика от записа. */
USTRUCT(BlueprintType)
struct FTapeLine
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tape", meta = (MultiLine = true))
	FText Text;

	/** Гласът. По-дълъг запис сам удължава репликата, нищо друго не се сменя. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tape")
	TObjectPtr<USoundBase> Sound;

	/** Най-малко толкова секунди стоят субтитрите. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tape")
	float Duration = 3.f;

	double GetLength() const;
};

/** Загадка 4: магнетофон. Слага се лента, пуска се, а филтърът чисти шума. След репликите морзовият код се повтаря. */
UCLASS()
class NEREY_API ATapeRecorder : public AActor, public IInteractable, public ISaveable
{
	GENERATED_BODY()

public:
	ATapeRecorder();

	virtual void Tick(float DeltaTime) override;
	virtual FText GetInteractionPrompt(const ANereyCharacter& Player, const UPrimitiveComponent* Part) const override;
	virtual void Interact(ANereyCharacter& Player, UPrimitiveComponent* Part) override;

	virtual void SaveState(FActorRecord& Record) const override;
	virtual void LoadState(const FActorRecord& Record) override;

	bool HasTape() const { return Loaded > 0; }
	/** Втората лента: телефонният шифър за вратата на реактора. */
	bool HasSecondTape() const { return Loaded == 2; }
	UItemDefinition* GetSecondItem() const { return SecondItem; }
	bool IsPlaying() const { return bPlaying; }
	bool IsLampOn() const { return bLampOn; }
	/** От 1 до 5. */
	int32 GetFilter() const { return Filter; }
	/** Кое изречение тече сега. Празно: няма реплика. */
	FText GetSpokenLine() const;
	/** Секунди от началото на морзовия код, отрицателни преди него. */
	double GetMorseTime() const { return PlayTime - MorseStart; }

	UPrimitiveComponent* GetBodyPart() const;
	UPrimitiveComponent* GetPlayPart() const;
	UPrimitiveComponent* GetKnobPart() const;

protected:
	virtual void BeginPlay() override;

	/** Кодът в записа. */
	UPROPERTY(EditAnywhere, Category = "Puzzle")
	FString Digits = TEXT("725");

	UPROPERTY(EditAnywhere, Category = "Puzzle")
	TArray<FTapeLine> Lines;

	/** Лентата, която се слага. */
	UPROPERTY(EditAnywhere, Category = "Puzzle")
	TObjectPtr<UItemDefinition> TapeItem;

	/** Втората лента: само глас, който се повтаря. */
	UPROPERTY(EditAnywhere, Category = "Puzzle")
	TArray<FTapeLine> SecondLines;

	UPROPERTY(EditAnywhere, Category = "Puzzle")
	TObjectPtr<UItemDefinition> SecondItem;

	/** По-далеч от това субтитрите не се показват, в сантиметри. */
	UPROPERTY(EditAnywhere, Category = "Puzzle")
	float SubtitleDistance = 450.f;

	UPROPERTY(EditDefaultsOnly, Category = "Sound")
	TObjectPtr<USoundBase> DotSound;

	UPROPERTY(EditDefaultsOnly, Category = "Sound")
	TObjectPtr<USoundBase> DashSound;

	UPROPERTY(EditDefaultsOnly, Category = "Sound")
	TObjectPtr<USoundBase> ButtonSound;

	UPROPERTY(EditDefaultsOnly, Category = "Sound")
	TObjectPtr<USoundBase> KnobSound;

	UPROPERTY(EditDefaultsOnly, Category = "Sound")
	TObjectPtr<USoundBase> TapeSound;

	UPROPERTY(VisibleAnywhere, Category = "Sound")
	TObjectPtr<UAudioComponent> Voice;

	UPROPERTY(VisibleAnywhere, Category = "Sound")
	TObjectPtr<UAudioComponent> Tone;

	UPROPERTY(VisibleAnywhere, Category = "Sound")
	TObjectPtr<UAudioComponent> Noise;

	UPROPERTY(VisibleAnywhere, Category = "Parts")
	TObjectPtr<UStaticMeshComponent> Body;

	/** Лентата между ролките. */
	UPROPERTY(VisibleAnywhere, Category = "Parts")
	TObjectPtr<UStaticMeshComponent> TapePath;

	/** Двете ролки. Виждат се само със сложена лента и се въртят, докато тя върви. */
	UPROPERTY(VisibleAnywhere, Category = "Parts")
	TArray<TObjectPtr<UStaticMeshComponent>> Reels;

	UPROPERTY(VisibleAnywhere, Category = "Parts")
	TArray<TObjectPtr<UStaticMeshComponent>> Spindles;

	UPROPERTY(VisibleAnywhere, Category = "Parts")
	TObjectPtr<UStaticMeshComponent> PlayButton;

	UPROPERTY(VisibleAnywhere, Category = "Parts")
	TObjectPtr<USceneComponent> KnobAxis;

	UPROPERTY(VisibleAnywhere, Category = "Parts")
	TObjectPtr<UStaticMeshComponent> Knob;

	UPROPERTY(VisibleAnywhere, Category = "Parts")
	TObjectPtr<UStaticMeshComponent> KnobPointer;

	UPROPERTY(VisibleAnywhere, Category = "Parts")
	TArray<TObjectPtr<ULabelComponent>> Labels;

	UPROPERTY(VisibleAnywhere, Category = "Parts")
	TObjectPtr<UStaticMeshComponent> Lamp;

	UPROPERTY(VisibleAnywhere, Category = "Parts")
	TObjectPtr<UPointLightComponent> LampLight;

private:
	void AddLabel(const TCHAR* Name, const FText& Text, const FVector& Place, const FVector2D& Size, float Font);
	void InsertTape(ANereyCharacter& Player);
	/** 0: празен, 1: първата лента, 2: втората. */
	void SetTape(int32 Tape);
	/** Коя лента от инвентара ще се сложи: избраната, иначе първата, която не е вътре. 0: няма. */
	int32 FindTape(const ANereyCharacter& Player) const;
	UItemDefinition* GetTapeItem(int32 Tape) const { return Tape == 1 ? TapeItem : Tape == 2 ? SecondItem : nullptr; }
	const TArray<FTapeLine>& GetLines() const { return HasSecondTape() ? SecondLines : Lines; }
	void SetPlaying(bool bPlay);
	void TurnFilter();
	/** Кое изречение е на това време или INDEX_NONE. */
	int32 FindLine(double Time) const;
	void UpdateSound(float DeltaTime);
	void SpinReels(float DeltaTime);
	void SetLamp(bool bOn);
	void ShowSubtitle(const FText& Text) const;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> LampMaterial;

	FMorseMessage Message = FMorseMessage(FString());
	FVector ButtonPlace = FVector::ZeroVector;
	/** 1: капитанът говори и шумът отстъпва. */
	float Speech = 0.f;
	double PlayTime = 0.0;
	double MorseStart = 0.0;
	int32 LastLine = INDEX_NONE;
	int32 LastMark = INDEX_NONE;
	int32 Filter = 1;
	int32 Loaded = 0;
	bool bPlaying = false;
	bool bLampOn = false;
};
