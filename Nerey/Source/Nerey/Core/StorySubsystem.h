#pragma once

#include "Subsystems/WorldSubsystem.h"
#include "StorySubsystem.generated.h"

/** Трите края на играта. */
enum class EEnding : uint8
{
	/** Избягал е, а „Нерей“ е далеч от ракетите. */
	Good,
	/** Избягал е, но взривът е твърде близо до ракетите. */
	Bitter,
	/** 00:00: времето е изтекло. */
	Bad
};

/** Правилата на историята, без зависимост от свят. Виж „История и ред“ в docs/GDD.md. */
struct NEREY_API FStoryRules
{
	static constexpr int32 PuzzleCount = 9;

	/** Загадка 6 спира изстрелването, а бягството е след загадка 9. */
	static constexpr int32 LaunchPuzzle = 6;

	/** Поне толкова километра от ракетите: добър край. */
	static constexpr double SafeDistanceKm = 3.0;

	/** Името на загадката за записите. Number е от 1 до 9. */
	static FText GetPuzzleName(int32 Number);

	static EEnding ChooseEscapeEnding(double DistanceKm) { return DistanceKm >= SafeDistanceKm ? EEnding::Good : EEnding::Bitter; }
};

DECLARE_MULTICAST_DELEGATE_OneParam(FStoryProgressSignature, int32);

/** Помни кои загадки са решени и докъде е стигнала историята. Вратите с OpensAfterPuzzle питат тук. */
UCLASS()
class NEREY_API UStorySubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	/** Новият напредък. Праща се само когато се промени. */
	FStoryProgressSignature OnProgress;

	/** Number е от 1 до 9. Редът на решаване няма значение: напредъкът брои само поредните от началото. */
	void CompletePuzzle(int32 Number);

	/** Колко загадки поред са решени от първата нататък. Така нищо не се отключва с прескачане. */
	int32 GetProgress() const { return Progress; }

	bool IsLaunchStopped() const { return Progress >= FStoryRules::LaunchPuzzle; }

private:
	TSet<int32> Solved;
	int32 Progress = 0;
};
