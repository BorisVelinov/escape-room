#pragma once

#include "GameFramework/Actor.h"
#include "Puzzles/PuzzleBase.h"
#include "NereyLamp.generated.h"

class UMaterialInstanceDynamic;
class UPointLightComponent;
class UStaticMeshComponent;

/** Лампа, която реагира на загадка. Обикновената светва при решение, аварийната угасва. */
UCLASS()
class NEREY_API ANereyLamp : public AActor, public IPuzzleReceiver
{
	GENERATED_BODY()

public:
	ANereyLamp();

	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void Tick(float DeltaTime) override;
	virtual void OnPuzzleResult(EPuzzleResult Result) override;

	/** 0: угасена, 1: свети напълно. */
	float GetBrightness() const { return Brightness; }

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

	UPROPERTY(VisibleAnywhere, Category = "Lamp")
	TObjectPtr<UStaticMeshComponent> Glass;

	UPROPERTY(VisibleAnywhere, Category = "Lamp")
	TObjectPtr<UPointLightComponent> Light;

private:
	enum class EMode : uint8 { Steady, FlickerOut, FlashOut, TurnOn };

	void SetMode(EMode NewMode);
	void ApplyBrightness(float NewBrightness);

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> GlassMaterial;

	EMode Mode = EMode::Steady;
	float ModeTime = 0.f;
	float NextFlickerTime = 0.f;
	float Brightness = 0.f;
};
