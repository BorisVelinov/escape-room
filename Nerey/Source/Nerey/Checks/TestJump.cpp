#include "Checks/TestJump.h"

#if !UE_BUILD_SHIPPING

#include "Core/NereyGameMode.h"
#include "Core/NereySave.h"
#include "Core/StorySubsystem.h"
#include "EngineUtils.h"
#include "Inventory/ItemDefinition.h"
#include "Nerey.h"
#include "Player/NereyCharacter.h"
#include "Player/NereyPlayerController.h"
#include "Player/WristWatchComponent.h"
#include "Puzzles/EscapeCapsule.h"
#include "Puzzles/HelmConsole.h"
#include "Puzzles/PuzzleBase.h"
#include "World/AlarmSpeaker.h"

#define LOCTEXT_NAMESPACE "Nerey"

const TCHAR* TestJump::Option = TEXT("Jump");

const TArray<TestJump::FPlace>& TestJump::GetPlaces()
{
	static const TArray<FPlace> Places = {
		{ TEXT("Puzzle9"), LOCTEXT("JumpPuzzle9", "ТЕСТ: загадка 9") },
		{ TEXT("Good"), LOCTEXT("JumpGood", "ТЕСТ: добър край") },
		{ TEXT("Bitter"), LOCTEXT("JumpBitter", "ТЕСТ: горчив край") },
		{ TEXT("BadEarly"), LOCTEXT("JumpBadEarly", "ТЕСТ: лош край, ракетите летят") },
		{ TEXT("BadLate"), LOCTEXT("JumpBadLate", "ТЕСТ: лош край, ракетите са спрени") } };
	return Places;
}

bool TestJump::Go(ANereyPlayerController& Player, const FString& Name)
{
	UWorld* World = Player.GetWorld();
	ANereyCharacter* Hero = Player.GetPawn<ANereyCharacter>();
	ANereyGameMode* GameMode = World->GetAuthGameMode<ANereyGameMode>();
	const bool bKnown = GetPlaces().ContainsByPredicate([&Name](const FPlace& Place) { return Name == Place.Name; });
	if (!bKnown || !Hero || !GameMode)
	{
		return false;
	}
	const bool bBadEarly = Name == TEXT("BadEarly"), bBadLate = Name == TEXT("BadLate"), bBitter = Name == TEXT("Bitter");
	const int32 Progress = bBadEarly ? 4 : bBadLate ? 6 : 8;

	// Играта още не е започнала, затова нищо от това не влиза в записите.
	UNereySave* Save = NewObject<UNereySave>();
	Save->Place = bBadEarly ? FVector(2570.0, 0.0, 92.0) : bBadLate ? FVector(-1000.0, -365.0, 92.0) : FVector(2440.0, 45.0, 392.0);
	Save->View = FRotator(0.0, bBadLate ? -90.0 : 180.0, 0.0);
	Save->bHasFlashlight = true;
	for (const TCHAR* Item : { TEXT("DA_Logbook"), TEXT("DA_Telegram") })
	{
		Save->Items.Add(FSoftObjectPath(FString::Printf(TEXT("/Game/Nerey/Items/%s.%s"), Item, Item)));
	}
	Hero->RestoreFrom(*Save);

	TArray<APuzzleBase*> Puzzles;
	for (APuzzleBase* Puzzle : TActorRange<APuzzleBase>(World))
	{
		if (Puzzle->GetPuzzleNumber() > 0 && Puzzle->GetPuzzleNumber() <= Progress)
		{
			Puzzles.Add(Puzzle);
		}
	}
	Puzzles.StableSort([](const APuzzleBase& A, const APuzzleBase& B) { return A.GetPuzzleNumber() < B.GetPuzzleNumber(); });
	for (APuzzleBase* Puzzle : Puzzles)
	{
		if (AHelmConsole* Helm = Cast<AHelmConsole>(Puzzle))
		{
			// Второто дръпване потвърждава, когато е под 3 км.
			Helm->PlaceBoat(bBitter ? FVector2D(1200.0, 120.0) : FVector2D(3200.0, 0.0), 0.0);
			if (!Helm->PullLock())
			{
				Helm->PullLock();
			}
			continue;
		}
		Puzzle->RestoreSolved();
	}
	for (int32 Number = 1; Number <= Progress; ++Number)
	{
		World->GetSubsystem<UStorySubsystem>()->CompletePuzzle(Number);
	}
	GameMode->BeginGame(bBadEarly || bBadLate ? 6.0 : 600.0);
	for (AAlarmSpeaker* Alarm : TActorRange<AAlarmSpeaker>(World))
	{
		Alarm->SettleDown(true);
	}
	if (Name == TEXT("Good") || bBitter)
	{
		for (AEscapeCapsule* Capsule : TActorRange<AEscapeCapsule>(World))
		{
			Capsule->SeatNow(*Hero);
		}
		Hero->GetWatch()->SetMessage(AHelmConsole::GetDoneText());
	}
	if (Hero->GetWatch()->IsRaised())
	{
		Hero->GetWatch()->Toggle();
	}
	UE_LOG(LogNerey, Display, TEXT("Test jump: %s"), *Name);
	return true;
}

#undef LOCTEXT_NAMESPACE

#endif
