#pragma once

#include "GameFramework/Actor.h"
#include "Interaction/Interactable.h"
#include "TowerHatch.generated.h"

class ANereyCharacter;
class UBoxComponent;
class ULabelComponent;
class UMaterialInstanceDynamic;
class UPointLightComponent;
class USoundBase;
class UStaticMeshComponent;

/**
 * Един от шестте еднакви люка на площадката в кулата. Пет са блокирани и нищо не наказва пробата.
 * Зад люк 4 има вентил: държи се 5 секунди, докато налягането се изравни, и чак тогава се отваря и вътрешният люк към капсулата.
 * Гледа по +X към площадката, нулата е в средата на отвора, на лицето на стената.
 */
UCLASS()
class NEREY_API ATowerHatch : public AActor, public IInteractable
{
	GENERATED_BODY()

public:
	/** Толкова се държи вентилът. */
	static constexpr float EqualizeTime = 5.f;
	/** Толкова стои надписът „БЛОКИРАН“. */
	static constexpr float BlockedTime = 2.5f;

	enum class EState : uint8 { Closed, Lid, Valve, Inner, Open };

	ATowerHatch();

	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void Tick(float DeltaTime) override;
	virtual FText GetInteractionPrompt(const ANereyCharacter& Player, const UPrimitiveComponent* Part) const override;
	virtual void Interact(ANereyCharacter& Player, UPrimitiveComponent* Part) override;

	int32 GetNumber() const { return Number; }
	void SetNumber(int32 NewNumber) { Number = NewNumber; }
	bool IsRight() const;
	bool IsShowingBlocked() const { return BlockedLeft > 0.f; }
	EState GetState() const { return State; }
	bool IsOpen() const { return State == EState::Open; }
	bool IsPassing() const { return Passenger.IsValid(); }
	/** 0 до 1: колко е изравнено налягането. */
	float GetPressureShare() const { return Equalized / EqualizeTime; }

	/** Вентилът се върти само докато E е натиснат. Отделно от Tick, за да се тества. */
	void HoldValve(float DeltaTime);
	/** Колелото се завърта: блокираният само опира, верният се отваря. */
	void TurnWheel();
	/** Направо отворен, без звук: от запис и за бързия достъп при тестове. */
	void PlaceOpen();
	/** Капсулата затваря след играча. */
	void Shut();

	UPrimitiveComponent* GetWheelPart() const;
	UPrimitiveComponent* GetValvePart() const;
	UPrimitiveComponent* GetPassagePart() const;

protected:
	virtual void BeginPlay() override;

	UPROPERTY(EditAnywhere, Category = "Puzzle")
	int32 Number = 1;

	/** Къде стои героят отвън и вътре: сантиметри от люка, и колко под средата му е подът. */
	UPROPERTY(EditAnywhere, Category = "Puzzle")
	float OuterStep = 62.f;

	UPROPERTY(EditAnywhere, Category = "Puzzle")
	float InnerStep = 80.f;

	UPROPERTY(EditAnywhere, Category = "Puzzle")
	float FloorDrop = 108.f;

	UPROPERTY(EditDefaultsOnly, Category = "Sound")
	TObjectPtr<USoundBase> BlockedSound;

	UPROPERTY(EditDefaultsOnly, Category = "Sound")
	TObjectPtr<USoundBase> OpenSound;

	UPROPERTY(EditDefaultsOnly, Category = "Sound")
	TObjectPtr<USoundBase> ValveSound;

	UPROPERTY(EditDefaultsOnly, Category = "Sound")
	TObjectPtr<USoundBase> EqualSound;

	UPROPERTY(VisibleAnywhere, Category = "Parts")
	TObjectPtr<UStaticMeshComponent> Ring;

	UPROPERTY(VisibleAnywhere, Category = "Parts")
	TObjectPtr<USceneComponent> LidHinge;

	UPROPERTY(VisibleAnywhere, Category = "Parts")
	TObjectPtr<UStaticMeshComponent> Lid;

	UPROPERTY(VisibleAnywhere, Category = "Parts")
	TObjectPtr<USceneComponent> WheelPivot;

	UPROPERTY(VisibleAnywhere, Category = "Parts")
	TArray<TObjectPtr<UStaticMeshComponent>> WheelParts;

	/** Вътрешният люк, който влиза в капсулата. Само зад верния. */
	UPROPERTY(VisibleAnywhere, Category = "Parts")
	TObjectPtr<USceneComponent> InnerHinge;

	UPROPERTY(VisibleAnywhere, Category = "Parts")
	TObjectPtr<UStaticMeshComponent> InnerLid;

	UPROPERTY(VisibleAnywhere, Category = "Parts")
	TObjectPtr<USceneComponent> ValvePivot;

	UPROPERTY(VisibleAnywhere, Category = "Parts")
	TArray<TObjectPtr<UStaticMeshComponent>> ValveParts;

	/** Къде ръката хваща колелото и вентила. Въртят се заедно с нея, а не винаги с тях. */
	UPROPERTY(VisibleAnywhere, Category = "Parts")
	TArray<TObjectPtr<USceneComponent>> Holds;

	/** Невидимите зони: колелото, вентилът, самият отвор. */
	UPROPERTY(VisibleAnywhere, Category = "Parts")
	TArray<TObjectPtr<UBoxComponent>> Grips;

	UPROPERTY(VisibleAnywhere, Category = "Parts")
	TObjectPtr<ULabelComponent> NumberPlate;

	UPROPERTY(VisibleAnywhere, Category = "Parts")
	TObjectPtr<ULabelComponent> StatusPlate;

	UPROPERTY(VisibleAnywhere, Category = "Parts")
	TObjectPtr<UPointLightComponent> StatusGlow;

private:
	void SetState(EState NewState);
	void UpdateGrips();
	void UpdateHand(float DeltaTime);
	void PlaceHold(int32 Index, double Angle);
	void UpdateStatus();
	void UpdatePassage(float DeltaTime);
	bool IsInside(const ANereyCharacter& Player) const;

	TWeakObjectPtr<ANereyCharacter> User;
	TWeakObjectPtr<ANereyCharacter> Passenger;
	TArray<FVector> Path;
	float Walked = 0.f;
	EState State = EState::Closed;
	float StateTime = 0.f;
	float Equalized = 0.f;
	float BlockedLeft = 0.f;
	float LidShown = 0.f;
	float InnerShown = 0.f;
	float ValveSoundTime = 0.f;
	/** Натиснатото колело чака ръката да го стисне. */
	float ReachTime = -1.f;
	/** Колко се е завъртял вентилът, на дръпвания: ръката го върти, връща се и пак. */
	float ValveAngle = 0.f;
	float StrokeTime = 0.f;
	bool bShut = false;
};
