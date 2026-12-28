#pragma once

#include "GameFramework/Actor.h"
#include "World/OuterSea.h"
#include "CameraScreen.generated.h"

class ULabelComponent;
class UMaterialInstanceDynamic;

/** Голям екран с картина от външните камери. Буди сцената отвън само докато играчът е до него. Общ е за загадки 7 и 8. */
UCLASS()
class NEREY_API ACameraScreen : public AActor
{
	GENERATED_BODY()

public:
	ACameraScreen();

	virtual void Tick(float DeltaTime) override;

	AOuterSea* GetSea() const { return Sea; }
	/** Играчът е достатъчно близо и екранът показва живо. */
	bool IsLive() const { return bLive; }
	/** 1: чиста картина, 0: сигналът е прекъснал за миг. */
	float GetSignal() const { return Signal; }
	/** Прекъсва сигнала за малко, например при удар. */
	void Disturb(float Seconds) { DropTime = FMath::Max(DropTime, Seconds); }

protected:
	virtual void BeginPlay() override;

	UPROPERTY(EditInstanceOnly, Category = "Camera")
	TObjectPtr<AOuterSea> Sea;

	/** Оттук нататък екранът спи. */
	UPROPERTY(EditAnywhere, Category = "Camera")
	float LiveDistance = 480.f;

	/** На мостика се вижда и скоростта. */
	UPROPERTY(EditAnywhere, Category = "Camera")
	bool bShowSpeed = false;

	/** Датата в играта: патрулът започва на 15.10, а денят е 71-ви. */
	UPROPERTY(EditAnywhere, Category = "Camera")
	FText Date;

	/** Лицето е по +X, а нулата е средата на картината. */
	UPROPERTY(VisibleAnywhere, Category = "Parts")
	TObjectPtr<UStaticMeshComponent> Glass;

	UPROPERTY(VisibleAnywhere, Category = "Parts")
	TObjectPtr<ULabelComponent> NameLabel;

	UPROPERTY(VisibleAnywhere, Category = "Parts")
	TObjectPtr<ULabelComponent> DateLabel;

	UPROPERTY(VisibleAnywhere, Category = "Parts")
	TObjectPtr<ULabelComponent> DepthLabel;

	UPROPERTY(VisibleAnywhere, Category = "Parts")
	TObjectPtr<ULabelComponent> SpeedLabel;

private:
	bool IsPlayerNear() const;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> Material;

	float Signal = 0.f;
	float DropTime = 0.f;
	float NextDrop = 9.f;
	bool bLive = false;
};
