#include "Core/SaveSubsystem.h"

#include "Core/CountdownSubsystem.h"
#include "Core/HintSubsystem.h"
#include "Core/NereyGameMode.h"
#include "Core/NereySave.h"
#include "Core/Saveable.h"
#include "Core/StorySubsystem.h"
#include "EngineUtils.h"
#include "HAL/FileManager.h"
#include "Inventory/ItemDefinition.h"
#include "Inventory/ItemPickup.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Nerey.h"
#include "Player/NereyCharacter.h"
#include "Puzzles/PuzzleBase.h"

namespace
{
	/** Автоматичните тестове не пипат записите на играча. */
	const TCHAR* GetSavePrefix() { return GIsAutomationTesting ? TEXT("Test_") : TEXT("Nerey_"); }

	void FindSlots(TArray<FString>& Slots)
	{
		IFileManager::Get().FindFiles(Slots, *(FPaths::ProjectSavedDir() / TEXT("SaveGames") / GetSavePrefix() + TEXT("*.sav")), true, false);
	}

	void AddKey(TMap<FString, TWeakObjectPtr<AActor>>& Map, AActor* Actor, const FString& Name)
	{
		const FVector Place = Actor->GetActorLocation();
		const FString Base = FString::Printf(TEXT("%s@%d,%d,%d"), *Name, FMath::RoundToInt32(Place.X), FMath::RoundToInt32(Place.Y), FMath::RoundToInt32(Place.Z));
		FString Key = Base;
		for (int32 Copy = 2; Map.Contains(Key); ++Copy)
		{
			Key = FString::Printf(TEXT("%s#%d"), *Base, Copy);
		}
		Map.Add(Key, Actor);
	}
}

void USaveSubsystem::OnWorldBeginPlay(UWorld& World)
{
	Super::OnWorldBeginPlay(World);
	for (AActor* Actor : TActorRange<AActor>(&World))
	{
		if (Cast<ISaveable>(Actor))
		{
			AddKey(Saveables, Actor, Actor->GetClass()->GetName());
		}
		else if (const AItemPickup* Pickup = Cast<AItemPickup>(Actor))
		{
			AddKey(Pickups, Actor, GetNameSafe(Pickup->GetItem()));
		}
	}
	TArray<FString> Keys;
	Saveables.GetKeys(Keys);
	TArray<FString> PickupKeys;
	Pickups.GetKeys(PickupKeys);
	Keys.Append(PickupKeys);
	Keys.Sort();
	Layout = FCrc::StrCrc32(*FString::Join(Keys, TEXT("|")));
	GameId = FDateTime::Now().ToString(TEXT("%Y-%m-%d %H:%M:%S"));
	World.GetSubsystem<UStorySubsystem>()->OnProgress.AddUObject(this, &USaveSubsystem::HandleProgress);
}

void USaveSubsystem::BeginTracking(double RemainingSeconds)
{
	PuzzleStart = RemainingSeconds;
}

void USaveSubsystem::HandleProgress(int32 Progress)
{
	const ANereyGameMode* GameMode = GetWorld()->GetAuthGameMode<ANereyGameMode>();
	if (bRestoring || !GameMode || GameMode->GetPhase() != EGamePhase::Playing)
	{
		return;
	}
	const double Remaining = GetWorld()->GetSubsystem<UCountdownSubsystem>()->GetRemainingSeconds();
	UHintSubsystem* Hints = GetWorld()->GetSubsystem<UHintSubsystem>();
	while (PuzzleSeconds.Num() < Progress)
	{
		PuzzleSeconds.Add(PuzzleStart - Remaining);
		PuzzleHints.Add(Hints->TakeUsedCount());
		PuzzleStart = Remaining;
		WriteTimes(PuzzleSeconds.Num());
	}
	Save(Progress);
}

void USaveSubsystem::SaveCheckpoint(int32 Part)
{
	const ANereyGameMode* GameMode = GetWorld()->GetAuthGameMode<ANereyGameMode>();
	if (!bRestoring && GameMode && GameMode->GetPhase() == EGamePhase::Playing)
	{
		Save(GetWorld()->GetSubsystem<UStorySubsystem>()->GetProgress(), Part);
	}
}

void USaveSubsystem::Save(int32 Progress, int32 Part)
{
	const ANereyCharacter* Hero = Cast<ANereyCharacter>(UGameplayStatics::GetPlayerPawn(this, 0));
	if (!Hero)
	{
		return;
	}
	UNereySave* Save = NewObject<UNereySave>();
	Save->Layout = Layout;
	Save->GameId = GameId;
	Save->SavedAt = FDateTime::Now();
	Save->RemainingSeconds = GetWorld()->GetSubsystem<UCountdownSubsystem>()->GetRemainingSeconds();
	Save->Progress = Progress;
	Save->Part = Part;
	Save->PuzzleStart = PuzzleStart;
	Save->PuzzleSeconds = PuzzleSeconds;
	Save->PuzzleHints = PuzzleHints;
	Hero->SaveTo(*Save);
	for (const TPair<FString, TWeakObjectPtr<AActor>>& Entry : Pickups)
	{
		if (!Entry.Value.IsValid())
		{
			Save->Taken.Add(Entry.Key);
		}
	}
	for (const TPair<FString, TWeakObjectPtr<AActor>>& Entry : Saveables)
	{
		if (const ISaveable* Saveable = Cast<ISaveable>(Entry.Value.Get()))
		{
			FActorRecord& Record = Save->Actors.AddDefaulted_GetRef();
			Record.Key = Entry.Key;
			Saveable->SaveState(Record);
		}
	}
	const FString Slot = FString::Printf(TEXT("%s%s_%d"), GetSavePrefix(), *Save->SavedAt.ToString(TEXT("%Y%m%d_%H%M%S")), Progress);
	if (UGameplayStatics::SaveGameToSlot(Save, Slot, 0))
	{
		LastSlot = Slot;
		SaveClock = FPlatformTime::Seconds();
		UE_LOG(LogNerey, Display, TEXT("Saved: %s"), *Slot);
	}
	else
	{
		UE_LOG(LogNerey, Warning, TEXT("Save failed: %s"), *Slot);
	}
}

bool USaveSubsystem::Restore(const FString& Slot)
{
	const UNereySave* Save = Cast<UNereySave>(UGameplayStatics::LoadGameFromSlot(Slot, 0));
	ANereyCharacter* Hero = Cast<ANereyCharacter>(UGameplayStatics::GetPlayerPawn(this, 0));
	ANereyGameMode* GameMode = GetWorld()->GetAuthGameMode<ANereyGameMode>();
	if (!Save || Save->Layout != Layout || !Hero || !GameMode)
	{
		UE_LOG(LogNerey, Warning, TEXT("Cannot restore: %s"), *Slot);
		return false;
	}
	bRestoring = true;
	for (const FString& Key : Save->Taken)
	{
		if (const TWeakObjectPtr<AActor>* Pickup = Pickups.Find(Key); Pickup && Pickup->IsValid())
		{
			(*Pickup)->Destroy();
		}
	}
	for (const FActorRecord& Record : Save->Actors)
	{
		const TWeakObjectPtr<AActor>* Actor = Saveables.Find(Record.Key);
		if (ISaveable* Saveable = Actor ? Cast<ISaveable>(Actor->Get()) : nullptr)
		{
			Saveable->LoadState(Record);
		}
	}
	// Героят е на мястото си преди вратите: никоя не се отваря върху него.
	Hero->RestoreFrom(*Save);
	// По реда на историята: на часовника остава съобщението от последната.
	TArray<APuzzleBase*> Puzzles;
	for (APuzzleBase* Puzzle : TActorRange<APuzzleBase>(GetWorld()))
	{
		if (Puzzle->GetPuzzleNumber() > 0 && Puzzle->GetPuzzleNumber() <= Save->Progress)
		{
			Puzzles.Add(Puzzle);
		}
	}
	Puzzles.StableSort([](const APuzzleBase& A, const APuzzleBase& B) { return A.GetPuzzleNumber() < B.GetPuzzleNumber(); });
	for (APuzzleBase* Puzzle : Puzzles)
	{
		Puzzle->RestoreSolved();
	}
	UStorySubsystem* Story = GetWorld()->GetSubsystem<UStorySubsystem>();
	for (int32 Number = 1; Number <= Save->Progress; ++Number)
	{
		Story->CompletePuzzle(Number);
	}
	GameId = Save->GameId;
	LastSlot = Slot;
	PuzzleSeconds = Save->PuzzleSeconds;
	PuzzleHints = Save->PuzzleHints;
	GameMode->BeginGame(Save->RemainingSeconds);
	if (Save->PuzzleStart > 0.0)
	{
		// Времето преди записа също е от тази загадка.
		PuzzleStart = Save->PuzzleStart;
	}
	bRestoring = false;
	UE_LOG(LogNerey, Display, TEXT("Restored: %s"), *Slot);
	return true;
}

TArray<FSaveEntry> USaveSubsystem::ListSaves() const
{
	TArray<FString> Slots;
	FindSlots(Slots);
	TArray<FSaveEntry> Result;
	for (const FString& File : Slots)
	{
		const FString Slot = FPaths::GetBaseFilename(File);
		if (const UNereySave* Save = Cast<UNereySave>(UGameplayStatics::LoadGameFromSlot(Slot, 0)))
		{
			Result.Add({ Slot, Save->Progress, Save->Part, Save->RemainingSeconds, Save->SavedAt, Save->Layout == Layout });
		}
	}
	Result.Sort([](const FSaveEntry& A, const FSaveEntry& B) { return A.SavedAt > B.SavedAt; });
	return Result;
}

bool USaveSubsystem::HasSaves()
{
	TArray<FString> Slots;
	FindSlots(Slots);
	return !Slots.IsEmpty();
}

double USaveSubsystem::GetSecondsSinceSave() const
{
	return FPlatformTime::Seconds() - SaveClock;
}

int32 USaveSubsystem::GetHintsUsed() const
{
	int32 Count = GetWorld()->GetSubsystem<UHintSubsystem>()->GetUsedCount();
	for (const int32 Hints : PuzzleHints)
	{
		Count += Hints;
	}
	return Count;
}

FString USaveSubsystem::GetTimesPath()
{
	return FPaths::ProjectSavedDir() / (GIsAutomationTesting ? TEXT("Test_PuzzleTimes.csv") : TEXT("PuzzleTimes.csv"));
}

void USaveSubsystem::WriteTimes(int32 Puzzle)
{
	const double Remaining = GetWorld()->GetSubsystem<UCountdownSubsystem>()->GetRemainingSeconds();
	// С точка и запетая, за да се отваря направо в Excel на български.
	PendingTimes += FString::Printf(TEXT("%s;%d;%s;%s;%s;%d;%s\r\n"), *GameId, Puzzle, *FStoryRules::GetPuzzleName(Puzzle).ToString(),
		*FCountdown::Format(PuzzleSeconds[Puzzle - 1]), *FCountdown::Format(Remaining), PuzzleHints[Puzzle - 1], *FDateTime::Now().ToString(TEXT("%Y-%m-%d %H:%M:%S")));
	const FString Path = GetTimesPath();
	const bool bNew = !IFileManager::Get().FileExists(*Path);
	const FString Text = (bNew ? TEXT("Начало на играта;Загадка;Име;Време за загадката;Оставащо време;Подсказки;Решена на\r\n") : TEXT("")) + PendingTimes;
	if (FFileHelper::SaveStringToFile(Text, *Path, bNew ? FFileHelper::EEncodingOptions::ForceUTF8 : FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM, &IFileManager::Get(), FILEWRITE_Append))
	{
		PendingTimes.Reset();
	}
	else
	{
		UE_LOG(LogNerey, Warning, TEXT("Puzzle times are kept for later, the file is busy: %s"), *Path);
	}
}
