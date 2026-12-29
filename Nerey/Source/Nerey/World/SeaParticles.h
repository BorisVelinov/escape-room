#pragma once

#include "Components/InstancedStaticMeshComponent.h"
#include "SeaParticles.generated.h"

/** Частиците пред външните камери. Местата се смятат направо от времето, затова нищо не върви, докато никой не гледа. */
UCLASS(ClassGroup = (Nerey))
class NEREY_API USeaParticles : public UInstancedStaticMeshComponent
{
	GENERATED_BODY()

public:
	USeaParticles();

	/** Дребни частици, които висят във водата около камерата. */
	void ShowSnow(const FVector& Eyes, float Time);
	/** Въздухът, с който ракетата е изтласкана. Time: секунди от изстрелването на въздуха. */
	void ShowBubbles(const FVector& Eyes, const FVector& Source, float Time);
	/** Облакът тиня от удара в дъното. */
	void ShowSilt(const FVector& Eyes, const FVector& Source, float Time);
	/** Следата от мехурчета зад винта. Forward: накъде върви подводницата, Speed в метри в секунда. */
	void ShowWake(const FVector& Eyes, const FVector& Source, const FVector& Forward, double Speed, float Time);
	/** Ореолите на лампите в мътната вода. Колкото по-далеч е лампата, толкова по-широк изглежда. */
	void ShowHalos(const FVector& Eyes, const TArray<FVector>& Lamps);
	void Clear();

private:
	void Put(const FVector& Eyes, const FVector& Place, double Width, float Density, float Seed);
	void Finish();

	TArray<FTransform> Places;
	TArray<FVector2f> Looks;
};
