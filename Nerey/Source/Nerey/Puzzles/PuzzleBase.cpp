#include "Puzzles/PuzzleBase.h"

#include "Core/StorySubsystem.h"
#include "Engine/World.h"
#include "Nerey.h"

void APuzzleBase::RestoreSolved()
{
	bSolved = true;
	HandleRestored();
	for (AActor* Actor : Receivers)
	{
		if (IPuzzleReceiver* Receiver = Cast<IPuzzleReceiver>(Actor))
		{
			Receiver->OnPuzzleRestored();
		}
	}
}

void APuzzleBase::ReportResult(EPuzzleResult Result)
{
	if (bSolved)
	{
		return;
	}
	bSolved = Result == EPuzzleResult::Solved;
	UE_LOG(LogNerey, Log, TEXT("%s: %s"), *GetName(), *UEnum::GetValueAsString(Result));

	for (AActor* Actor : Receivers)
	{
		if (IPuzzleReceiver* Receiver = Cast<IPuzzleReceiver>(Actor))
		{
			Receiver->OnPuzzleResult(Result);
		}
	}
	OnResult.Broadcast(Result);
	if (UStorySubsystem* Story = bSolved ? GetWorld()->GetSubsystem<UStorySubsystem>() : nullptr)
	{
		Story->CompletePuzzle(PuzzleNumber);
	}
}
