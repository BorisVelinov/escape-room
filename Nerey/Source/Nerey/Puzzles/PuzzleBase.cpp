#include "Puzzles/PuzzleBase.h"

#include "Nerey.h"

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
}
