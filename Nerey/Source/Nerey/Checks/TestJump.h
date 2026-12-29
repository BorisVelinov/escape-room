#pragma once

#include "CoreMinimal.h"

#if !UE_BUILD_SHIPPING

class ANereyPlayerController;

/** Бърз достъп до загадка 9 и до краищата, за да не се играят 60 минути. Няма го в готовата игра (Shipping). */
namespace TestJump
{
	struct FPlace
	{
		const TCHAR* Name;
		FText Title;
	};

	/** Името е и опция при отваряне на нивото: Jump=Good. */
	extern const TCHAR* Option;
	const TArray<FPlace>& GetPlaces();
	/** Нивото е току-що отворено: решава каквото трябва и слага героя на мястото. false: няма такова място. */
	bool Go(ANereyPlayerController& Player, const FString& Name);
}

#endif
