#include "Core/StorySubsystem.h"

#include "Nerey.h"

#define LOCTEXT_NAMESPACE "Nerey"

FText FStoryRules::GetPuzzleName(int32 Number)
{
	switch (Number)
	{
	case 1: return LOCTEXT("Puzzle1", "Електроотсек");
	case 2: return LOCTEXT("Puzzle2", "Капитанска каюта");
	case 3: return LOCTEXT("Puzzle3", "Коридор с пара");
	case 4: return LOCTEXT("Puzzle4", "Радиорубка");
	case 5: return LOCTEXT("Puzzle5", "Реактор");
	case 6: return LOCTEXT("Puzzle6", "Ракетен отсек");
	case 7: return LOCTEXT("Puzzle7", "Баласт");
	case 8: return LOCTEXT("Puzzle8", "Мостик");
	case 9: return LOCTEXT("Puzzle9", "Капсула");
	default: return FText::GetEmpty();
	}
}

#undef LOCTEXT_NAMESPACE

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
