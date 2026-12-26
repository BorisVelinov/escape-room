#pragma once

#include "Core/NereyUserSettings.h"
#include "Misc/CommandLine.h"
#include "Misc/CoreDelegates.h"
#include "Misc/Parse.h"
#include "Nerey.h"
#include "Player/NereyPlayerController.h"

/**
 * Тестовете винаги вървят на „Висока“, за да се сравняват числата. С -NereyGraphics=0..3 е друго ниво.
 * Unreal записва настройките при затваряне, затова тогава се връща нивото на автора.
 */
inline void ApplyGraphicsParam(ANereyPlayerController& Player)
{
	UNereyUserSettings& Settings = UNereyUserSettings::Get();
	static bool bRemembered = false;
	if (!bRemembered)
	{
		bRemembered = true;
		FCoreDelegates::OnEnginePreExit.AddLambda([Before = Settings.GetGraphicsLevel()]
		{
			UNereyUserSettings::Get().SetGraphicsLevel(Before);
			UNereyUserSettings::Get().SaveSettings();
		});
	}
	int32 Level = static_cast<int32>(EGraphicsLevel::High);
	FParse::Value(FCommandLine::Get(), TEXT("NereyGraphics="), Level);
	Settings.SetGraphicsLevel(static_cast<EGraphicsLevel>(FMath::Clamp(Level, 0, 3)));
	Settings.ApplyNonResolutionSettings();
	Player.ApplySettings();
	UE_LOG(LogNerey, Display, TEXT("Graphics level: %d"), static_cast<int32>(Settings.GetGraphicsLevel()));
}
