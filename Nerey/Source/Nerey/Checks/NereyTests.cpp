#if WITH_DEV_AUTOMATION_TESTS

#include "Core/CountdownSubsystem.h"
#include "Core/NereyGameMode.h"
#include "Core/NereySettings.h"
#include "Engine/World.h"
#include "Inventory/InventoryComponent.h"
#include "Inventory/ItemDefinition.h"
#include "Misc/AutomationTest.h"
#include "Player/NereyCharacter.h"
#include "Puzzles/CodeSafe.h"
#include "Puzzles/FusePanel.h"
#include "Tests/AutomationCommon.h"
#include "World/HingedDoor.h"
#include "World/NereyLamp.h"

namespace
{
	constexpr EAutomationTestFlags UnitFlags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter;

	const TArray<int32> AllFuses = { 10, 20, 35, 45, 60 };

	/** Всички избори на 3 бушона от 5. */
	TArray<TArray<int32>> AllTriples()
	{
		TArray<TArray<int32>> Result;
		for (int32 A = 0; A < AllFuses.Num(); ++A)
		{
			for (int32 B = A + 1; B < AllFuses.Num(); ++B)
			{
				for (int32 C = B + 1; C < AllFuses.Num(); ++C)
				{
					Result.Add({ AllFuses[A], AllFuses[B], AllFuses[C] });
				}
			}
		}
		return Result;
	}

	EPuzzleResult ExpectedFor(const TArray<int32>& Triple)
	{
		const int32 Sum = Triple[0] + Triple[1] + Triple[2];
		return Sum == 100 ? EPuzzleResult::Solved : Sum < 100 ? EPuzzleResult::TooLow : EPuzzleResult::TooHigh;
	}

	FString Describe(const TArray<int32>& Triple)
	{
		return FString::Printf(TEXT("%d+%d+%d"), Triple[0], Triple[1], Triple[2]);
	}

	UItemDefinition* MakeFuse(int32 Amps)
	{
		UItemDefinition* Fuse = NewObject<UItemDefinition>();
		Fuse->Kind = TEXT("Fuse");
		Fuse->Value = Amps;
		return Fuse;
	}

	void TickFor(FTestWorldWrapper& Wrapper, float Seconds)
	{
		constexpr float Step = 0.02f;
		for (float Time = 0.f; Time < Seconds; Time += Step)
		{
			Wrapper.TickTestWorld(Step);
		}
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFuseRuleTest, "Nerey.Puzzle1.Rule", UnitFlags)
bool FFuseRuleTest::RunTest(const FString&)
{
	const TArray<TArray<int32>> Triples = AllTriples();
	TestEqual(TEXT("Брой комбинации"), Triples.Num(), 10);

	int32 SolvedCount = 0;
	for (const TArray<int32>& T : Triples)
	{
		// Шестте подредби трябва да дават един и същ резултат.
		const int32 Orders[6][3] = { {0,1,2}, {0,2,1}, {1,0,2}, {1,2,0}, {2,0,1}, {2,1,0} };
		for (const auto& Order : Orders)
		{
			TestEqual(Describe(T), FFuseRule::Evaluate({ T[Order[0]], T[Order[1]], T[Order[2]] }, 3, 100), ExpectedFor(T));
		}
		SolvedCount += FFuseRule::Evaluate(T, 3, 100) == EPuzzleResult::Solved ? 1 : 0;
	}
	TestEqual(TEXT("Само една вярна комбинация"), SolvedCount, 1);
	TestEqual(TEXT("20+35+45"), FFuseRule::Evaluate({ 20, 35, 45 }, 3, 100), EPuzzleResult::Solved);

	// Непълно табло никога не решава загадката.
	TestEqual(TEXT("Празно табло"), FFuseRule::Evaluate({}, 3, 100), EPuzzleResult::TooLow);
	TestEqual(TEXT("Точен сбор с празно гнездо"), FFuseRule::Evaluate({ 40, 60 }, 3, 100), EPuzzleResult::TooLow);
	TestEqual(TEXT("60+45"), FFuseRule::Evaluate({ 60, 45 }, 3, 100), EPuzzleResult::TooHigh);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFusePanelTest, "Nerey.Puzzle1.Panel", UnitFlags)
bool FFusePanelTest::RunTest(const FString&)
{
	for (const TArray<int32>& T : AllTriples())
	{
		FTestWorldWrapper Wrapper;
		if (!Wrapper.CreateTestWorld(EWorldType::Game) || !Wrapper.BeginPlayInTestWorld())
		{
			Wrapper.ForwardErrorMessages(this);
			return false;
		}
		UWorld* World = Wrapper.GetTestWorld();
		AFusePanel* Panel = World->SpawnActor<AFusePanel>();
		ANereyLamp* Lamp = World->SpawnActor<ANereyLamp>();
		AHingedDoor* Door = World->SpawnActorDeferred<AHingedDoor>(AHingedDoor::StaticClass(), FTransform::Identity);
		FindFProperty<FBoolProperty>(AHingedDoor::StaticClass(), TEXT("bLocked"))->SetPropertyValue_InContainer(Door, true);
		Door->FinishSpawning(FTransform::Identity);
		Panel->AddReceiver(Lamp);
		Panel->AddReceiver(Door);

		for (int32 Slot = 0; Slot < 3; ++Slot)
		{
			TestTrue(TEXT("Бушонът влиза"), Panel->InsertFuse(Slot, MakeFuse(T[Slot])));
		}
		TestFalse(TEXT("Заето гнездо не приема втори бушон"), Panel->InsertFuse(0, MakeFuse(10)));

		Panel->PullLever();
		TickFor(Wrapper, 4.f);

		const bool bShouldSolve = ExpectedFor(T) == EPuzzleResult::Solved;
		TestEqual(Describe(T) + TEXT(": решена"), Panel->IsSolved(), bShouldSolve);
		TestEqual(Describe(T) + TEXT(": вратата е отворена"), Door->IsFullyOpen(), bShouldSolve);
		TestEqual(Describe(T) + TEXT(": лампата свети"), Lamp->GetBrightness() > 0.f, bShouldSolve);
		// След грешка бушоните се вадят и може пак. След решаване таблото е заключено.
		TestEqual(Describe(T) + TEXT(": бушонът се вади"), Panel->RemoveFuse(0) != nullptr, !bShouldSolve);
		Wrapper.ForwardErrorMessages(this);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSafeCodeTest, "Nerey.Puzzle2.Code", UnitFlags)
bool FSafeCodeTest::RunTest(const FString&)
{
	FTestWorldWrapper Wrapper;
	if (!Wrapper.CreateTestWorld(EWorldType::Game) || !Wrapper.BeginPlayInTestWorld())
	{
		Wrapper.ForwardErrorMessages(this);
		return false;
	}
	ACodeSafe* Safe = Wrapper.GetTestWorld()->SpawnActor<ACodeSafe>();
	const auto Enter = [this, Safe](const FString& Code)
	{
		for (const TCHAR Digit : Code)
		{
			TestTrue(Code + TEXT(": бутонът работи"), Safe->PressButton(Digit - TEXT('0')));
		}
	};

	// Рожденият ден, началото на патрула, обърната дата, годината и случайни кодове.
	for (const TCHAR* Wrong : { TEXT("2203"), TEXT("1510"), TEXT("0914"), TEXT("2019"), TEXT("0000"), TEXT("1408"), TEXT("9041") })
	{
		Enter(Wrong);
		TestFalse(TEXT("Докато проверява, бутоните не работят"), Safe->PressButton(1));
		TickFor(Wrapper, 0.7f);
		TestTrue(FString(Wrong) + TEXT(": червена лампа"), Safe->IsShowingError());
		TickFor(Wrapper, 1.5f);
		TestFalse(FString(Wrong) + TEXT(": сейфът е затворен"), Safe->IsSolved() || Safe->IsFullyOpen());
		TestTrue(FString(Wrong) + TEXT(": може пак веднага"), Safe->GetEntered().IsEmpty() && !Safe->IsShowingError());
	}

	Enter(TEXT("140"));
	TickFor(Wrapper, 1.f);
	TestFalse(TEXT("Три цифри не стигат"), Safe->IsSolved());
	Safe->PressButton(ACodeSafe::ClearButton);
	TestTrue(TEXT("C изтрива"), Safe->GetEntered().IsEmpty());

	Enter(TEXT("1409"));
	TickFor(Wrapper, 2.5f);
	TestTrue(TEXT("1409 отваря"), Safe->IsSolved() && Safe->IsFullyOpen());
	TestFalse(TEXT("Отвореният сейф не приема цифри"), Safe->PressButton(1));
	Wrapper.ForwardErrorMessages(this);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCardDoorTest, "Nerey.Puzzle2.CardDoor", UnitFlags)
bool FCardDoorTest::RunTest(const FString&)
{
	FTestWorldWrapper Wrapper;
	if (!Wrapper.CreateTestWorld(EWorldType::Game) || !Wrapper.BeginPlayInTestWorld())
	{
		Wrapper.ForwardErrorMessages(this);
		return false;
	}
	UWorld* World = Wrapper.GetTestWorld();
	UItemDefinition* Key = LoadObject<UItemDefinition>(nullptr, TEXT("/Game/Nerey/Items/DA_Key_1.DA_Key_1"));
	UItemDefinition* Card = LoadObject<UItemDefinition>(nullptr, TEXT("/Game/Nerey/Items/DA_AccessCard.DA_AccessCard"));
	UItemDefinition* Logbook = LoadObject<UItemDefinition>(nullptr, TEXT("/Game/Nerey/Items/DA_Logbook.DA_Logbook"));
	if (!TestNotNull(TEXT("Ключ 1"), Key) || !TestNotNull(TEXT("Картата"), Card) || !TestNotNull(TEXT("Дневникът"), Logbook))
	{
		return false;
	}
	for (const TCHAR* Line : { TEXT("Ден 58"), TEXT("Ден 63"), TEXT("Ден 70"), TEXT("радиорубката") })
	{
		TestTrue(FString(TEXT("В дневника има: ")) + Line, Logbook->Document.ToString().Contains(Line));
	}

	ANereyCharacter* Hero = World->SpawnActor<ANereyCharacter>();
	AHingedDoor* Door = World->SpawnActorDeferred<AHingedDoor>(AHingedDoor::StaticClass(), FTransform(FVector(500.0, 0.0, 0.0)));
	FindFProperty<FBoolProperty>(AHingedDoor::StaticClass(), TEXT("bLocked"))->SetPropertyValue_InContainer(Door, true);
	FindFProperty<FObjectProperty>(AHingedDoor::StaticClass(), TEXT("RequiredItem"))->SetObjectPropertyValue_InContainer(Door, Card);
	Door->FinishSpawning(FTransform(FVector(500.0, 0.0, 0.0)));

	Door->Interact(*Hero, nullptr);
	TickFor(Wrapper, 1.5f);
	TestTrue(TEXT("Без карта е заключена"), Door->IsLocked() && !Door->IsFullyOpen());

	Hero->ReceiveItem(Key);
	Door->Interact(*Hero, nullptr);
	TickFor(Wrapper, 1.5f);
	TestTrue(TEXT("Ключ 1 не я отключва"), Door->IsLocked() && !Door->IsFullyOpen());

	Hero->ReceiveItem(Card);
	Door->Interact(*Hero, nullptr);
	TickFor(Wrapper, 1.5f);
	TestTrue(TEXT("Картата я отваря"), !Door->IsLocked() && Door->IsFullyOpen());
	TestTrue(TEXT("Ключ 1 се пази за загадка 6"), Hero->GetInventory()->Contains(Key));
	Wrapper.ForwardErrorMessages(this);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FInventoryTest, "Nerey.Systems.Inventory", UnitFlags)
bool FInventoryTest::RunTest(const FString&)
{
	UInventoryComponent* Inventory = NewObject<UInventoryComponent>();
	UItemDefinition* A = MakeFuse(10);
	UItemDefinition* B = MakeFuse(20);
	UItemDefinition* C = MakeFuse(35);
	TestNull(TEXT("Празен инвентар"), Inventory->GetSelectedOfKind(TEXT("Fuse")));
	Inventory->Add(A);
	Inventory->Add(B);
	Inventory->Add(C);
	Inventory->CycleSelection(-1);
	TestEqual(TEXT("Изборът се превърта назад"), Inventory->GetSelectedIndex(), 2);
	Inventory->CycleSelection(1);
	TestEqual(TEXT("Изборът се превърта напред"), Inventory->GetSelectedIndex(), 0);
	Inventory->Select(2);
	TestTrue(TEXT("Махане"), Inventory->Remove(A));
	TestTrue(TEXT("Избраният остава същият"), Inventory->GetSelectedOfKind(TEXT("Fuse")) == C);
	TestTrue(TEXT("Махане на избрания"), Inventory->Remove(C));
	TestTrue(TEXT("Изборът минава на останалия"), Inventory->GetSelectedOfKind(TEXT("Fuse")) == B);
	TestNull(TEXT("Друг вид"), Inventory->GetSelectedOfKind(TEXT("Key")));
	TestFalse(TEXT("Липсващ предмет"), Inventory->Remove(A));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCountdownTest, "Nerey.Systems.Timer", UnitFlags)
bool FCountdownTest::RunTest(const FString&)
{
	TestEqual(TEXT("Настройката е 60 минути"), UNereySettings::GetGameDurationSeconds(), 3600.0);
	TestEqual(TEXT("60:00"), FCountdown::Format(3600.0), FString(TEXT("60:00")));
	TestEqual(TEXT("59:59"), FCountdown::Format(3599.0), FString(TEXT("59:59")));
	TestEqual(TEXT("00:01"), FCountdown::Format(0.2), FString(TEXT("00:01")));
	TestEqual(TEXT("00:00"), FCountdown::Format(0.0), FString(TEXT("00:00")));

	FCountdown Countdown;
	TestFalse(TEXT("Не тече преди старт"), Countdown.Advance(10.0));
	Countdown.Start(3600.0);
	for (int32 Second = 0; Second < 3599; ++Second)
	{
		if (Countdown.Advance(1.0))
		{
			AddError(TEXT("Изтече по-рано"));
		}
	}
	TestEqual(TEXT("Остава 1 секунда"), Countdown.GetRemaining(), 1.0);
	TestTrue(TEXT("Изтича"), Countdown.Advance(1.0));
	TestFalse(TEXT("Изтича само веднъж"), Countdown.Advance(1.0));
	TestEqual(TEXT("Не става отрицателен"), Countdown.GetRemaining(), 0.0);

	Countdown.Start(100.0);
	Countdown.Stop();
	Countdown.Advance(50.0);
	TestEqual(TEXT("Спрян таймер не тече"), Countdown.GetRemaining(), 100.0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLossTest, "Nerey.Game.Loss", UnitFlags)
bool FLossTest::RunTest(const FString&)
{
	FTestWorldWrapper Wrapper;
	if (!Wrapper.CreateTestWorld(EWorldType::Game) || !Wrapper.BeginPlayInTestWorld())
	{
		Wrapper.ForwardErrorMessages(this);
		return false;
	}
	UWorld* World = Wrapper.GetTestWorld();
	UCountdownSubsystem* Countdown = World->GetSubsystem<UCountdownSubsystem>();
	ANereyGameMode* GameMode = World->SpawnActor<ANereyGameMode>();

	GameMode->FinishPrototype();
	TestEqual(TEXT("Няма край преди началото"), GameMode->GetPhase(), EGamePhase::WakingUp);
	GameMode->BeginGame();
	TestTrue(TEXT("Таймерът тече"), Countdown->IsRunning());
	Countdown->AdvanceBy(Countdown->GetRemainingSeconds() - 0.5);
	TestEqual(TEXT("Още се играе"), GameMode->GetPhase(), EGamePhase::Playing);
	Countdown->AdvanceBy(1.0);
	TestEqual(TEXT("Загуба при 00:00"), GameMode->GetPhase(), EGamePhase::Lost);
	GameMode->FinishPrototype();
	TestEqual(TEXT("След загуба няма победа"), GameMode->GetPhase(), EGamePhase::Lost);
	return true;
}

#endif
