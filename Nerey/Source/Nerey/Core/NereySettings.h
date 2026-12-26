#pragma once

#include "Engine/DeveloperSettings.h"
#include "NereySettings.generated.h"

/**
 * Общи настройки на играта. Стойностите са в Config/DefaultGame.ini
 * (в редактора: Project Settings > Game > Нерей).
 */
UCLASS(config = Game, defaultconfig, meta = (DisplayName = "Нерей"))
class NEREY_API UNereySettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	/** Времето за цялата игра в минути. Това е ЕДИНСТВЕНОТО място, от което се сменя. */
	UPROPERTY(config, EditAnywhere, Category = "Таймер", meta = (ClampMin = "0.05"))
	float GameDurationMinutes = 60.f;

	/** Как изглеждат надписите в света (табели, бушони). */
	UPROPERTY(config, EditAnywhere, Category = "Надписи")
	TSoftClassPtr<class ULabelWidget> LabelWidgetClass;

	UPROPERTY(config, EditAnywhere, Category = "Надписи")
	TSoftObjectPtr<class UMaterialInterface> LabelMaterial;

	/** Общи числа за материалите: Flicker намалява мигането на екраните. */
	UPROPERTY(config, EditAnywhere, Category = "Образ")
	TSoftObjectPtr<class UMaterialParameterCollection> ComfortParameters;

	/** Най-много толкова реда се рисуват. На по-голям екран (например 4K) образът се уголемява, за да остане скоростта. */
	UPROPERTY(config, EditAnywhere, Category = "Образ", meta = (ClampMin = "720"))
	int32 MaxRenderHeight = 1200;

	virtual FName GetCategoryName() const override { return TEXT("Game"); }

	static double GetGameDurationSeconds() { return GetDefault<UNereySettings>()->GameDurationMinutes * 60.0; }
	static int32 GetGameDurationMinutes() { return FMath::RoundToInt32(GetDefault<UNereySettings>()->GameDurationMinutes); }
};
