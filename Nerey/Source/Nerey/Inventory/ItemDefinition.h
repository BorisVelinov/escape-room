#pragma once

#include "Engine/DataAsset.h"
#include "ItemDefinition.generated.h"

class UMaterialInterface;
class UStaticMesh;

/** Описание на предмет. Всеки предмет в играта е отделен Data Asset. */
UCLASS(BlueprintType)
class NEREY_API UItemDefinition : public UDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Item")
	FText DisplayName;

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

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Look")
	TObjectPtr<UStaticMesh> Mesh;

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
