#pragma once

#include "Components/AudioComponent.h"
#include "Engine/World.h"
#include "UObject/UObjectIterator.h"

/** Заглушава всичко, което звучи в този свят, без звуците на Keep: при откачането на капсулата, при взрива и накрая. */
inline void FadeWorldSounds(const UWorld* World, float Seconds, const AActor* Keep = nullptr)
{
	for (TObjectIterator<UAudioComponent> It; It; ++It)
	{
		if (It->GetWorld() == World && It->IsPlaying() && (!Keep || It->GetOwner() != Keep))
		{
			It->FadeOut(Seconds, 0.f);
		}
	}
}
