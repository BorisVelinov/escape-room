#pragma once

#include "CoreMinimal.h"

/**
 * Изстрелването на капсулата по секунди, без зависимост от свят. Брои се от дръпването на ръчката до водната повърхност.
 * Местата са в сантиметри спрямо подводницата, в осите на AOuterSea: +X е към носа, Z = 0 е подът на средната палуба.
 */
struct NEREY_API FEscapeTimeline
{
	static constexpr int32 ClampCount = 4;
	/** Скобите се откачат една по една. */
	static constexpr float FirstClamp = 1.4f;
	static constexpr float ClampStep = 1.15f;
	/** Тласъкът, мехурчетата по стъклото и мигът, в който се вижда навън. */
	static constexpr float Boost = 6.2f;
	static constexpr float Clear = 11.f;
	/** Последните светлини на „Нерей“ са изчезнали: тъмнина и тишина. */
	static constexpr float Dark = 34.f;
	/** Очите се затварят, минава време и се отварят. */
	static constexpr float Blink = 41.f;
	static constexpr float Wake = 43.5f;
	static constexpr float WatchUp = 44.f;
	/** Часовникът показва 00:05 точно тогава и отброява до взрива. */
	static constexpr float LastCount = 45.f;
	static constexpr float CountSeconds = 5.f;
	static constexpr float Flash = LastCount + CountSeconds;
	static constexpr float Shock = Flash + 1.4f;
	/** Само при горчивия край: ракетите. */
	static constexpr float SecondFlash = Flash + 5.f;
	static constexpr float SecondShock = SecondFlash + 2.2f;
	/** Водата просветлява, капсулата изскача и водата се стича по стъклото. */
	static constexpr float Rise = 59.f;
	static constexpr float Breach = 71.f;
	static constexpr float Calm = 76.f;
	/** Радиото или дозиметърът, после думите за края. */
	static constexpr float Voice = 78.f;
	/** Гласът идва след сигнала от радиото. */
	static constexpr float Speech = Voice + 1.35f;
	static constexpr float Ending = 84.f;

	/** Накъде от пода на капсулата е средата на илюминатора, гледана от седалката: толкова градуса надолу. */
	static constexpr double WindowPitch = -27.5;

	/** Подът на капсулата в осите на подводницата. */
	static FVector GetPlace(float Time);
	/** Как е завъртяна, за да се вижда „Нерей“ през илюминатора. */
	static FQuat GetTurn(float Time);
	/** Метри от капсулата до средата на корпуса. */
	static double GetDistance(float Time);

	/** 0 до 1: колко от стъклото закриват мехурчетата. */
	static float GetFoam(float Time);
	/** 0: черна вода, 1: синя, точно под повърхността. */
	static float GetDaylight(float Time);
	/** 0 до 1: водата, която се стича по стъклото след изскачането. */
	static float GetRunoff(float Time);
	static bool IsAfloat(float Time) { return Time >= Breach; }
	/** 0 до 1: светлината на взрива долу. bSecond: на ракетите. */
	static float GetBlast(float Time, bool bBitter);
	/** 1: очите са отворени. */
	static float GetEyes(float Time);

	/** Колко щраквания в секунда дава дозиметърът при горчивия край. */
	static float GetTickRate(float Time);
};
