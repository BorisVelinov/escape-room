#pragma once

#include "Puzzles/CodePad.h"
#include "Puzzles/EscapeTimeline.h"
#include "EscapeCapsule.generated.h"

class AHelmConsole;
class AOuterSea;
class ASeaSurface;
class ATowerHatch;
class UBoxComponent;
class UItemDefinition;

/**
 * Загадка 9: спасителната капсула. Терминалът пита „БРОЙ ОЦЕЛЕЛИ?“, играчът сяда, коланите се закопчават и ръчката я откача.
 * После самата капсула води изстрелването по FEscapeTimeline: всичко е на живо, през очите на героя. Вътрешността не мърда,
 * движи се само гледката през илюминатора (AOuterSea::WatchFrom).
 * Гледа по +X, нулата е на пода в средата ѝ.
 */
UCLASS()
class NEREY_API AEscapeCapsule : public ACodePad
{
	GENERATED_BODY()

public:
	enum class EStage : uint8 { Waiting, Sitting, Belting, Ready, Pulling, Launched, Finished };

	AEscapeCapsule();

	virtual void Tick(float DeltaTime) override;
	virtual FText GetInteractionPrompt(const ANereyCharacter& Player, const UPrimitiveComponent* Part) const override;
	virtual void Interact(ANereyCharacter& Player, UPrimitiveComponent* Part) override;

	EStage GetStage() const { return Stage; }
	bool IsAnswered() const { return IsAccepted(); }
	/** Секунди от дръпването на ръчката. */
	float GetTime() const { return Time; }
	bool IsLaunched() const { return Stage == EStage::Launched || Stage == EStage::Finished; }
	/** Под 3 км от ракетите. */
	bool IsBitter() const;
	/** Дневникът и телеграмата са у играча. */
	bool HasProof() const;

	/** Прескачането е позволено само след първото гледане. */
	bool CanSkip() const;
	/** Направо на повърхността. false: още не може. */
	bool SkipLaunch();
	/** Само за тестове и снимки. */
	void SetTime(float NewTime);

	/** Направо на седалката, с приет отговор: от запис и за бързия достъп при тестове. */
	void SeatNow(ANereyCharacter& Player);
	/** Ръката посяга към ръчката „ОТДЕЛЯНЕ“. Щом я дръпне докрай, капсулата се откача и 00:00 вече не е загуба. */
	bool PullLever();

	UPrimitiveComponent* GetSeatPart() const;
	UPrimitiveComponent* GetLeverPart() const;
	UStaticMeshComponent* GetWindow() const { return Window; }
	/** Къде са очите на седналия герой. */
	FVector GetSeatedEyes() const;

protected:
	virtual void BeginPlay() override;
	virtual bool IsRight() const override;
	virtual void HandleAccepted() override;
	virtual void HandleChecked(bool bRight) override;
	virtual void HandleRestored() override;
	virtual FText GetDisplayText() const override;

	UPROPERTY(EditInstanceOnly, Category = "Puzzle")
	TObjectPtr<AHelmConsole> Helm;

	UPROPERTY(EditInstanceOnly, Category = "Puzzle")
	TObjectPtr<AOuterSea> Sea;

	UPROPERTY(EditInstanceOnly, Category = "Puzzle")
	TObjectPtr<ASeaSurface> Surface;

	/** Люкът, през който се влиза: затваря се, щом играчът седне. */
	UPROPERTY(EditInstanceOnly, Category = "Puzzle")
	TObjectPtr<ATowerHatch> Hatch;

	/** Дневникът и телеграмата. */
	UPROPERTY(EditDefaultsOnly, Category = "Puzzle")
	TArray<TObjectPtr<UItemDefinition>> ProofItems;

	UPROPERTY(EditDefaultsOnly, Category = "Sound")
	TObjectPtr<USoundBase> BeltSound;

	UPROPERTY(EditDefaultsOnly, Category = "Sound")
	TObjectPtr<USoundBase> LeverSound;

	UPROPERTY(EditDefaultsOnly, Category = "Sound")
	TObjectPtr<USoundBase> ClampSound;

	UPROPERTY(EditDefaultsOnly, Category = "Sound")
	TObjectPtr<USoundBase> BoostSound;

	UPROPERTY(EditDefaultsOnly, Category = "Sound")
	TObjectPtr<USoundBase> ShockSound;

	UPROPERTY(EditDefaultsOnly, Category = "Sound")
	TObjectPtr<USoundBase> CrackSound;

	UPROPERTY(EditDefaultsOnly, Category = "Sound")
	TObjectPtr<USoundBase> SplashSound;

	UPROPERTY(EditDefaultsOnly, Category = "Sound")
	TObjectPtr<USoundBase> RadioSound;

	/** „Сигналът е приет! Помощта идва.“ Прави го Tools/make_voice.py. */
	UPROPERTY(EditDefaultsOnly, Category = "Sound")
	TObjectPtr<USoundBase> VoiceSound;

	UPROPERTY(EditDefaultsOnly, Category = "Sound")
	TObjectPtr<USoundBase> TickSound;

	UPROPERTY(EditDefaultsOnly, Category = "Sound")
	TArray<TObjectPtr<USoundBase>> CreakSounds;

	UPROPERTY(EditDefaultsOnly, Category = "Sound")
	TObjectPtr<USoundBase> BubbleSound;

	UPROPERTY(EditDefaultsOnly, Category = "Sound")
	TObjectPtr<USoundBase> SecondShockSound;

	/** Щракването на катарамата. */
	UPROPERTY(EditDefaultsOnly, Category = "Sound")
	TObjectPtr<USoundBase> BuckleSound;

	/** Дишането на героя, приглушената вода около капсулата, океанът и вятърът. */
	UPROPERTY(VisibleAnywhere, Category = "Sound")
	TObjectPtr<UAudioComponent> BreathLoop;

	UPROPERTY(VisibleAnywhere, Category = "Sound")
	TObjectPtr<UAudioComponent> WaterLoop;

	UPROPERTY(VisibleAnywhere, Category = "Sound")
	TObjectPtr<UAudioComponent> OceanLoop;

	/** Стените, подът и таванът: модел от Tools/models/tower.py. */
	UPROPERTY(VisibleAnywhere, Category = "Parts")
	TObjectPtr<UStaticMeshComponent> Shell;

	/** Големият илюминатор. Картината в него е от AOuterSea. */
	UPROPERTY(VisibleAnywhere, Category = "Parts")
	TObjectPtr<UStaticMeshComponent> Window;

	/** Самото стъкло пред картината: по него са отблясъците от лампите вътре. */
	UPROPERTY(VisibleAnywhere, Category = "Parts")
	TObjectPtr<UStaticMeshComponent> Glass;

	/** Бутилките, кабелите, лампичките. */
	UPROPERTY(VisibleAnywhere, Category = "Parts")
	TObjectPtr<UStaticMeshComponent> Services;

	UPROPERTY(VisibleAnywhere, Category = "Parts")
	TArray<TObjectPtr<UStaticMeshComponent>> Cracks;

	UPROPERTY(VisibleAnywhere, Category = "Parts")
	TObjectPtr<USceneComponent> Terminal;

	UPROPERTY(VisibleAnywhere, Category = "Parts")
	TObjectPtr<UStaticMeshComponent> TerminalBody;

	UPROPERTY(VisibleAnywhere, Category = "Parts")
	TArray<TObjectPtr<UStaticMeshComponent>> Seats;

	/** Разкопчаните колани на празните седалки. */
	UPROPERTY(VisibleAnywhere, Category = "Parts")
	TArray<TObjectPtr<UStaticMeshComponent>> LooseBelts;

	/** Коланите на героя: ляв, десен. Нулата им е дръжката, която ръката стиска. */
	UPROPERTY(VisibleAnywhere, Category = "Parts")
	TArray<TObjectPtr<UStaticMeshComponent>> Belts;

	/** Дръжката на левия колан, обърната: лявата ръка я хваща с гърба към очите. */
	UPROPERTY(VisibleAnywhere, Category = "Parts")
	TObjectPtr<USceneComponent> LeftHold;

	UPROPERTY(VisibleAnywhere, Category = "Parts")
	TObjectPtr<UStaticMeshComponent> LeverBox;

	UPROPERTY(VisibleAnywhere, Category = "Parts")
	TObjectPtr<USceneComponent> LeverPivot;

	UPROPERTY(VisibleAnywhere, Category = "Parts")
	TObjectPtr<UStaticMeshComponent> Lever;

	UPROPERTY(VisibleAnywhere, Category = "Parts")
	TObjectPtr<ULabelComponent> LeverPlate;

	/** Седалката и ръчката. */
	UPROPERTY(VisibleAnywhere, Category = "Parts")
	TArray<TObjectPtr<UBoxComponent>> Grips;

	UPROPERTY(VisibleAnywhere, Category = "Light")
	TObjectPtr<UPointLightComponent> RoomLight;

	UPROPERTY(VisibleAnywhere, Category = "Light")
	TObjectPtr<UPointLightComponent> RedLight;

	/** Светлината, която влиза през илюминатора. */
	UPROPERTY(VisibleAnywhere, Category = "Light")
	TObjectPtr<UPointLightComponent> WindowLight;

private:
	ANereyCharacter* GetHero() const;
	void SetStage(EStage NewStage);
	void Launch();
	void SilenceSubmarine();
	void UpdateSeat(float DeltaTime);
	void UpdateLaunch(float DeltaTime);
	void UpdateEvents(float From, float To);
	void UpdateWindow();
	void UpdateLights(float DeltaTime);
	void UpdateSilence(float DeltaTime);
	/** Показалецът отива на натиснатото копче и чак тогава то щраква. */
	void UpdateFinger(float DeltaTime);
	/** Ръцете: коланите, ръчката, после пак коланите. */
	void UpdateHands();
	void UpdateLoops(float DeltaTime);
	void Say(const FText& Text, float Seconds);
	void Play(USoundBase* Sound, float Volume = 1.f, float Pitch = 1.f);
	FVector GetSeatedPlace(const ANereyCharacter& Player) const;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> WindowLook;

	TWeakObjectPtr<ANereyCharacter> User;
	EStage Stage = EStage::Waiting;
	float StageTime = 0.f;
	float Time = 0.f;
	float SilenceTime = 0.f;
	float SayTime = 0.f;
	float CreakTime = 0.f;
	float TickTime = 0.f;
	float LeverShown = 0.f;
	/** Мигането на лампите след удара. */
	float FlickerTime = 0.f;
	FVector SitFrom = FVector::ZeroVector;
	/** Копчетата, към които пръстът още посяга. */
	TArray<int32> PressQueue;
	float PressTime = 0.f;
	float BreathShown = 0.f;
	float WaterShown = 0.f;
	float OceanShown = 0.f;
	bool bBuckled = false;
	/** От запис: изстрелването тръгва, щом играта започне. */
	bool bLaunchWhenPlaying = false;
};
