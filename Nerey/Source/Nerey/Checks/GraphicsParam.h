#pragma once

#include "Core/NereyUserSettings.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Player/NereyPlayerController.h"

/** -NereyGraphics=0..3 към тест: това ниво на графиката, без да се записва в настройките на автора. */
inline void ApplyGraphicsParam(ANereyPlayerController& Player)
{
	int32 Level = 0;
	if (FParse::Value(FCommandLine::Get(), TEXT("NereyGraphics="), Level))
	{
		UNereyUserSettings& Settings = UNereyUserSettings::Get();
		Settings.SetGraphicsLevel(static_cast<EGraphicsLevel>(FMath::Clamp(Level, 0, 3)));
		Settings.ApplyNonResolutionSettings();
		Player.ApplySettings();
	}
}
