#pragma once

#include "CoreMinimal.h"

class AActor;
class UPointLightComponent;
class USceneComponent;
class UStaticMeshComponent;

/** Прости части за апаратите. Викат се само от конструктор. Истинските модели се слагат после в Blueprint. */
namespace ShapeParts
{
	enum class EShape : uint8 { Cube, Cylinder, Sphere };

	/** Size е в сантиметри. Може да се цели с мерника, но не спира играча. */
	UStaticMeshComponent* Make(AActor& Owner, FName Name, USceneComponent* Parent, const FVector& Center, const FVector& Size,
		EShape Shape = EShape::Cube, const FRotator& Rotation = FRotator::ZeroRotator);

	/** Слаба светлина на индикаторна лампичка, в началото угасена. */
	UPointLightComponent* MakeGlow(AActor& Owner, FName Name, USceneComponent* Parent, const FVector& Place, float Candelas, float Radius);
}
