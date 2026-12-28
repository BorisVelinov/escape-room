#pragma once

#include "Core/Saveable.h"
#include "Puzzles/BallastRule.h"
#include "Puzzles/PuzzleBase.h"
#include "BallastConsole.generated.h"

class ACameraScreen;
class AOuterSea;
class UAudioComponent;
class UBoxComponent;
class ULabelComponent;
class UMaterialInstanceDynamic;
class UStaticMeshComponent;

/**
 * Загадка 7: пултът на баласта. Избира се ракета, лостът „ОСВОБОДИ“ се държи 3 секунди, а двете помпи изравняват наклона.
 * Гледа по +X, нулата е на пода до стената. Играчът гледа към носа, затова +Y (ляво за него) е левият борд.
 */
UCLASS()
class NEREY_API ABallastConsole : public APuzzleBase, public ISaveable
{
	GENERATED_BODY()

public:
	/** Толкова се държи лостът. */
	static constexpr float HoldTime = 3.f;
	/** Едно деление вода. */
	static constexpr float PumpTime = 2.f;
	static constexpr float EmergencyTime = 30.f;
	/** Толкова след освобождаването помпите се предават: играчът първо вижда защо. */
	static constexpr float EmergencyDelay = 6.f;
	/** Градуси за едно деление. Двата наклона по 2 деления заедно са около 6 градуса. */
	static constexpr double DegreesPerMark = 2.12;

	ABallastConsole();

	virtual void Tick(float DeltaTime) override;
	virtual FText GetInteractionPrompt(const ANereyCharacter& Player, const UPrimitiveComponent* Part) const override;
	virtual void Interact(ANereyCharacter& Player, UPrimitiveComponent* Part) override;
	virtual void SaveState(FActorRecord& Record) const override;
	virtual void LoadState(const FActorRecord& Record) override;

	/** false: вече е освободена. */
	bool SelectMissile(int32 Missile);
	/** Все едно лостът е държан докрай. false: няма избрана ракета, има наклон или предишната още пада. */
	bool ReleaseSelected();
	/** Пуска помпата с едно деление. Още натискания се помнят. false: стигнала е края си или върви аварийно изравняване. */
	bool StartPump(int32 Axis, int32 Way);

	const FBallastRule& GetRule() const { return Rule; }
	int32 GetSelected() const { return Selected; }
	/** Последната ракета още не е стигнала дъното. */
	bool IsReleasing() const { return ReleaseTime < FReleaseTimeline::End; }
	float GetReleaseTime() const { return ReleaseTime; }
	/** Водата се мести или ръката тъкмо посяга към помпа. */
	bool IsPumping() const { return !Orders[0].IsEmpty() || !Orders[1].IsEmpty() || !Reaches.IsEmpty(); }
	/** Ракетата вече е излязла от шахтата си. */
	bool IsShaftEmpty(int32 Missile) const { return Rule.Released.Contains(Missile) && (Rule.Released.Last() != Missile || ReleaseTime >= FReleaseTimeline::Free); }
	/** Около какво се върти лостът „ОСВОБОДИ“ и двата лоста на помпите. Дръжката е на 23 см над оста. */
	USceneComponent* GetReleasePivot() const { return ReleasePivot; }
	USceneComponent* GetPumpPivot(int32 Axis) const { return PumpPivots[Axis]; }
	bool IsEmergency() const { return EmergencyLeft > 0.f; }
	float GetEmergencyLeft() const { return EmergencyLeft; }
	/** Наклонът, който уредът показва: и между деленията. */
	FVector2D GetShownTilt() const;

	FText GetStatusText() const;
	FText GetTiltText() const;
	static FText GetDoneText();

	UPrimitiveComponent* GetMissileButton(int32 Missile) const;
	UPrimitiveComponent* GetReleaseGrip() const;
	/** Way +1: към носа или надясно. */
	UPrimitiveComponent* GetPumpGrip(int32 Axis, int32 Way) const;
	UPrimitiveComponent* GetCameraButton() const;
	ACameraScreen* GetScreen() const { return Screen; }

protected:
	virtual void BeginPlay() override;
	virtual void HandleRestored() override;

	/** Екранът с външните камери. Може да липсва: загадката се решава и без него. */
	UPROPERTY(EditInstanceOnly, Category = "Puzzle")
	TObjectPtr<ACameraScreen> Screen;

	UPROPERTY(EditDefaultsOnly, Category = "Sound")
	TObjectPtr<USoundBase> ButtonSound;

	UPROPERTY(EditDefaultsOnly, Category = "Sound")
	TObjectPtr<USoundBase> LeverSound;

	/** Дългото стържене, докато лостът „ОСВОБОДИ“ се дърпа, и тежкото щракване накрая. */
	UPROPERTY(EditDefaultsOnly, Category = "Sound")
	TObjectPtr<USoundBase> PullSound;

	UPROPERTY(EditDefaultsOnly, Category = "Sound")
	TObjectPtr<USoundBase> ReleaseSound;

	UPROPERTY(EditDefaultsOnly, Category = "Sound")
	TObjectPtr<USoundBase> WrongSound;

	/** Тежкият капак на шахтата. */
	UPROPERTY(EditDefaultsOnly, Category = "Sound")
	TObjectPtr<USoundBase> HatchSound;

	UPROPERTY(EditDefaultsOnly, Category = "Sound")
	TObjectPtr<USoundBase> AirSound;

	/** Глухият удар от дъното. */
	UPROPERTY(EditDefaultsOnly, Category = "Sound")
	TObjectPtr<USoundBase> ImpactSound;

	UPROPERTY(EditDefaultsOnly, Category = "Sound")
	TObjectPtr<USoundBase> EmergencySound;

	UPROPERTY(EditDefaultsOnly, Category = "Sound")
	TObjectPtr<USoundBase> DoneSound;

	/** Корпусът скърца, докато се накланя. */
	UPROPERTY(EditDefaultsOnly, Category = "Sound")
	TArray<TObjectPtr<USoundBase>> CreakSounds;

	UPROPERTY(VisibleAnywhere, Category = "Sound")
	TObjectPtr<UAudioComponent> PumpLoop;

	/** Водата, която тече по тръбите. */
	UPROPERTY(VisibleAnywhere, Category = "Sound")
	TObjectPtr<UAudioComponent> WaterLoop;

	UPROPERTY(VisibleAnywhere, Category = "Parts")
	TObjectPtr<UStaticMeshComponent> Body;

	/** Четирите бутона стоят като шахтите, гледани отгоре. */
	UPROPERTY(VisibleAnywhere, Category = "Parts")
	TArray<TObjectPtr<UStaticMeshComponent>> MissileButtons;

	UPROPERTY(VisibleAnywhere, Category = "Parts")
	TArray<TObjectPtr<UStaticMeshComponent>> MissileLamps;

	UPROPERTY(VisibleAnywhere, Category = "Parts")
	TObjectPtr<USceneComponent> ReleasePivot;

	UPROPERTY(VisibleAnywhere, Category = "Parts")
	TObjectPtr<UStaticMeshComponent> ReleaseLever;

	/** Нос–кърма и ляво–дясно. */
	UPROPERTY(VisibleAnywhere, Category = "Parts")
	TArray<TObjectPtr<USceneComponent>> PumpPivots;

	UPROPERTY(VisibleAnywhere, Category = "Parts")
	TArray<TObjectPtr<UStaticMeshComponent>> PumpLevers;

	/** Невидимите зони: лостът за ракетите, после по две на помпа (минус, плюс). */
	UPROPERTY(VisibleAnywhere, Category = "Parts")
	TArray<TObjectPtr<UBoxComponent>> Grips;

	UPROPERTY(VisibleAnywhere, Category = "Parts")
	TObjectPtr<UStaticMeshComponent> CameraButton;

	/** Кръгъл уред: точката отива към вдигнатата страна, а в средата е равновесието. */
	UPROPERTY(VisibleAnywhere, Category = "Parts")
	TObjectPtr<UStaticMeshComponent> TiltDial;

	UPROPERTY(VisibleAnywhere, Category = "Parts")
	TObjectPtr<UStaticMeshComponent> TiltPoint;

	UPROPERTY(VisibleAnywhere, Category = "Parts")
	TObjectPtr<ULabelComponent> StatusScreen;

	UPROPERTY(VisibleAnywhere, Category = "Parts")
	TObjectPtr<ULabelComponent> TiltScreen;

	/** Къде е водата на всяка помпа. */
	UPROPERTY(VisibleAnywhere, Category = "Parts")
	TArray<TObjectPtr<ULabelComponent>> PumpScreens;

	/** Табелите с постоянен текст. */
	UPROPERTY(VisibleAnywhere, Category = "Parts")
	TArray<TObjectPtr<ULabelComponent>> Plates;

private:
	AOuterSea* GetSea() const;
	ANereyCharacter* GetHero() const;
	bool CanReleaseNow() const;
	void UpdateRelease(float DeltaTime);
	void UpdatePumps(float DeltaTime);
	void UpdateEmergency(float DeltaTime);
	void UpdateLever(float DeltaTime);
	/** Ръката стига лоста на помпата, дърпа го и посяга към следващия. */
	void UpdateHand(float DeltaTime);
	bool IsHandReady(const USceneComponent* Pivot, float Waited) const;
	/** Играчът стои достатъчно близо встрани, за да стигне лоста. */
	bool CanReach(const ANereyCharacter& Player, const USceneComponent* Pivot) const;
	/** Къде ще е водата, когато всичко натиснато се изпълни. */
	int32 GetPlannedPump(int32 Axis) const;
	void UpdateHull(float DeltaTime);
	void UpdateLook(float DeltaTime);
	/** Наклоните са нула: записва играта или свършва загадката. */
	void HandleLevel();
	void ShowCamera(bool bSea);
	FVector2D GetShownPump() const;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UMaterialInstanceDynamic>> LampMaterials;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> PointMaterial;

	/** Който последно е пипал пулта. */
	TWeakObjectPtr<ANereyCharacter> Operator;
	FBallastRule Rule;
	int32 Selected = 0;
	float ReleaseTime = FReleaseTimeline::End;
	/** Вдигането на корпуса вече е в сметката. */
	bool bLifted = true;
	/** Играчът е сменил камерата сам: до следващата ракета тя е негова. */
	bool bOwnCamera = false;
	/** Натиснатите деления за всяка помпа, първото се изпълнява в момента. */
	TArray<int32> Orders[2];
	float PumpClock[2] = {};
	float EmergencyWait = 0.f;
	float EmergencyLeft = 0.f;
	/** Къде е бил наклонът, когато е започнало изравняването. */
	FVector2D EmergencyLift = FVector2D::ZeroVector;
	FVector2D EmergencyPump = FVector2D::ZeroVector;
	/** Колко се е държал лостът. */
	float Held = 0.f;
	bool bHolding = false;
	/** Откога ръката посяга към „ОСВОБОДИ“ и стиснала ли го е. */
	float GrabTime = 0.f;
	bool bPulling = false;
	/** Натиснатите помпи, към които ръката още посяга: X е помпата, Y посоката. */
	TArray<FIntPoint> Reaches;
	float ReachTime = 0.f;
	bool bSpent = false;
	float LeverShown[3] = {};
	float CreakTime = 0.f;
	/** Последно записан брой освободени ракети. */
	int32 SavedCount = 0;
};
