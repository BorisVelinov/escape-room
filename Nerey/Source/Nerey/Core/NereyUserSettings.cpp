#include "Core/NereyUserSettings.h"

#include "AudioDevice.h"
#include "Core/NereySettings.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "HAL/IConsoleManager.h"
#include "Kismet/KismetMaterialLibrary.h"
#include "Materials/MaterialParameterCollection.h"

#define LOCTEXT_NAMESPACE "Nerey"

UNereyUserSettings& UNereyUserSettings::Get()
{
	UNereyUserSettings* Settings = GEngine ? Cast<UNereyUserSettings>(GEngine->GetGameUserSettings()) : nullptr;
	return Settings ? *Settings : *GetMutableDefault<UNereyUserSettings>();
}

void UNereyUserSettings::SetGraphicsLevel(EGraphicsLevel Level)
{
	GraphicsLevel = static_cast<int32>(Level);
	Scalability::FQualityLevels& Quality = ScalabilityQuality;
	// Lumen остава и на ниско: без него сенките в отсеците са напълно черни.
	switch (Level)
	{
	case EGraphicsLevel::Low:
		Quality.SetFromSingleQualityLevel(0);
		Quality.ResolutionQuality = 60.f;
		Quality.SetAntiAliasingQuality(1);
		Quality.SetShadowQuality(1);
		Quality.SetGlobalIlluminationQuality(1);
		Quality.SetTextureQuality(1);
		// На 0 облачетата не се осветяват и парата изглежда като черен дим.
		Quality.SetEffectsQuality(1);
		break;
	case EGraphicsLevel::Medium:
		Quality.SetFromSingleQualityLevel(1);
		Quality.ResolutionQuality = 67.f;
		Quality.SetAntiAliasingQuality(2);
		// Това ниво още има мъгла в лъчите.
		Quality.SetShadowQuality(2);
		break;
	case EGraphicsLevel::High:
		Quality.SetFromSingleQualityLevel(2);
		Quality.ResolutionQuality = 75.f;
		break;
	case EGraphicsLevel::Ultra:
		Quality.SetFromSingleQualityLevel(3);
		Quality.ResolutionQuality = 100.f;
		break;
	}
}

FText UNereyUserSettings::GetGraphicsName(EGraphicsLevel Level)
{
	switch (Level)
	{
	case EGraphicsLevel::Low: return LOCTEXT("GraphicsLow", "Ниска: за слаб компютър");
	case EGraphicsLevel::Medium: return LOCTEXT("GraphicsMedium", "Средна");
	case EGraphicsLevel::High: return LOCTEXT("GraphicsHigh", "Висока");
	default: return LOCTEXT("GraphicsUltra", "Най-висока: за силна видеокарта");
	}
}

int32 UNereyUserSettings::GetRenderHeight() const
{
	switch (GetGraphicsLevel())
	{
	case EGraphicsLevel::Low: return 900;
	case EGraphicsLevel::Medium: return 1080;
	case EGraphicsLevel::High: return GetDefault<UNereySettings>()->MaxRenderHeight;
	default: return 2160;
	}
}

void UNereyUserSettings::ApplyTo(UWorld& World)
{
	if (FAudioDeviceHandle Device = World.GetAudioDevice())
	{
		Device->SetTransientPrimaryVolume(FMath::Clamp(Volume, 0.f, 1.f));
	}
	if (UMaterialParameterCollection* Comfort = GetDefault<UNereySettings>()->ComfortParameters.LoadSynchronous())
	{
		UKismetMaterialLibrary::SetScalarParameterValue(&World, Comfort, TEXT("Flicker"), GetFlashShare());
	}
	if (IConsoleVariable* Fog = IConsoleManager::Get().FindConsoleVariable(TEXT("r.VolumetricFog")))
	{
		// Ниските сенки я изключват, а тя осветява въздуха и парата.
		Fog->Set(1, ECVF_SetByCode);
	}
	if (IConsoleVariable* Pool = IConsoleManager::Get().FindConsoleVariable(TEXT("r.Streaming.PoolSize")))
	{
		// Слабите видеокарти са с 4 GB.
		const EGraphicsLevel Level = GetGraphicsLevel();
		Pool->Set(Level == EGraphicsLevel::Low ? 1000 : Level == EGraphicsLevel::Medium ? 2000 : 3000, ECVF_SetByCode);
	}
}

#undef LOCTEXT_NAMESPACE
