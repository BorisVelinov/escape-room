#include "World/EndZone.h"

#include "Core/NereyGameMode.h"
#include "Engine/World.h"
#include "Player/NereyCharacter.h"

void AEndZone::NotifyActorBeginOverlap(AActor* OtherActor)
{
	Super::NotifyActorBeginOverlap(OtherActor);
	ANereyGameMode* GameMode = GetWorld()->GetAuthGameMode<ANereyGameMode>();
	if (GameMode && OtherActor->IsA<ANereyCharacter>())
	{
		GameMode->FinishPrototype();
	}
}
