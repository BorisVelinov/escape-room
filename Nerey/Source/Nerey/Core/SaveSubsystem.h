#pragma once

#include "Subsystems/WorldSubsystem.h"
#include "SaveSubsystem.generated.h"

class UNereySave;

/** Един ред от списъка със записи. */
struct FSaveEntry
{
	FString Slot;
	int32 Progress = 0;
	/** Записът е по средата на следващата загадка: колко ракети вече са на дъното. */
	int32 Part = 0;
	double RemainingSeconds = 0.0;
	FDateTime SavedAt;
	/** false: записът е от друга подредба на нивото. */
	bool bUsable = true;
};

/**
 * Записва играта сама след всяка загадка, а при баласта и след всяка изравнена ракета. Всеки запис е отделен файл и никой не се трие или презаписва.
 * Води и PuzzleTimes.csv: колко време е отнела всяка загадка. И двете са само на този компютър, в папката Saved.
 */
UCLASS()
class NEREY_API USaveSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual void OnWorldBeginPlay(UWorld& World) override;

	/** Таймерът тръгва: оттук се мери първата загадка. */
	void BeginTracking(double RemainingSeconds);

	/** Връща играта до този запис. false: файлът липсва или е от друга подредба. Светът трябва да е току-що отворен. */
	bool Restore(const FString& Slot);

	/** Запис по средата на загадка, когато направеното не може да се върне. Part: докъде е стигнала. */
	void SaveCheckpoint(int32 Part);

	/** Всички записи, най-новият е първи. */
	TArray<FSaveEntry> ListSaves() const;
	static bool HasSaves();

	/** Последният запис от тази игра. Празно: още няма. */
	const FString& GetLastSlot() const { return LastSlot; }

	/** Преди колко секунди е направен записът. Голямо число, ако няма. */
	double GetSecondsSinceSave() const;

	/** Колко секунди е отнела всяка решена загадка. */
	const TArray<double>& GetPuzzleSeconds() const { return PuzzleSeconds; }

	/** Колко подсказки са ползвани през цялата игра, с тези от сегашната загадка. */
	int32 GetHintsUsed() const;

	static FString GetTimesPath();

private:
	void HandleProgress(int32 Progress);
	void Save(int32 Progress, int32 Part = 0);
	void WriteTimes(int32 Puzzle);

	/** Име на актьор, което не се сменя, докато той не бъде преместен в нивото. */
	TMap<FString, TWeakObjectPtr<AActor>> Saveables;
	TMap<FString, TWeakObjectPtr<AActor>> Pickups;
	uint32 Layout = 0;

	FString GameId;
	FString LastSlot;
	double SaveClock = -1000.0;
	double PuzzleStart = 0.0;
	TArray<double> PuzzleSeconds;
	TArray<int32> PuzzleHints;
	/** Редове, които не са записани, защото файлът е бил отворен другаде. */
	FString PendingTimes;
	bool bRestoring = false;
};
