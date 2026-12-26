#pragma once

#include "Puzzles/PuzzleBase.h"
#include "ReactorConsole.generated.h"

class UBoxComponent;
class ULabelComponent;
class UMaterialInstanceDynamic;
class UPointLightComponent;
class USoundBase;
class UStaticMeshComponent;

/** Правилото на реактора, без зависимост от свят. Числата са от docs/GDD.md. */
struct NEREY_API FReactorRule
{
	static constexpr int32 LeverCount = 3;
	static constexpr int32 GaugeCount = 3;
	static constexpr int32 MaxPosition = 5;

	/** Градуси, при които реакторът сам спира. */
	static constexpr int32 Overheat = 95;

	/** Колко вдига налягането отказалият клапан. */
	static constexpr int32 FaultPressure = 20;

	/** А „Пръти“, Б „Охлаждане“, В „Пара“: от 0 до 5. */
	using FLevers = TStaticArray<int32, LeverCount>;

	/** Мощност, температура, налягане. */
	using FReadings = TStaticArray<int32, GaugeCount>;

	static FLevers GetStart();
	static FReadings Evaluate(const FLevers& Levers, bool bFault);

	/** Стрелката е в зеленото на този уред. Краищата на зоната също са зелени. */
	static bool IsGreen(int32 Gauge, float Value);
	static bool AreAllGreen(const FReadings& Readings);
};

/** Какво се е случило с броенето. */
enum class EReactorEvent : uint8
{
	None,
	/** Средата на броенето: клапанът отказва. Само веднъж. */
	Fault,
	/** Твърде дълго извън зеленото: броенето е от начало. */
	Reset,
	Done
};

/** Броенето в зеленото, без зависимост от свят. */
struct NEREY_API FReactorHold
{
	static constexpr float HoldTime = 30.f;
	static constexpr float FaultTime = 15.f;
	static constexpr float GraceTime = 10.f;

	/** Секунди в зеленото досега. */
	float Held = 0.f;
	/** Секунди извън зеленото след последното влизане в него. */
	float Outside = 0.f;
	bool bFault = false;

	EReactorEvent Advance(bool bGreen, float DeltaTime);
	void Restart() { Held = Outside = 0.f; }
};

/** Загадка 5: пултът на реактора с три лоста, три уреда и екран. */
UCLASS()
class NEREY_API AReactorConsole : public APuzzleBase
{
	GENERATED_BODY()

public:
	AReactorConsole();

	virtual void Tick(float DeltaTime) override;
	virtual FText GetInteractionPrompt(const ANereyCharacter& Player, const UPrimitiveComponent* Part) const override;
	virtual void Interact(ANereyCharacter& Player, UPrimitiveComponent* Part) override;

	/** Една стъпка нагоре или надолу. false: лостът е в края, блокиран е или загадката е решена. */
	bool MoveLever(int32 Lever, bool bUp);

	int32 GetLever(int32 Lever) const { return Levers[Lever]; }
	/** Къде е стрелката в момента. */
	float GetShown(int32 Gauge) const { return Shown[Gauge]; }
	/** И трите стрелки са в зеленото. */
	bool IsGreen() const;
	/** Аварийно спиране: лостовете не мърдат. */
	bool IsBlocked() const { return BlockTime > 0.f; }
	const FReactorHold& GetHold() const { return Hold; }
	FText GetShownText() const;

	/** Невидимата зона, с която лостът се мести: далечната е нагоре, близката надолу. */
	UPrimitiveComponent* GetGripPart(int32 Lever, bool bUp) const;

protected:
	virtual void BeginPlay() override;
	virtual void HandleRestored() override;

	/** Колко секунди лостовете са блокирани след прегряване. */
	UPROPERTY(EditAnywhere, Category = "Puzzle")
	float BlockDuration = 10.f;

	/** След колко секунди от решението ЦЕРБЕР праща съобщение на часовника: първо светват лампите. */
	UPROPERTY(EditAnywhere, Category = "Puzzle")
	float MessageDelay = 6.f;

	UPROPERTY(EditDefaultsOnly, Category = "Sound")
	TObjectPtr<USoundBase> LeverSound;

	UPROPERTY(EditDefaultsOnly, Category = "Sound")
	TObjectPtr<USoundBase> WarningSound;

	UPROPERTY(EditDefaultsOnly, Category = "Sound")
	TObjectPtr<USoundBase> PowerSound;

	UPROPERTY(VisibleAnywhere, Category = "Parts")
	TObjectPtr<UStaticMeshComponent> Body;

	/** Наклонената плоскост с уредите и екрана. */
	UPROPERTY(VisibleAnywhere, Category = "Parts")
	TObjectPtr<USceneComponent> Panel;

	UPROPERTY(VisibleAnywhere, Category = "Parts")
	TArray<TObjectPtr<UStaticMeshComponent>> Dials;

	UPROPERTY(VisibleAnywhere, Category = "Parts")
	TArray<TObjectPtr<UStaticMeshComponent>> Needles;

	/** Светят в зелено, докато стрелката над тях е в зеленото. */
	UPROPERTY(VisibleAnywhere, Category = "Parts")
	TArray<TObjectPtr<UStaticMeshComponent>> Lamps;

	UPROPERTY(VisibleAnywhere, Category = "Parts")
	TArray<TObjectPtr<UPointLightComponent>> LampLights;

	UPROPERTY(VisibleAnywhere, Category = "Parts")
	TArray<TObjectPtr<USceneComponent>> LeverPivots;

	UPROPERTY(VisibleAnywhere, Category = "Parts")
	TArray<TObjectPtr<UStaticMeshComponent>> LeverArms;

	/** По две на лост: надолу, нагоре. */
	UPROPERTY(VisibleAnywhere, Category = "Parts")
	TArray<TObjectPtr<UBoxComponent>> Grips;

	/** Табелите до лостовете. */
	UPROPERTY(VisibleAnywhere, Category = "Parts")
	TArray<TObjectPtr<ULabelComponent>> Plates;

	/** Цифрата на позицията пред всеки лост. */
	UPROPERTY(VisibleAnywhere, Category = "Parts")
	TArray<TObjectPtr<ULabelComponent>> Counters;

	UPROPERTY(VisibleAnywhere, Category = "Parts")
	TObjectPtr<ULabelComponent> Display;

	/** Лампичка на батерия над уредите: в червената светлина зелените зони не се виждат. */
	UPROPERTY(VisibleAnywhere, Category = "Parts")
	TObjectPtr<UPointLightComponent> DeskLight;

private:
	/** Лостовете или клапанът са сменени: стрелките тръгват към новите стойности. */
	void Retarget();
	void ShutDown();
	void Finish();
	void UpdateNeedles(float DeltaTime);
	void UpdateLevers(float DeltaTime);
	void UpdateScreens();
	FText GetDisplayText() const;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UMaterialInstanceDynamic>> LampMaterials;

	FReactorRule::FLevers Levers;
	FReactorHold Hold;
	TStaticArray<float, FReactorRule::GaugeCount> From;
	TStaticArray<float, FReactorRule::GaugeCount> Shown;
	TStaticArray<float, FReactorRule::LeverCount> ShownLevers;
	FReactorRule::FReadings Target;
	/** Секунди от последната смяна на целта. */
	float GaugeTime = 0.f;
	float BlockTime = 0.f;
	FTimerHandle MessageTimer;
};
