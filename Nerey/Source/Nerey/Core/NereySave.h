#pragma once

#include "GameFramework/SaveGame.h"
#include "NereySave.generated.h"

/** Състоянието на една врата, табло или магнетофон. Какво значат числата, знае самият актьор. */
USTRUCT()
struct FActorRecord
{
	GENERATED_BODY()

	UPROPERTY()
	FString Key;

	UPROPERTY()
	TArray<int32> Numbers;

	UPROPERTY()
	TArray<FSoftObjectPath> Items;
};

/** Един запис: всичко нужно, за да продължи играта точно след решена загадка. */
UCLASS()
class NEREY_API UNereySave : public USaveGame
{
	GENERATED_BODY()

public:
	/** Подпис на нивото. Ако подредбата е сменена, старите записи не могат да се заредят. */
	UPROPERTY()
	uint32 Layout = 0;

	/** Кога е започнала тази игра. Общо за всичките ѝ записи. */
	UPROPERTY()
	FString GameId;

	UPROPERTY()
	FDateTime SavedAt;

	UPROPERTY()
	double RemainingSeconds = 0.0;

	/** Решени поред загадки. */
	UPROPERTY()
	int32 Progress = 0;

	/** Секунди и подсказки за всяка решена загадка, от първата нататък. */
	UPROPERTY()
	TArray<double> PuzzleSeconds;

	UPROPERTY()
	TArray<int32> PuzzleHints;

	UPROPERTY()
	FVector Place = FVector::ZeroVector;

	UPROPERTY()
	FRotator View = FRotator::ZeroRotator;

	UPROPERTY()
	bool bHasFlashlight = false;

	UPROPERTY()
	bool bFlashlightOn = false;

	/** Кодът, който часовникът помни. */
	UPROPERTY()
	FString RememberedCode;

	UPROPERTY()
	TArray<FSoftObjectPath> Items;

	UPROPERTY()
	int32 SelectedItem = INDEX_NONE;

	/** Предмети, които вече са били в ръката: бележката към тях не се повтаря. */
	UPROPERTY()
	TArray<FSoftObjectPath> HeldBefore;

	/** Предметите от нивото, които вече са взети. */
	UPROPERTY()
	TArray<FString> Taken;

	UPROPERTY()
	TArray<FActorRecord> Actors;
};
