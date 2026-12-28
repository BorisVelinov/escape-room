#pragma once

#include "Core/Saveable.h"
#include "Puzzles/PuzzleBase.h"
#include "Puzzles/SonarPicture.h"
#include "Puzzles/VoyageRule.h"
#include "HelmConsole.generated.h"

class ACameraScreen;
class AOuterSea;
class UAudioComponent;
class UBoxComponent;
class ULabelComponent;
class UMaterialInstanceDynamic;
class UPointLightComponent;
class UStaticMeshComponent;
class UTexture2D;

/** Всичко по пулта, което се хваща. */
enum class EHelmGrip : uint8 { WheelLeft, WheelRight, SpeedUp, SpeedDown, Lock, Camera, Count };

/**
 * Загадка 8: пултът на мостика. Щурвал, лост за скорост, сонар, три външни камери и лост „СПРИ И ЗАКЛЮЧИ КУРСА“.
 * Гледа по +X, нулата е на пода до гърба му. Играчът гледа към носа, затова +Y е наляво за него.
 * Самото пътуване е във FVoyage: върви и когато играчът е другаде.
 */
UCLASS()
class NEREY_API AHelmConsole : public APuzzleBase, public ISaveable
{
	GENERATED_BODY()

public:
	/** Толкова чака потвърждението под 3 км. */
	static constexpr float ConfirmTime = 10.f;
	/** Най-много толкова градуса се накланя корпусът при завой. */
	static constexpr double LeanAngle = 3.0;
	/** Ако ръката не може да стигне, лостът пак тръгва. */
	static constexpr float HandWait = 0.9f;

	AHelmConsole();

	virtual void Tick(float DeltaTime) override;
	virtual FText GetInteractionPrompt(const ANereyCharacter& Player, const UPrimitiveComponent* Part) const override;
	virtual void Interact(ANereyCharacter& Player, UPrimitiveComponent* Part) override;
	virtual void SaveState(FActorRecord& Record) const override;
	virtual void LoadState(const FActorRecord& Record) override;

	/** false: вече е в края си или пултът не слуша. */
	bool TurnWheel(int32 Way);
	bool MoveSpeed(int32 Way);
	/** Първо дръпване под 3 км само пита. true: курсът е заключен. */
	bool PullLock();
	bool IsConfirming() const { return ConfirmLeft > 0.f; }

	const FVoyage& GetVoyage() const { return Voyage; }
	/** Само за тестовете и за връщане от запис. */
	void PlaceBoat(const FVector2D& Place, double Yaw);

	/** По права линия от ракетите. След заключване не се мени. */
	double GetDistanceKm() const;
	/** Заключено е на поне 3 км: води към добрия край. Капсулата (загадка 9) пита тук. */
	bool IsSafe() const;
	/** Толкова пъти по 300 метра е напреднала по верния път. */
	int32 GetProgressMark() const { return FMath::FloorToInt32(Voyage.GetBest() / 300.0); }
	bool IsPathShown() const { return bPathShown; }
	const FSonarPicture& GetSonar() const { return Sonar; }
	/** Ръката още посяга към нещо натиснато. */
	bool IsReaching() const { return !Reaches.IsEmpty(); }
	/** Какво държи ръката: венецът на щурвала, лостът за скорост или заключването. */
	USceneComponent* GetHandle(EHelmGrip Grip) const;

	FText GetStatusText() const;
	FText GetDistanceText() const;
	static FText GetSpeedName(EBoatSpeed Speed);
	static FText GetWheelName(int32 Wheel);
	static FText GetDoneText();

	UPrimitiveComponent* GetGrip(EHelmGrip Grip) const;
	ACameraScreen* GetScreen() const { return Screen; }
	UStaticMeshComponent* GetSonarGlass() const { return SonarGlass; }

protected:
	virtual void BeginPlay() override;
	virtual void HandleRestored() override;

	/** Екранът с външните камери. Може да липсва: пътува се и без него. */
	UPROPERTY(EditInstanceOnly, Category = "Puzzle")
	TObjectPtr<ACameraScreen> Screen;

	UPROPERTY(EditDefaultsOnly, Category = "Sound")
	TObjectPtr<USoundBase> ButtonSound;

	UPROPERTY(EditDefaultsOnly, Category = "Sound")
	TObjectPtr<USoundBase> LeverSound;

	UPROPERTY(EditDefaultsOnly, Category = "Sound")
	TObjectPtr<USoundBase> WheelSound;

	UPROPERTY(EditDefaultsOnly, Category = "Sound")
	TObjectPtr<USoundBase> WrongSound;

	UPROPERTY(EditDefaultsOnly, Category = "Sound")
	TObjectPtr<USoundBase> PingSound;

	UPROPERTY(EditDefaultsOnly, Category = "Sound")
	TObjectPtr<USoundBase> HitSound;

	/** Тежкото изщракване на лоста за заключване. */
	UPROPERTY(EditDefaultsOnly, Category = "Sound")
	TObjectPtr<USoundBase> LockSound;

	UPROPERTY(EditDefaultsOnly, Category = "Sound")
	TObjectPtr<USoundBase> WarningSound;

	UPROPERTY(EditDefaultsOnly, Category = "Sound")
	TObjectPtr<USoundBase> DoneSound;

	/** Корпусът скърца при завой. */
	UPROPERTY(EditDefaultsOnly, Category = "Sound")
	TArray<TObjectPtr<USoundBase>> CreakSounds;

	/** Двигателите: силата и височината са според скоростта. */
	UPROPERTY(VisibleAnywhere, Category = "Sound")
	TObjectPtr<UAudioComponent> EngineLoop;

	/** Водата покрай корпуса: расте с квадрата на скоростта. */
	UPROPERTY(VisibleAnywhere, Category = "Sound")
	TObjectPtr<UAudioComponent> FlowLoop;

	UPROPERTY(VisibleAnywhere, Category = "Parts")
	TObjectPtr<UStaticMeshComponent> Desk;

	UPROPERTY(VisibleAnywhere, Category = "Parts")
	TObjectPtr<UStaticMeshComponent> Back;

	UPROPERTY(VisibleAnywhere, Category = "Parts")
	TObjectPtr<USceneComponent> WheelPivot;

	UPROPERTY(VisibleAnywhere, Category = "Parts")
	TArray<TObjectPtr<UStaticMeshComponent>> WheelParts;

	/** Местата по венеца, за които се хваща ръката. Две са: при следващото завъртане тя се премества. */
	UPROPERTY(VisibleAnywhere, Category = "Parts")
	TArray<TObjectPtr<USceneComponent>> WheelHolds;

	UPROPERTY(VisibleAnywhere, Category = "Parts")
	TObjectPtr<USceneComponent> SpeedPivot;

	UPROPERTY(VisibleAnywhere, Category = "Parts")
	TObjectPtr<UStaticMeshComponent> SpeedLever;

	UPROPERTY(VisibleAnywhere, Category = "Parts")
	TObjectPtr<USceneComponent> LockPivot;

	UPROPERTY(VisibleAnywhere, Category = "Parts")
	TObjectPtr<UStaticMeshComponent> LockLever;

	UPROPERTY(VisibleAnywhere, Category = "Parts")
	TObjectPtr<UStaticMeshComponent> CameraButton;

	/** Кръглият екран на сонара. Лицето е по +X. */
	UPROPERTY(VisibleAnywhere, Category = "Parts")
	TObjectPtr<UStaticMeshComponent> SonarGlass;

	/** Слаба лампа над лостовете: без нея в тъмното не се виждат. */
	UPROPERTY(VisibleAnywhere, Category = "Parts")
	TObjectPtr<UPointLightComponent> DeskLight;

	/** Светлината от сонара: проблясва с всеки импулс. */
	UPROPERTY(VisibleAnywhere, Category = "Parts")
	TObjectPtr<UPointLightComponent> SonarGlow;

	/** Светлината от екрана с камерите. */
	UPROPERTY(VisibleAnywhere, Category = "Parts")
	TObjectPtr<UPointLightComponent> ScreenGlow;

	/** Невидимите зони, в реда на EHelmGrip, без камерата. */
	UPROPERTY(VisibleAnywhere, Category = "Parts")
	TArray<TObjectPtr<UBoxComponent>> Grips;

	/** Разстояние, скорост, рул, състояние. */
	UPROPERTY(VisibleAnywhere, Category = "Parts")
	TObjectPtr<ULabelComponent> DistanceScreen;

	UPROPERTY(VisibleAnywhere, Category = "Parts")
	TObjectPtr<ULabelComponent> SpeedScreen;

	UPROPERTY(VisibleAnywhere, Category = "Parts")
	TObjectPtr<ULabelComponent> WheelScreen;

	UPROPERTY(VisibleAnywhere, Category = "Parts")
	TObjectPtr<ULabelComponent> StatusScreen;

	UPROPERTY(VisibleAnywhere, Category = "Parts")
	TArray<TObjectPtr<ULabelComponent>> Plates;

private:
	AOuterSea* GetSea() const;
	ANereyCharacter* GetHero() const;
	void NextCamera();
	/** Играчът стои до пулта и достатъчно близо встрани. */
	bool CanReach(const ANereyCharacter& Player, EHelmGrip Grip) const;
	/** Къде ще са щурвалът и лостът, когато всичко натиснато се изпълни. */
	int32 GetPlannedWheel() const;
	int32 GetPlannedSpeed() const;
	void GrabFor(EHelmGrip Grip);
	/** Ръката стига дръжката, мести я и посяга към следващото. */
	void UpdateHand(float DeltaTime);
	void UpdateVoyage(float DeltaTime);
	void UpdateHull(float DeltaTime);
	void UpdateSonar(float DeltaTime);
	void UpdateLook(float DeltaTime);
	void SendBoat();
	void UploadSonar();

	UPROPERTY(Transient)
	TObjectPtr<UTexture2D> SonarTexture;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> SonarMaterial;

	/** Който последно е пипал пулта. */
	TWeakObjectPtr<ANereyCharacter> Operator;
	FVoyage Voyage;
	FSonarPicture Sonar;
	/** Натиснатото, към което ръката още посяга. */
	TArray<EHelmGrip> Reaches;
	float ReachTime = 0.f;
	int32 Hold = 0;
	float PingAge = 0.f;
	float DrawTime = 0.f;
	float ConfirmLeft = 0.f;
	/** Разстоянието в мига на заключването. */
	double LockedKm = 0.0;
	/** Третата подсказка е дадена: линията остава до края. */
	bool bPathShown = false;
	float WheelShown = 0.f;
	float SpeedShown = 0.f;
	float LockShown = 0.f;
	float CreakTime = 0.f;
};
