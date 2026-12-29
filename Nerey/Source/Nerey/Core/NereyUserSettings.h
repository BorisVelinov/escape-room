#pragma once

#include "GameFramework/GameUserSettings.h"
#include "NereyUserSettings.generated.h"

/** Ниво на графиката. High е изборът по подразбиране, мерен на RTX 4060. */
UENUM()
enum class EGraphicsLevel : uint8
{
	Low,
	Medium,
	High,
	Ultra
};

/** Настройките на играча. Пазят се в GameUserSettings.ini, а стойностите в началото са в Config/DefaultGameUserSettings.ini. */
UCLASS(config = GameUserSettings, configdonotcheckdefaults)
class NEREY_API UNereyUserSettings : public UGameUserSettings
{
	GENERATED_BODY()

public:
	static UNereyUserSettings& Get();

	/** Намалено мигане и тресене. */
	static bool IsCalm() { return Get().bCalm; }

	/** Каква част от трептенето, въртенето и тресенето остава. */
	static float GetFlashShare() { return IsCalm() ? 0.15f : 1.f; }

	EGraphicsLevel GetGraphicsLevel() const { return static_cast<EGraphicsLevel>(FMath::Clamp(GraphicsLevel, 0, 3)); }
	void SetGraphicsLevel(EGraphicsLevel Level);
	static FText GetGraphicsName(EGraphicsLevel Level);

	/** Най-много толкова реда се рисуват на това ниво. */
	int32 GetRenderHeight() const;

	/** Прилага звука и мигането върху този свят, а също и графиката. */
	void ApplyTo(UWorld& World);

	/** 0 до 1. */
	UPROPERTY(config)
	float Volume = 1.f;

	/** Множител за скоростта на мишката, 0.2 до 3. */
	UPROPERTY(config)
	float MouseSpeed = 1.f;

	UPROPERTY(config)
	bool bSubtitles = true;

	UPROPERTY(config)
	bool bCalm = false;

	/** Изстрелването на капсулата вече е гледано докрай: следващия път може да се прескочи. */
	UPROPERTY(config)
	bool bEscapeSeen = false;

private:
	UPROPERTY(config)
	int32 GraphicsLevel = 2;
};
