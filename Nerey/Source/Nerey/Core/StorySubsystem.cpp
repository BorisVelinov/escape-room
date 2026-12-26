#include "Core/StorySubsystem.h"

#include "Nerey.h"

void UStorySubsystem::CompletePuzzle(int32 Number)
{
	if (Number < 1 || Number > FStoryRules::PuzzleCount)
	{
		return;
	}
	Solved.Add(Number);
	const int32 Before = Progress;
	while (Solved.Contains(Progress + 1))
	{
		++Progress;
	}
	if (Progress != Before)
	{
		UE_LOG(LogNerey, Log, TEXT("Story progress: %d"), Progress);
		OnProgress.Broadcast(Progress);
	}
}
