#pragma once

#include "Core/Saveable.h"
#include "GameFramework/Actor.h"
#include "Puzzles/BallastRule.h"
#include "OuterSea.generated.h"

class ASeaSurface;
class UInstancedStaticMeshComponent;
class UPointLightComponent;
class USceneCaptureComponent2D;
class USeaParticles;
class USpotLightComponent;
class UStaticMeshComponent;
class UTextureRenderTarget2D;

/** Външните камери. Първите две са на загадка 7, другите три на мостика. */
enum class EOuterCamera : uint8 { Deck, Sea, Bow, Stern, Tower };

/**
 * Истинската сцена отвън: корпусът, водата, дъното и ракетите. Стои далеч под нивото и работи само докато някой екран я гледа.
 * Обща система: загадка 7 пуска ракетите, а загадка 8 мести подводницата със SetBoat. Дъното и скалите (FSeaMap) се зареждат само около нея.
 * Мерките са и в Tools/models/ballast_layout.py.
 * Нулата е мястото на подводницата в началото, в осите на нивото: +X е към носа, 1:1.
 */
UCLASS()
class NEREY_API AOuterSea : public AActor, public ISaveable
{
	GENERATED_BODY()

public:
	AOuterSea();

	virtual void Tick(float DeltaTime) override;
	virtual void SaveState(FActorRecord& Record) const override;
	virtual void LoadState(const FActorRecord& Record) override;

	/** Екранът го вика на всеки кадър, докато играчът е до него. Спре ли, сцената заспива. */
	void Watch();
	bool IsAwake() const { return bAwake; }

	/**
	 * Гледа право от окото на героя през илюминатора на капсулата (загадка 9), на всеки кадър и с размера на екрана.
	 * Eyes е в осите на сцената. Surface: вместо подводницата се вижда повърхността, а Eyes е спрямо водата.
	 */
	void WatchFrom(const FTransform& Eyes, float Angle, const FIntPoint& Size, ASeaSurface* Surface);
	/** 0 до 1: колко силно прожекторите осветяват корпуса. Самите лампи остават светли. */
	void DimHull(float Share);
	UTextureRenderTarget2D* GetWindowPicture() const { return WindowPicture; }

	void SetCamera(EOuterCamera Camera) { Shown = Camera; }
	EOuterCamera GetCamera() const { return Shown; }
	static FText GetCameraName(EOuterCamera Camera);
	/** Суров цвят, а в четвъртия канал е разстоянието в сантиметри. */
	UTextureRenderTarget2D* GetPicture() const { return Picture; }

	/** Ракетата е освободена. Веднага се помни къде ще легне. */
	void Launch(int32 Missile);
	/** Докъде е стигнала последната освободена ракета, в секунди по FReleaseTimeline. */
	void SetReleaseTime(float Time) { ReleaseTime = Time; }
	/** Всичко освободено вече лежи на дъното. */
	void FinishRelease() { ReleaseTime = FReleaseTimeline::End; }

	/** Къде е ракетата толкова секунди след освобождаването, в осите на сцената. */
	FTransform GetMissilePose(int32 Missile, float Time) const;
	bool IsLaunched(int32 Missile) const { return Rests[Missile - 1].bLaunched; }
	FVector GetRest(int32 Missile) const { return Rests[Missile - 1].Place; }

	/** Мести подводницата в сцената. Наклонът идва отделно, от UHullSubsystem. */
	void SetBoat(const FTransform& Pose) { Boat = Pose; }
	const FTransform& GetBoat() const { return Boat; }
	/** Метри в секунда: според тях се върти винтът. */
	void SetSpeed(double MetersPerSecond) { Speed = MetersPerSecond; }
	double GetSpeed() const { return Speed; }
	/** -1 до 1: рулът на кърмата. */
	void SetRudder(double Share) { RudderShare = Share; }
	/** Корпусът е опрял в скала тук (сантиметри, в осите на сцената): вдига се тиня. */
	void StrikeRock(const FVector2D& Place);
	int32 GetRockCount() const;
	int32 GetFloorCount() const;
	/** Хоризонтално разстояние до най-близката ракета на дъното, в километри. */
	double GetDistanceToMissilesKm() const;
	/** Дълбочината на подводницата в метри. */
	int32 GetDepth() const;

	USceneCaptureComponent2D* GetEye() const { return Eye; }

protected:
	virtual void BeginPlay() override;

	/** Толкова картини в секунда дава камерата. */
	UPROPERTY(EditAnywhere, Category = "Camera")
	float PictureRate = 25.f;

	UPROPERTY(EditAnywhere, Category = "Camera")
	FIntPoint PictureSize = FIntPoint(960, 540);

	UPROPERTY(VisibleAnywhere, Category = "Parts")
	TObjectPtr<UStaticMeshComponent> Seabed;

	/** Дъното по пътя: еднакви парчета, само тези около подводницата. */
	UPROPERTY(VisibleAnywhere, Category = "Parts")
	TObjectPtr<UInstancedStaticMeshComponent> SeaFloor;

	/** Скалите от FSeaMap, които са достатъчно близо, за да се видят. */
	UPROPERTY(VisibleAnywhere, Category = "Parts")
	TArray<TObjectPtr<UInstancedStaticMeshComponent>> Cliffs;

	UPROPERTY(VisibleAnywhere, Category = "Parts")
	TObjectPtr<UStaticMeshComponent> Propeller;

	/** Неподвижните стабилизатори на кърмата. */
	UPROPERTY(VisibleAnywhere, Category = "Parts")
	TObjectPtr<UStaticMeshComponent> Tail;

	UPROPERTY(VisibleAnywhere, Category = "Parts")
	TObjectPtr<UStaticMeshComponent> Rudder;

	/** Всичко, което се накланя с корпуса. */
	UPROPERTY(VisibleAnywhere, Category = "Parts")
	TObjectPtr<USceneComponent> Hull;

	UPROPERTY(VisibleAnywhere, Category = "Parts")
	TObjectPtr<UStaticMeshComponent> HullShape;

	UPROPERTY(VisibleAnywhere, Category = "Parts")
	TArray<TObjectPtr<UStaticMeshComponent>> Lids;

	UPROPERTY(VisibleAnywhere, Category = "Parts")
	TArray<TObjectPtr<UStaticMeshComponent>> Missiles;

	/** Палуба, дъно откъм левия борд, дъно откъм десния борд, нос, кърма, кула. */
	UPROPERTY(VisibleAnywhere, Category = "Camera")
	TArray<TObjectPtr<USceneComponent>> Mounts;

	/** Прожекторите до камерите, в същия ред. */
	UPROPERTY(VisibleAnywhere, Category = "Camera")
	TArray<TObjectPtr<USpotLightComponent>> Floodlights;

	/** Вторият прожектор на камерите от мостика: свети към дъното под корпуса. */
	UPROPERTY(VisibleAnywhere, Category = "Camera")
	TArray<TObjectPtr<USpotLightComponent>> KeelLights;

	/** Прожекторите по палубата и светещите им стъкла: виждат се само от капсулата. */
	UPROPERTY(VisibleAnywhere, Category = "Escape")
	TArray<TObjectPtr<UPointLightComponent>> HullLights;

	UPROPERTY(VisibleAnywhere, Category = "Escape")
	TArray<TObjectPtr<UStaticMeshComponent>> HullLamps;

	/** Отвореният люк на кулата, парапетите, люковете и шевовете: виждат се само от капсулата. */
	UPROPERTY(VisibleAnywhere, Category = "Escape")
	TObjectPtr<UStaticMeshComponent> Detail;

	/** Червената светлина от празното гнездо на капсулата. */
	UPROPERTY(VisibleAnywhere, Category = "Escape")
	TObjectPtr<UPointLightComponent> MouthLight;

	/** Слаба лампа до самите шахти. */
	UPROPERTY(VisibleAnywhere, Category = "Camera")
	TArray<TObjectPtr<USpotLightComponent>> DeckLights;

	UPROPERTY(VisibleAnywhere, Category = "Camera")
	TObjectPtr<USceneCaptureComponent2D> Eye;

	UPROPERTY(VisibleAnywhere, Category = "Water")
	TObjectPtr<USeaParticles> Snow;

	UPROPERTY(VisibleAnywhere, Category = "Water")
	TObjectPtr<USeaParticles> Bubbles;

	UPROPERTY(VisibleAnywhere, Category = "Water")
	TObjectPtr<USeaParticles> Silt;

	UPROPERTY(VisibleAnywhere, Category = "Water")
	TObjectPtr<USeaParticles> Wake;

private:
	struct FRest
	{
		bool bLaunched = false;
		FVector Place = FVector::ZeroVector;
		double Yaw = 0.0;
	};

	void SetAwake(bool bNewAwake);
	void ArrangeHull(const FQuat& Tilt);
	void Arrange();
	/** Сменя парчетата дъно и скалите, когато подводницата се е преместила. */
	void LoadAround();
	/** Обективът се затваря, когато скала е близо пред прожектора: иначе тя прегаря. */
	void UpdateIris();
	int32 GetMount() const;

	UPROPERTY(Transient)
	TObjectPtr<UTextureRenderTarget2D> Picture;

	UPROPERTY(Transient)
	TObjectPtr<UTextureRenderTarget2D> WindowPicture;

	bool bFromCapsule = false;
	FTransform Boat;
	FRest Rests[FBallastRule::MissileCount];
	int32 LastMissile = 0;
	double Speed = 0.0;
	double RudderShare = 0.0;
	double PropellerAngle = 0.0;
	/** Къде е била подводницата при последното зареждане на дъното. */
	FVector2D LoadedAt = FVector2D(UE_BIG_NUMBER);
	FVector StrikePlace = FVector::ZeroVector;
	float StrikeTime = 1000.f;
	float Iris = 1.f;
	int32 IrisMount = INDEX_NONE;
	float ReleaseTime = FReleaseTimeline::End;
	EOuterCamera Shown = EOuterCamera::Deck;
	uint64 WatchFrame = 0;
	float PictureTime = 0.f;
	float WaterTime = 0.f;
	bool bAwake = false;
};
