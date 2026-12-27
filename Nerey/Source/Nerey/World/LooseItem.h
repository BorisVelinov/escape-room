#pragma once

#include "GameFramework/Actor.h"
#include "LooseItem.generated.h"

class UStaticMeshComponent;

/** Дребен предмет, който тръгва, когато корпусът се наклони. Движи се само в своята кутия: никога не препречва пътя и не се губи. */
UCLASS()
class NEREY_API ALooseItem : public AActor
{
	GENERATED_BODY()

public:
	ALooseItem();

	virtual void Tick(float DeltaTime) override;
	/** Колко се е преместил от мястото си. */
	const FVector2D& GetOffset() const { return Offset; }

protected:
	virtual void BeginPlay() override;

	/** Дотук стига във всяка посока от мястото си, по осите на нивото. */
	UPROPERTY(EditAnywhere, Category = "Loose")
	FVector2D Range = FVector2D(30.0, 30.0);

	/** Под толкова градуса триенето го държи. */
	UPROPERTY(EditAnywhere, Category = "Loose")
	float HoldAngle = 2.5f;

	/** Виси от тавана на въже: люлее се и остава по отвеса, вместо да се плъзга. */
	UPROPERTY(EditAnywhere, Category = "Loose")
	bool bHanging = false;

	/** Радиус, ако се търкаля. 0: плъзга се. Оста му е по Z на модела. */
	UPROPERTY(EditAnywhere, Category = "Loose")
	float RollRadius = 0.f;

	/** При удар в края на пътя. */
	UPROPERTY(EditAnywhere, Category = "Loose")
	TObjectPtr<USoundBase> StopSound;

	UPROPERTY(VisibleAnywhere, Category = "Loose")
	TObjectPtr<UStaticMeshComponent> Shape;

private:
	FVector Home = FVector::ZeroVector;
	FQuat HomeTurn = FQuat::Identity;
	FVector2D Offset = FVector2D::ZeroVector;
	FVector2D Speed = FVector2D::ZeroVector;
};
