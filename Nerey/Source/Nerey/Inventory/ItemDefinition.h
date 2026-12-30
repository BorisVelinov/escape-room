#pragma once

#include "Engine/DataAsset.h"
#include "Player/ArmRigComponent.h"
#include "ItemDefinition.generated.h"

class UMaterialInterface;
class UStaticMesh;
class UTexture2D;

/** Как героят държи предмета в дясната си ръка. Местата са спрямо камерата, в сантиметри. */
USTRUCT(BlueprintType)
struct FHoldPose
{
	GENERATED_BODY()

	/** Ръката в позата за този предмет, с нула в средата му. Празно: предметът не се държи. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hold")
	TObjectPtr<UStaticMesh> Arm;

	/** Новата ръка с ръкавица: позата на пръстите. Rest: ползва се старият модел Arm. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hold")
	EHandPose Hand = EHandPose::Rest;

	/** Докато героят ходи с него. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hold")
	FVector Place = FVector(29.5, 13.0, -8.5);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hold")
	FRotator Turn = FRotator::ZeroRotator;

	/** Отблизо, с десния бутон на мишката. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hold")
	FVector ClosePlace = FVector(24.0, 0.0, 0.0);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hold")
	FRotator CloseTurn = FRotator::ZeroRotator;

	/** Обърнат с гърба към очите: предметът гледа напред, а лакътят слиза надолу, за да не го закрива ръката. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hold")
	FRotator BackTurn = FRotator::ZeroRotator;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hold")
	float CloseViewAngle = 54.f;

	/** Накъде е лакътят в осите на предмета: около тази ос се върти китката. Пише го make_arm.py --hold. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hold")
	FVector TwistAxis = FVector(0.0, 0.0, -1.0);

	/** Кратък субтитър, само първия път. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hold")
	FText Note;
};

/** Описание на предмет. Всеки предмет в играта е отделен Data Asset. */
UCLASS(BlueprintType)
class NEREY_API UItemDefinition : public UDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Item")
	FText DisplayName;

	/** Едно-две изречения в инвентара. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Item", meta = (MultiLine = true))
	FText Description;

	/** Видът на предмета, например Fuse. Загадките питат по него. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Item")
	FName Kind;

	/** Число, което загадката ползва. При бушон: амперите. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Item")
	int32 Value = 0;

	/** Надпис върху самия предмет. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Item")
	FText Label;

	/** Текст за четене, например дневник. Празно: предметът не се чете. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Item", meta = (MultiLine = true))
	FText Document;

	/** Предмет, който се гледа в ръката, а не на лист. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Item")
	FHoldPose Hold;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Look")
	TObjectPtr<UStaticMesh> Mesh;

	/** Картинката в инвентара. Прави се с теста Nerey.Icons. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Look")
	TObjectPtr<UTexture2D> Icon;

	/** Как е завъртян моделът на картинката. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Look")
	FRotator IconRotation = FRotator::ZeroRotator;

	/** Празно: предметът ползва материалите на самия модел. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Look")
	TObjectPtr<UMaterialInterface> Material;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Look")
	FVector MeshScale = FVector::OneVector;

	/** Разстояние от центъра до мястото на надписа, малко пред лицето (+X), в сантиметри. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Look")
	float LabelOffset = 0.f;

	double GetFrontOffset() const;
};
