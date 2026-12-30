#pragma once

#include "Components/SceneComponent.h"
#include "Player/HandSway.h"
#include "HeldItemComponent.generated.h"

class UArmRigComponent;
class UItemDefinition;
class UPointLightComponent;
class UStaticMeshComponent;

/**
 * Предмет в дясната ръка. Работи за всеки предмет с попълнено Hold в UItemDefinition.
 * Ръката е отделен модел в позата за този предмет (make_arm.py --hold), нулата му е средата на предмета.
 */
UCLASS(ClassGroup = (Nerey))
class NEREY_API UHeldItemComponent : public USceneComponent
{
	GENERATED_BODY()

public:
	UHeldItemComponent();

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	/** Може ли този предмет да се държи. */
	static bool CanHold(const UItemDefinition* Item);

	/** Вдига предмета пред очите. Ако в ръката има друг, първо го прибира. */
	void Hold(UItemDefinition* Item);
	void PutAway() { Wanted = nullptr; }

	/** Вика се на всеки кадър, докато играчът държи бутона за гледане отблизо. */
	void Inspect() { bInspectAsked = true; }
	/** Върти предмета, докато е близо: X го обръща към гърба, Y го накланя. В градуси. */
	void AddTilt(const FVector2D& Delta);

	/** true: играчът иска предмета в ръката, дори в момента да е свалена заради часовника. */
	bool IsHolding() const { return Wanted != nullptr; }
	/** true: предметът е близо и мишката върти него, а не погледа. */
	bool IsInspecting() const { return bInspecting; }
	/** 0: ръката е свалена, 1: предметът е пред очите. */
	float GetRaise() const;
	/** 0: както се носи, 1: отблизо. */
	float GetClose() const;
	/** Ъгъл на камерата, когато предметът е близо. */
	float GetCloseViewAngle() const;
	float GetTwist() const { return ShownTilt.X; }

	UStaticMeshComponent* GetItemPart() const { return ItemPart; }
	/** Ръката, която държи предмета: новата с кости или старият твърд модел. */
	const UPrimitiveComponent* GetArmPart() const;
	const UArmRigComponent* GetGlove() const { return Glove; }

	/** Предметите, които вече са били в ръката: бележката към тях се показва само първия път. */
	TArray<FSoftObjectPath> HeldBefore;

protected:
	virtual void BeginPlay() override;

	/** Същото смаляване като при часовника: на екрана не личи, а ръката не стига до стените. */
	UPROPERTY(EditDefaultsOnly, Category = "Hold")
	float ViewShare = 0.72f;

	/** Откъде идва ръката, спрямо камерата. */
	UPROPERTY(EditDefaultsOnly, Category = "Hold")
	FVector LoweredLocation = FVector(20.0, 17.0, -36.0);

	UPROPERTY(EditDefaultsOnly, Category = "Hold")
	FRotator LoweredRotation = FRotator(-38.0, -14.0, 22.0);

	/** Колко се обръща предметът: към гърба и на другата страна. */
	UPROPERTY(EditDefaultsOnly, Category = "Hold")
	FVector2D TwistRange = FVector2D(-75.0, 165.0);

	UPROPERTY(EditDefaultsOnly, Category = "Hold")
	float TiltRange = 38.f;

	/** Едва доловима светлина, колкото буквите да се четат и на тъмно. */
	UPROPERTY(EditDefaultsOnly, Category = "Hold")
	float EyeLightIntensity = 0.035f;

	/** Лявата ръка я огрява часовникът. Тази е със същата кожа и без светлина изглежда много по-тъмна. */
	UPROPERTY(EditDefaultsOnly, Category = "Hold")
	float HandLightIntensity = 0.13f;

private:
	UStaticMeshComponent* MakePart(bool bItem);
	UPointLightComponent* MakeLight();
	void SetItem(UItemDefinition* Item);
	void ShowParts(bool bShow);
	void UpdatePose(float DeltaTime);
	/** Свободна ли е дясната ръка: часовникът, лостовете и екраните са с предимство. */
	bool IsFree() const;

	UPROPERTY(Transient)
	TObjectPtr<UItemDefinition> Wanted;

	UPROPERTY(Transient)
	TObjectPtr<UItemDefinition> Shown;

	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> ItemPart;

	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> ArmPart;

	UPROPERTY(Transient)
	TObjectPtr<UArmRigComponent> Glove;

	UPROPERTY(Transient)
	TObjectPtr<UPointLightComponent> EyeLight;

	UPROPERTY(Transient)
	TObjectPtr<UPointLightComponent> HandLight;

	FHandSway Sway;
	FVector2D Tilt = FVector2D::ZeroVector;
	FVector2D ShownTilt = FVector2D::ZeroVector;
	float RaiseAlpha = 0.f;
	float CloseAlpha = 0.f;
	bool bInspectAsked = false;
	bool bInspecting = false;
};
