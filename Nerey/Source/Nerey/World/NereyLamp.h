#pragma once

#include "GameFramework/Actor.h"
#include "Puzzles/PuzzleBase.h"
#include "NereyLamp.generated.h"

class UMaterialInstanceDynamic;
class UPointLightComponent;
class USpotLightComponent;
class UStaticMeshComponent;

/**
 * Лампа, която реагира на загадка. Обикновената светва при решение, аварийната угасва.
 * С BeamIntensity и SpinSpeed става сигнална: отражателят се върти и лъчът му обикаля стаята.
 */
UCLASS()
class NEREY_API ANereyLamp : public AActor, public IPuzzleReceiver
{
	GENERATED_BODY()

public:
	ANereyLamp();

	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void Tick(float DeltaTime) override;
	virtual void OnPuzzleResult(EPuzzleResult Result) override;
	virtual void OnPuzzleRestored() override;

	/** 0: угасена, 1: свети напълно. */
	float GetBrightness() const { return Brightness; }
	bool IsEmergency() const { return bEmergency; }

protected:
	virtual void BeginPlay() override;

	/** Аварийна лампа: свети, докато няма ток. */
	UPROPERTY(EditAnywhere, Category = "Lamp")
	bool bEmergency = false;

	UPROPERTY(EditAnywhere, Category = "Lamp")
	FLinearColor Color = FLinearColor(1.f, 0.93f, 0.8f);

	/** Сила в кандели. */
	UPROPERTY(EditAnywhere, Category = "Lamp")
	float Intensity = 12.f;

	/** Колко ярко изглежда самото стъкло. */
	UPROPERTY(EditAnywhere, Category = "Lamp")
	float GlassGlow = 12.f;

	/** Колко секунди след решението се включва или угасва: така лампите светват една след друга. */
	UPROPERTY(EditAnywhere, Category = "Lamp")
	float SolvedDelay = 0.f;

	/** Сила на въртящия се лъч в кандели. 0: няма лъч. */
	UPROPERTY(EditAnywhere, Category = "Beacon")
	float BeamIntensity = 0.f;

	/** Обороти в секунда. */
	UPROPERTY(EditAnywhere, Category = "Beacon")
	float SpinSpeed = 0.f;

	/** Светещата част. Материалът ѝ с име Glow се включва и изключва. */
	UPROPERTY(VisibleAnywhere, Category = "Lamp")
	TObjectPtr<UStaticMeshComponent> Glass;

	UPROPERTY(VisibleAnywhere, Category = "Lamp")
	TObjectPtr<UStaticMeshComponent> Housing;

	/** Прозрачен капак. */
	UPROPERTY(VisibleAnywhere, Category = "Lamp")
	TObjectPtr<UStaticMeshComponent> Cover;

	UPROPERTY(VisibleAnywhere, Category = "Beacon")
	TObjectPtr<USpotLightComponent> Beam;

	UPROPERTY(VisibleAnywhere, Category = "Lamp")
	TObjectPtr<UPointLightComponent> Light;

private:
	enum class EMode : uint8 { Steady, FlickerOut, FlashOut, TurnOn };

	void SetMode(EMode NewMode);
	void HandleSolved();
	void ApplyBrightness(float NewBrightness);

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> GlassMaterial;

	FTimerHandle SolvedTimer;
	EMode Mode = EMode::Steady;
	float ModeTime = 0.f;
	float NextFlickerTime = 0.f;
	float Brightness = 0.f;
};
