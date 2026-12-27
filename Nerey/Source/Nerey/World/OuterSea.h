#pragma once

#include "Core/Saveable.h"
#include "GameFramework/Actor.h"
#include "Puzzles/BallastRule.h"
#include "OuterSea.generated.h"

class UMaterialInterface;
class USceneCaptureComponent2D;
class USeaParticles;
class USpotLightComponent;
class UStaticMeshComponent;
class UTextureRenderTarget2D;

/** Външните камери. */
enum class EOuterCamera : uint8 { Deck, Sea };

/**
 * Истинската сцена отвън: корпусът, водата, дъното и ракетите. Стои далеч под нивото и работи само докато някой екран я гледа.
 * Обща система: загадка 7 пуска ракетите, а загадка 8 ще мести подводницата със SetBoat. Мерките са и в Tools/models/ballast_layout.py.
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

	void SetCamera(EOuterCamera Camera) { Shown = Camera; }
	EOuterCamera GetCamera() const { return Shown; }
	static FText GetCameraName(EOuterCamera Camera);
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

	/** Мътната вода: колкото по-далеч, толкова по-малко се вижда. */
	UPROPERTY(EditDefaultsOnly, Category = "Camera")
	TObjectPtr<UMaterialInterface> WaterMaterial;

	UPROPERTY(VisibleAnywhere, Category = "Parts")
	TObjectPtr<UStaticMeshComponent> Seabed;

	/** Всичко, което се накланя с корпуса. */
	UPROPERTY(VisibleAnywhere, Category = "Parts")
	TObjectPtr<USceneComponent> Hull;

	UPROPERTY(VisibleAnywhere, Category = "Parts")
	TObjectPtr<UStaticMeshComponent> HullShape;

	UPROPERTY(VisibleAnywhere, Category = "Parts")
	TArray<TObjectPtr<UStaticMeshComponent>> Lids;

	UPROPERTY(VisibleAnywhere, Category = "Parts")
	TArray<TObjectPtr<UStaticMeshComponent>> Missiles;

	/** Палуба, дъно откъм левия борд, дъно откъм десния борд. */
	UPROPERTY(VisibleAnywhere, Category = "Camera")
	TArray<TObjectPtr<USceneComponent>> Mounts;

	/** Прожекторите до камерите, в същия ред. */
	UPROPERTY(VisibleAnywhere, Category = "Camera")
	TArray<TObjectPtr<USpotLightComponent>> Floodlights;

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

private:
	struct FRest
	{
		bool bLaunched = false;
		FVector Place = FVector::ZeroVector;
		double Yaw = 0.0;
	};

	void SetAwake(bool bNewAwake);
	void Arrange();
	int32 GetMount() const;

	UPROPERTY(Transient)
	TObjectPtr<UTextureRenderTarget2D> Picture;

	FTransform Boat;
	FRest Rests[FBallastRule::MissileCount];
	int32 LastMissile = 0;
	float ReleaseTime = FReleaseTimeline::End;
	EOuterCamera Shown = EOuterCamera::Deck;
	uint64 WatchFrame = 0;
	float PictureTime = 0.f;
	float WaterTime = 0.f;
	bool bAwake = false;
};
