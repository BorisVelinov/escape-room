#pragma once

#include "Puzzles/PuzzleBase.h"
#include "SteamValves.generated.h"

class ULabelComponent;
class USoundBase;
class UStaticMeshComponent;

/** Какво прави едно завъртане на вентил. */
enum class EValveTurn : uint8
{
	/** Налягането би паднало под нулата: нищо не се променя. */
	Jammed,
	Changed,
	Solved,
	/** Над максимума: тръбата изпуска. */
	Burst
};

/** Правилото на загадката, без зависимост от свят. Гледа се стойността, не редът на завъртанията. */
struct NEREY_API FSteamRule
{
	int32 Start = 2;
	int32 Working = 6;
	int32 Maximum = 10;

	/** Сменя Pressure, освен ако вентилът заяжда. */
	EValveTurn Turn(int32& Pressure, int32 Step) const;
};

/** Загадка 3: голям манометър и два вентила пред струята пара. */
UCLASS()
class NEREY_API ASteamValves : public APuzzleBase
{
	GENERATED_BODY()

public:
	static constexpr int32 ValveCount = 2;

	ASteamValves();

	virtual void Tick(float DeltaTime) override;
	virtual FText GetInteractionPrompt(const ANereyCharacter& Player, const UPrimitiveComponent* Part) const override;
	virtual void Interact(ANereyCharacter& Player, UPrimitiveComponent* Part) override;

	/** Едно завъртане. false: вентилът още се върти, блокиран е или загадката е решена. */
	bool TurnValve(int32 Valve);

	int32 GetPressure() const { return Pressure; }
	/** Къде е стрелката в момента. */
	float GetShownPressure() const { return ShownPressure; }
	bool IsBlocked() const { return Phase == EPhase::Blocked; }
	bool IsJammed() const { return Phase == EPhase::Jammed; }
	UPrimitiveComponent* GetValvePart(int32 Valve) const;

protected:
	/** А и Б: колко променя налягането всяко завъртане. */
	UPROPERTY(EditAnywhere, Category = "Puzzle")
	TArray<int32> Steps = { 5, -3 };

	/** Колко секунди вентилите не работят след претоварване. */
	UPROPERTY(EditAnywhere, Category = "Puzzle")
	float BlockDuration = 10.f;

	UPROPERTY(EditDefaultsOnly, Category = "Sound")
	TObjectPtr<USoundBase> TurnSound;

	UPROPERTY(EditDefaultsOnly, Category = "Sound")
	TObjectPtr<USoundBase> JamSound;

	UPROPERTY(EditDefaultsOnly, Category = "Sound")
	TObjectPtr<USoundBase> BurstSound;

	/** Стената и тръбата зад вентилите. */
	UPROPERTY(VisibleAnywhere, Category = "Parts")
	TObjectPtr<UStaticMeshComponent> Pipe;

	UPROPERTY(VisibleAnywhere, Category = "Parts")
	TObjectPtr<UStaticMeshComponent> Rim;

	UPROPERTY(VisibleAnywhere, Category = "Parts")
	TObjectPtr<UStaticMeshComponent> Dial;

	UPROPERTY(VisibleAnywhere, Category = "Parts")
	TArray<TObjectPtr<UStaticMeshComponent>> Ticks;

	UPROPERTY(VisibleAnywhere, Category = "Parts")
	TArray<TObjectPtr<ULabelComponent>> Numbers;

	UPROPERTY(VisibleAnywhere, Category = "Parts")
	TObjectPtr<USceneComponent> NeedlePivot;

	UPROPERTY(VisibleAnywhere, Category = "Parts")
	TObjectPtr<UStaticMeshComponent> Needle;

	UPROPERTY(VisibleAnywhere, Category = "Parts")
	TObjectPtr<UStaticMeshComponent> PlateBoard;

	UPROPERTY(VisibleAnywhere, Category = "Parts")
	TObjectPtr<ULabelComponent> Plate;

	UPROPERTY(VisibleAnywhere, Category = "Parts")
	TArray<TObjectPtr<USceneComponent>> ValvePivots;

	/** Колелото: това хваща мерникът. */
	UPROPERTY(VisibleAnywhere, Category = "Parts")
	TArray<TObjectPtr<UStaticMeshComponent>> Wheels;

	UPROPERTY(VisibleAnywhere, Category = "Parts")
	TArray<TObjectPtr<UStaticMeshComponent>> Spokes;

	UPROPERTY(VisibleAnywhere, Category = "Parts")
	TArray<TObjectPtr<ULabelComponent>> ValveLabels;

private:
	enum class EPhase : uint8 { Ready, Turning, Jammed, Blocked };

	void SetPhase(EPhase NewPhase);
	void FinishTurn();
	void UpdateNeedle(float DeltaTime);

	FSteamRule Rule;
	EPhase Phase = EPhase::Ready;
	EValveTurn Outcome = EValveTurn::Changed;
	float PhaseTime = 0.f;
	int32 ActiveValve = 0;
	int32 Pressure = 0;
	float ShownPressure = 0.f;
	/** Ъгълът на всяко колело в градуси. */
	float WheelAngles[ValveCount] = {};
};
