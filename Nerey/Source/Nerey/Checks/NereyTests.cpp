#if WITH_DEV_AUTOMATION_TESTS

#include "Checks/MorseListener.h"
#include "Core/CountdownSubsystem.h"
#include "Core/HintSubsystem.h"
#include "Core/HullSubsystem.h"
#include "Core/NereyGameMode.h"
#include "Core/NereySave.h"
#include "Core/NereySettings.h"
#include "Core/NereyUserSettings.h"
#include "Core/StorySubsystem.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Inventory/InventoryComponent.h"
#include "Inventory/ItemDefinition.h"
#include "Engine/StaticMesh.h"
#include "Misc/AutomationTest.h"
#include "Player/HeldItemComponent.h"
#include "Player/NereyCharacter.h"
#include "Player/WristWatchComponent.h"
#include "Puzzles/BallastConsole.h"
#include "Puzzles/CerberusTerminal.h"
#include "Puzzles/CodeSafe.h"
#include "Puzzles/FusePanel.h"
#include "Puzzles/MissileConsole.h"
#include "Puzzles/MorseCode.h"
#include "Puzzles/ReactorConsole.h"
#include "Puzzles/ReactorLock.h"
#include "Puzzles/SteamValves.h"
#include "Puzzles/TapeRecorder.h"
#include "Tests/AutomationCommon.h"
#include "UObject/StrongObjectPtr.h"
#include "World/AlarmSpeaker.h"
#include "World/HingedDoor.h"
#include "World/LooseItem.h"
#include "World/NereyLamp.h"
#include "World/OuterSea.h"
#include "World/SteamLeak.h"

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

namespace
{
	int32 StepFor(TCHAR Valve) { return Valve == TEXT('А') ? 5 : -3; }

	/** Всички редици от А и Б с тази дължина. */
	TArray<FString> AllTurns(int32 Length)
	{
		TArray<FString> Result = { FString() };
		for (int32 Index = 0; Index < Length; ++Index)
		{
			TArray<FString> Next;
			for (const FString& Turns : Result)
			{
				Next.Add(Turns + TEXT("А"));
				Next.Add(Turns + TEXT("Б"));
			}
			Result = MoveTemp(Next);
		}
		return Result;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSteamRuleTest, "Nerey.Puzzle3.Rule", UnitFlags)
bool FSteamRuleTest::RunTest(const FString&)
{
	const FSteamRule Rule;
	TArray<FString> Shortest;
	for (int32 Length = 1; Length <= 4; ++Length)
	{
		for (const FString& Turns : AllTurns(Length))
		{
			int32 Pressure = Rule.Start;
			for (int32 Index = 0; Index < Turns.Len(); ++Index)
			{
				const int32 Before = Pressure;
				const int32 Step = StepFor(Turns[Index]);
				const EValveTurn Result = Rule.Turn(Pressure, Step);
				TestEqual(Turns + TEXT(": под 0 нищо не се променя"), Pressure, Before + Step < 0 ? Before : Before + Step);
				TestEqual(Turns + TEXT(": заяжда само под 0"), Result == EValveTurn::Jammed, Before + Step < 0);
				TestEqual(Turns + TEXT(": изпуска само над 10"), Result == EValveTurn::Burst, Before + Step > 10);
				TestEqual(Turns + TEXT(": решена само при точно 6"), Result == EValveTurn::Solved, Before + Step == 6);
				if (Result == EValveTurn::Burst)
				{
					break;
				}
				if (Result == EValveTurn::Solved)
				{
					Shortest.AddUnique(Turns.Left(Index + 1));
					break;
				}
			}
		}
	}
	Shortest.Sort();
	TestEqual(TEXT("Най-кратките решения"), FString::Join(Shortest, TEXT(",")), FString(TEXT("АБАБ,АББА")));

	int32 AtLimit = 5;
	TestEqual(TEXT("Точно 10 още е позволено"), Rule.Turn(AtLimit, 5), EValveTurn::Changed);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSteamValvesTest, "Nerey.Puzzle3.Valves", UnitFlags)
bool FSteamValvesTest::RunTest(const FString&)
{
	// Третата редица минава през заяждане и през претоварване и пак се решава: важи стойността, не редът.
	for (const FString Turns : { FString(TEXT("АБАБ")), FString(TEXT("АББА")), FString(TEXT("БАААББА")) })
	{
		FTestWorldWrapper Wrapper;
		if (!Wrapper.CreateTestWorld(EWorldType::Game) || !Wrapper.BeginPlayInTestWorld())
		{
			Wrapper.ForwardErrorMessages(this);
			return false;
		}
		ASteamValves* Valves = Wrapper.GetTestWorld()->SpawnActor<ASteamValves>();
		ASteamLeak* Leak = Wrapper.GetTestWorld()->SpawnActor<ASteamLeak>();
		Valves->AddReceiver(Leak);
		TestEqual(TEXT("Започва от 2"), Valves->GetPressure(), 2);

		int32 Expected = 2;
		for (int32 Index = 0; Index < Turns.Len(); ++Index)
		{
			const FString Name = FString::Printf(TEXT("%s, завъртане %d"), *Turns, Index + 1);
			const int32 Valve = Turns[Index] == TEXT('А') ? 0 : 1;
			const int32 Next = Expected + StepFor(Turns[Index]);
			const float Before = Valves->GetShownPressure();
			TestTrue(Name + TEXT(": парата още е пусната"), Leak->IsActive() && !Valves->IsSolved());
			TestTrue(Name + TEXT(": вентилът се върти"), Valves->TurnValve(Valve));
			TestFalse(Name + TEXT(": докато се върти, не приема второ"), Valves->TurnValve(Valve));

			if (Next < 0)
			{
				TestTrue(Name + TEXT(": заяжда"), Valves->IsJammed());
				TickFor(Wrapper, 1.3f);
				TestEqual(Name + TEXT(": налягането е същото"), Valves->GetPressure(), Expected);
				TestTrue(Name + TEXT(": стрелката не мърда"), FMath::IsNearlyEqual(Valves->GetShownPressure(), Before, 0.05f));
				continue;
			}
			TickFor(Wrapper, 0.1f);
			const float Early = Valves->GetShownPressure();
			TestTrue(Name + TEXT(": стрелката тръгва плавно"), FMath::Abs(Early - Before) > 0.05f && FMath::Abs(Early - Next) > 0.5f);

			if (Next > 10)
			{
				TickFor(Wrapper, 1.2f);
				TestTrue(Name + TEXT(": тръбата изпуска"), Leak->IsBursting() && Leak->IsActive());
				TickFor(Wrapper, 8.4f);
				TestTrue(Name + TEXT(": близо 10 секунди е блокиран"), Valves->IsBlocked() && !Valves->TurnValve(0) && !Valves->TurnValve(1));
				TickFor(Wrapper, 1.8f);
				TestFalse(Name + TEXT(": после пак работи"), Valves->IsBlocked() || Leak->IsBursting());
				Expected = 2;
			}
			else
			{
				TickFor(Wrapper, 2.2f);
				Expected = Next;
			}
			TestEqual(Name + TEXT(": налягането"), Valves->GetPressure(), Expected);
			TestTrue(Name + TEXT(": стрелката е стигнала"), FMath::IsNearlyEqual(Valves->GetShownPressure(), static_cast<float>(Expected), 0.1f));
		}
		TestTrue(Turns + TEXT(": решена и парата спира"), Valves->IsSolved() && !Leak->IsActive());
		TestFalse(Turns + TEXT(": решените вентили не се въртят"), Valves->TurnValve(0));
		Wrapper.ForwardErrorMessages(this);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMorseTest, "Nerey.Puzzle4.Morse", UnitFlags)
bool FMorseTest::RunTest(const FString&)
{
	const TCHAR* const Table[] = { TEXT("− − − − −"), TEXT("· − − − −"), TEXT("· · − − −"), TEXT("· · · − −"), TEXT("· · · · −"),
		TEXT("· · · · ·"), TEXT("− · · · ·"), TEXT("− − · · ·"), TEXT("− − − · ·"), TEXT("− − − − ·") };
	for (int32 Digit = 0; Digit <= 9; ++Digit)
	{
		TestEqual(FString::Printf(TEXT("Цифра %d"), Digit), FMorseMessage::Describe(Digit), FString(Table[Digit]));
	}

	// Дължините са записани на ръка: точка 0.25, тире 0.75, 0.25 между знаците.
	const struct { const TCHAR* Digit; TArray<double> Lengths; } Rhythms[] =
	{
		{ TEXT("7"), { 0.75, 0.75, 0.25, 0.25, 0.25 } }, { TEXT("2"), { 0.25, 0.25, 0.75, 0.75, 0.75 } }, { TEXT("5"), { 0.25, 0.25, 0.25, 0.25, 0.25 } },
	};
	for (const auto& Rhythm : Rhythms)
	{
		const FMorseMessage One(Rhythm.Digit);
		double Time = 0.0;
		TestEqual(FString(Rhythm.Digit) + TEXT(": пет знака"), One.GetMarks().Num(), 5);
		for (int32 Index = 0; Index < One.GetMarks().Num(); ++Index)
		{
			TestEqual(FString::Printf(TEXT("%s, знак %d: начало"), Rhythm.Digit, Index + 1), One.GetMarks()[Index].Start, Time, 1e-6);
			TestEqual(FString::Printf(TEXT("%s, знак %d: край"), Rhythm.Digit, Index + 1), One.GetMarks()[Index].End, Time + Rhythm.Lengths[Index], 1e-6);
			Time += Rhythm.Lengths[Index] + 0.25;
		}
	}

	const FMorseMessage Code(TEXT("725"));
	TestEqual(TEXT("725: 15 знака"), Code.GetMarks().Num(), 15);
	TestEqual(TEXT("Между 7 и 2 има 2 секунди"), Code.GetMarks()[5].Start - Code.GetMarks()[4].End, 2.0, 1e-6);
	TestEqual(TEXT("Между 2 и 5 има 2 секунди"), Code.GetMarks()[10].Start - Code.GetMarks()[9].End, 2.0, 1e-6);
	TestEqual(TEXT("Преди повторение има 4 секунди"), Code.GetPeriod() - Code.GetMarks().Last().End, 4.0, 1e-6);
	TestEqual(TEXT("Цялото съобщение е 17.25 секунди"), Code.GetPeriod(), 17.25, 1e-6);
	TestEqual(TEXT("Преди началото е тихо"), Code.FindMark(-0.1), static_cast<int32>(INDEX_NONE));
	TestEqual(TEXT("Повтаря се"), Code.FindMark(17.25 * 3 + 0.1), 0);
	TestEqual(TEXT("В паузата преди повторение е тихо"), Code.FindMark(17.25 - 0.1), static_cast<int32>(INDEX_NONE));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTapeFilterTest, "Nerey.Puzzle4.Filter", UnitFlags)
bool FTapeFilterTest::RunTest(const FString&)
{
	const FMorseMessage Code(TEXT("725"));
	for (int32 Position = 1; Position <= FTapeFilter::Positions; ++Position)
	{
		int32 Same = 0;
		int32 Count = 0;
		for (double Time = 0.0; Time < Code.GetPeriod() * 4.0; Time += 0.01, ++Count)
		{
			const bool bTone = Code.FindMark(Time) != INDEX_NONE;
			Same += FTapeFilter::IsLampOn(bTone, Time, Position) == bTone ? 1 : 0;
		}
		const double Share = static_cast<double>(Same) / Count;
		const float Clarity = FTapeFilter::GetClarity(Position);
		const FString Name = FString::Printf(TEXT("Позиция %d (яснота %.2f, лампичката е вярна %.0f%%)"), Position, Clarity, Share * 100.0);
		AddInfo(Name);
		if (Position == 4)
		{
			TestTrue(Name + TEXT(": напълно ясна"), Clarity == 1.f && Same == Count);
		}
		else if (Position == 3 || Position == 5)
		{
			TestTrue(Name + TEXT(": частично ясна"), Clarity > 0.3f && Clarity < 0.8f && Share > 0.6 && Share < 0.9);
		}
		else
		{
			TestTrue(Name + TEXT(": само шум"), Clarity < 0.2f && Share > 0.35 && Share < 0.65);
		}
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTapeRecorderTest, "Nerey.Puzzle4.Recorder", UnitFlags)
bool FTapeRecorderTest::RunTest(const FString&)
{
	FTestWorldWrapper Wrapper;
	if (!Wrapper.CreateTestWorld(EWorldType::Game) || !Wrapper.BeginPlayInTestWorld())
	{
		Wrapper.ForwardErrorMessages(this);
		return false;
	}
	UWorld* World = Wrapper.GetTestWorld();
	UItemDefinition* Tape = NewObject<UItemDefinition>();
	ANereyCharacter* Hero = World->SpawnActor<ANereyCharacter>();
	ATapeRecorder* Recorder = World->SpawnActorDeferred<ATapeRecorder>(ATapeRecorder::StaticClass(), FTransform(FVector(300.0, 0.0, 0.0)));
	FindFProperty<FObjectProperty>(ATapeRecorder::StaticClass(), TEXT("TapeItem"))->SetObjectPropertyValue_InContainer(Recorder, Tape);
	Recorder->FinishSpawning(FTransform(FVector(300.0, 0.0, 0.0)));

	Recorder->Interact(*Hero, Recorder->GetPlayPart());
	Recorder->Interact(*Hero, Recorder->GetBodyPart());
	TestFalse(TEXT("Без лента не тръгва"), Recorder->HasTape() || Recorder->IsPlaying());
	Hero->GetInventory()->Add(Tape);
	Recorder->Interact(*Hero, Recorder->GetBodyPart());
	TestTrue(TEXT("Лентата е сложена и вече не е в инвентара"), Recorder->HasTape() && !Hero->GetInventory()->Contains(Tape));
	TestFalse(TEXT("Сама не тръгва"), Recorder->IsPlaying());

	const auto SetFilter = [&](int32 Position)
	{
		for (int32 Turn = 0; Turn < FTapeFilter::Positions && Recorder->GetFilter() != Position; ++Turn)
		{
			Recorder->Interact(*Hero, Recorder->GetKnobPart());
		}
		TestEqual(TEXT("Филтърът е на позиция"), Recorder->GetFilter(), Position);
	};
	const FString Expected = TEXT("− − · · ·/· · − − −/· · · · ·");
	for (const int32 Position : { 4, 1, 3 })
	{
		SetFilter(Position);
		Recorder->Interact(*Hero, Recorder->GetPlayPart());
		TestTrue(TEXT("Записът тръгва"), Recorder->IsPlaying());
		TArray<FString> Spoken;
		// Две повторения подред.
		FMorseListener Heard[2];
		constexpr float Step = 0.01f;
		while (Recorder->GetMorseTime() < 17.25 * 2 - 0.5)
		{
			Wrapper.TickTestWorld(Step);
			if (!Recorder->GetSpokenLine().IsEmpty())
			{
				Spoken.AddUnique(Recorder->GetSpokenLine().ToString());
				TestFalse(TEXT("Докато говори, лампичката не мига"), Recorder->IsLampOn());
			}
			const double Time = Recorder->GetMorseTime();
			Heard[Time < 17.0 ? 0 : 1].Add(Time, Recorder->IsLampOn());
		}
		TestEqual(TEXT("Капитанът казва и двете изречения"), FString::Join(Spoken, TEXT(" ")), FString(TEXT("ЦЕРБЕР слуша гласовете ни. Затова ще го кажа на стария език.")));
		for (const FMorseListener& One : Heard)
		{
			TestEqual(FString::Printf(TEXT("Филтър %d: по лампичката се чете 725"), Position), One.GetSigns() == Expected, Position == 4);
		}
		if (Position == 4)
		{
			TestEqual(TEXT("Повторението е след 17.25 секунди"), Heard[1].Marks[0].Key - Heard[0].Marks[0].Key, 17.25, 0.03);
		}
		Recorder->Interact(*Hero, Recorder->GetPlayPart());
		TickFor(Wrapper, 0.1f);
		TestFalse(TEXT("Спряната лента мълчи и не свети"), Recorder->IsPlaying() || Recorder->IsLampOn());
	}
	Wrapper.ForwardErrorMessages(this);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTerminalTest, "Nerey.Puzzle4.Terminal", UnitFlags)
bool FTerminalTest::RunTest(const FString&)
{
	FTestWorldWrapper Wrapper;
	if (!Wrapper.CreateTestWorld(EWorldType::Game) || !Wrapper.BeginPlayInTestWorld())
	{
		Wrapper.ForwardErrorMessages(this);
		return false;
	}
	UWorld* World = Wrapper.GetTestWorld();
	ANereyCharacter* Hero = World->SpawnActor<ANereyCharacter>();
	ACerberusTerminal* Terminal = World->SpawnActor<ACerberusTerminal>(FVector(300.0, 0.0, 0.0), FRotator::ZeroRotator);
	AHingedDoor* Door = World->SpawnActorDeferred<AHingedDoor>(AHingedDoor::StaticClass(), FTransform(FVector(600.0, 0.0, 0.0)));
	FindFProperty<FBoolProperty>(AHingedDoor::StaticClass(), TEXT("bLocked"))->SetPropertyValue_InContainer(Door, true);
	Door->FinishSpawning(FTransform(FVector(600.0, 0.0, 0.0)));
	Terminal->AddReceiver(Door);
	const auto Enter = [&](const FString& Code)
	{
		for (const TCHAR Digit : Code)
		{
			Terminal->Interact(*Hero, Terminal->GetButtonPart(Digit - TEXT('0')));
		}
		TestEqual(TEXT("Въведеното се вижда"), Terminal->GetEntered(), Code);
	};

	for (const TCHAR* Wrong : { TEXT("527"), TEXT("752"), TEXT("000"), TEXT("724") })
	{
		Enter(Wrong);
		TickFor(Wrapper, 0.6f);
		TestTrue(FString(Wrong) + TEXT(": отказан"), Terminal->IsShowingError() && Terminal->GetShownText().ToString().Contains(TEXT("ГРЕШЕН КОД")));
		TickFor(Wrapper, 4.6f);
		TestTrue(FString(Wrong) + TEXT(": близо 5 секунди е блокиран"), Terminal->IsShowingError() && !Terminal->PressButton(7));
		TickFor(Wrapper, 0.4f);
		TestTrue(FString(Wrong) + TEXT(": после пак приема"), !Terminal->IsShowingError() && Terminal->GetEntered().IsEmpty());
		TestTrue(FString(Wrong) + TEXT(": вратата е заключена"), Door->IsLocked() && !Terminal->IsSolved() && Hero->GetWatch()->GetRememberedCode().IsEmpty());
	}

	Enter(TEXT("725"));
	TickFor(Wrapper, 0.6f);
	TestTrue(TEXT("725 е приет"), Terminal->IsSolved());
	TestEqual(TEXT("Съобщението"), Terminal->GetShownText().ToString().Replace(TEXT("\n"), TEXT(" ")),
		FString(TEXT("КОД ПРИЕТ. ИЗСТРЕЛВАНЕТО СЕ СПИРА ОТ РАКЕТНИЯ ОТСЕК, С ДВА КЛЮЧА. САМОУНИЩОЖЕНИЕТО Е НЕОБРАТИМО")));
	TestEqual(TEXT("Часовникът помни кода"), Hero->GetWatch()->GetRememberedCode(), FString(TEXT("725")));
	TestTrue(TEXT("Кодът се чете на часовника"), Hero->GetWatch()->GetShownMessage().ToString().Contains(TEXT("725")));
	TickFor(Wrapper, 3.f);
	TestTrue(TEXT("Вратата към прохода е отворена"), Door->IsFullyOpen());
	TestFalse(TEXT("След това терминалът не приема цифри"), Terminal->PressButton(1));

	const UItemDefinition* Telegram = LoadObject<UItemDefinition>(nullptr, TEXT("/Game/Nerey/Items/DA_Telegram.DA_Telegram"));
	if (TestNotNull(TEXT("Телеграмата"), Telegram))
	{
		TestEqual(TEXT("Текстът на телеграмата"), Telegram->Document.ToString().Replace(TEXT("\n"), TEXT(" ")),
			FString(TEXT("ДЕФЕКТЪТ Е ИЗВЕСТЕН. ИЗКЛЮЧВАНЕТО СЕ ЗАБРАНЯВА. ЦЕРБЕР ОСТАВА АКТИВЕН.")));
	}
	Wrapper.ForwardErrorMessages(this);
	return true;
}

/** Всички 216 комбинации, преди и след отказа на клапана, и числата от дизайна. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FReactorRuleTest, "Nerey.Puzzle5.Rule", UnitFlags)
bool FReactorRuleTest::RunTest(const FString&)
{
	const FReactorRule::FReadings Start = FReactorRule::Evaluate(FReactorRule::GetStart(), false);
	TestTrue(TEXT("В началото: мощност 15, температура 30, налягане 25"), Start[0] == 15 && Start[1] == 30 && Start[2] == 25);
	for (const bool bFault : { false, true })
	{
		TArray<FString> Right;
		int32 Count = 0;
		for (int32 A = 0; A <= 5; ++A)
		{
			for (int32 B = 0; B <= 5; ++B)
			{
				for (int32 V = 0; V <= 5; ++V)
				{
					FReactorRule::FLevers Levers;
					Levers[0] = A;
					Levers[1] = B;
					Levers[2] = V;
					const FReactorRule::FReadings Now = FReactorRule::Evaluate(Levers, bFault);
					// Формулите от GDD.md, написани тук отделно.
					const int32 Power = FMath::Max(0, 20 * A - 5 * B), Heat = 20 + 20 * A - 10 * B, Pressure = 10 + 15 * A - 10 * V + (bFault ? 20 : 0);
					const bool bRight = Power >= 60 && Power <= 70 && Heat >= 50 && Heat <= 65 && Pressure >= 35 && Pressure <= 45;
					const FString Name = FString::Printf(TEXT("А%d Б%d В%d"), A, B, V);
					TestTrue(Name + TEXT(": уредите"), Now[0] == Power && Now[1] == Heat && Now[2] == Pressure);
					TestEqual(Name + TEXT(": зеленото"), FReactorRule::AreAllGreen(Now), bRight);
					if (FReactorRule::AreAllGreen(Now))
					{
						Right.Add(Name);
					}
					++Count;
				}
			}
		}
		TestEqual(TEXT("Проверени комбинации"), Count, 216);
		TestTrue(bFault ? TEXT("След отказа е вярна само А4 Б4 В5") : TEXT("Преди отказа е вярна само А4 Б4 В3"),
			Right.Num() == 1 && Right[0] == (bFault ? TEXT("А4 Б4 В5") : TEXT("А4 Б4 В3")));
	}
	return true;
}

/** Броенето само: пауза, нулиране, отказът е веднъж. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FReactorHoldTest, "Nerey.Puzzle5.Hold", UnitFlags)
bool FReactorHoldTest::RunTest(const FString&)
{
	constexpr float Step = 0.25f;
	FReactorHold Hold;
	int32 Faults = 0, Resets = 0, Done = 0;
	const auto Run = [&](bool bGreen, float Seconds)
	{
		for (float Time = 0.f; Time < Seconds; Time += Step)
		{
			const EReactorEvent Event = Hold.Advance(bGreen, Step);
			Faults += Event == EReactorEvent::Fault ? 1 : 0;
			Resets += Event == EReactorEvent::Reset ? 1 : 0;
			Done += Event == EReactorEvent::Done ? 1 : 0;
		}
	};
	Run(false, 60.f);
	TestTrue(TEXT("Извън зеленото не се брои и няма какво да се нулира"), Hold.Held == 0.f && Resets == 0);
	Run(true, 10.f);
	TestEqual(TEXT("10 секунди"), Hold.Held, 10.f);
	Run(false, 9.75f);
	TestTrue(TEXT("Почти 10 секунди навън: само пауза"), Hold.Held == 10.f && Resets == 0);
	Run(true, 4.75f);
	TestTrue(TEXT("Продължава оттам, а отказът още не е дошъл"), Hold.Held == 14.75f && Hold.Outside == 0.f && Faults == 0);
	Run(true, 0.25f);
	TestTrue(TEXT("На 15-ата секунда клапанът отказва"), Faults == 1 && Hold.bFault && Hold.Held == 15.f);
	Run(false, 10.f);
	TestTrue(TEXT("10 секунди навън нулират, но отказът остава"), Resets == 1 && Hold.Held == 0.f && Hold.bFault);
	Run(true, 29.75f);
	TestTrue(TEXT("Вторият път няма нов отказ"), Faults == 1 && Done == 0);
	Run(true, 0.25f);
	TestTrue(TEXT("30 секунди: готово"), Done == 1);
	return true;
}

/** Целият пулт с истинско време: стрелки, отказ, пауза, нулиране, прегряване, лампи, решетка, часовник. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FReactorConsoleTest, "Nerey.Puzzle5.Console", UnitFlags)
bool FReactorConsoleTest::RunTest(const FString&)
{
	FTestWorldWrapper Wrapper;
	if (!Wrapper.CreateTestWorld(EWorldType::Game) || !Wrapper.BeginPlayInTestWorld())
	{
		Wrapper.ForwardErrorMessages(this);
		return false;
	}
	UWorld* World = Wrapper.GetTestWorld();
	AReactorConsole* Console = World->SpawnActor<AReactorConsole>();
	const FTransform Place(FVector(900.0, 0.0, 0.0));
	AHingedDoor* Grille = World->SpawnActorDeferred<AHingedDoor>(AHingedDoor::StaticClass(), Place);
	FindFProperty<FBoolProperty>(AHingedDoor::StaticClass(), TEXT("bLocked"))->SetPropertyValue_InContainer(Grille, true);
	FindFProperty<FIntProperty>(AHingedDoor::StaticClass(), TEXT("OpensAfterPuzzle"))->SetPropertyValue_InContainer(Grille, 5);
	Grille->FinishSpawning(Place);
	ANereyLamp* Lamp = World->SpawnActor<ANereyLamp>(FVector(1200.0, 0.0, 0.0), FRotator::ZeroRotator);
	FindFProperty<FFloatProperty>(ANereyLamp::StaticClass(), TEXT("SolvedDelay"))->SetPropertyValue_InContainer(Lamp, 1.5f);
	Console->AddReceiver(Grille);
	Console->AddReceiver(Lamp);

	const auto Says = [&](const TCHAR* Text) { return Console->GetShownText().ToString().Contains(Text); };
	const auto Set = [&](int32 A, int32 B, int32 V)
	{
		// Охлаждането е първо, за да не прегрее по пътя.
		const int32 Wanted[] = { A, B, V };
		for (const int32 Lever : { 1, 0, 2 })
		{
			while (Console->GetLever(Lever) != Wanted[Lever] && Console->MoveLever(Lever, Console->GetLever(Lever) < Wanted[Lever])) {}
			TestEqual(TEXT("Лостът е на мястото си"), Console->GetLever(Lever), Wanted[Lever]);
		}
	};
	TickFor(Wrapper, 0.1f);
	TestTrue(TEXT("Начало: А1 Б1 В0"), Console->GetLever(0) == 1 && Console->GetLever(1) == 1 && Console->GetLever(2) == 0);
	TestTrue(TEXT("Екранът казва, че няма захранване"), Says(TEXT("РЕАКТОРЪТ Е В АВАРИЕН РЕЖИМ")) && Says(TEXT("РАКЕТЕН ОТСЕК И ДВИГАТЕЛИ:\nБЕЗ ЗАХРАНВАНЕ")));
	TestFalse(TEXT("Под 0 лостът не слиза"), Console->MoveLever(2, false));

	// Стрелките: плавно, за около 3 секунди.
	Console->MoveLever(0, true);
	TickFor(Wrapper, 0.3f);
	TestTrue(TEXT("Мощността тръгва плавно"), Console->GetShown(0) > 15.5f && Console->GetShown(0) < 25.f);
	TickFor(Wrapper, 2.f);
	TestTrue(TEXT("След 2.3 секунди още не е стигнала"), Console->GetShown(0) < 35.f);
	TickFor(Wrapper, 0.8f);
	TestTrue(TEXT("След 3 секунди е 35, 50 и 40"), Console->GetShown(0) == 35.f && Console->GetShown(1) == 50.f && Console->GetShown(2) == 40.f);

	// Прегряване: А4 Б0 дава 100 градуса.
	Set(4, 0, 0);
	TickFor(Wrapper, 3.2f);
	TestTrue(TEXT("Прегряване: лостовете са в началото и са блокирани"), Console->IsBlocked() && Console->GetLever(0) == 1 && Console->GetLever(1) == 1 && Console->GetLever(2) == 0);
	TestTrue(TEXT("Екранът го казва"), Says(TEXT("АВАРИЙНО СПИРАНЕ")));
	TestFalse(TEXT("Блокираният лост не мърда"), Console->MoveLever(0, true));
	float Blocked = 0.f;
	while (Console->IsBlocked() && Blocked < 12.f)
	{
		TickFor(Wrapper, 0.1f);
		Blocked += 0.1f;
	}
	TestTrue(TEXT("Освобождават се до 10 секунди и не спира пак"), Blocked > 6.f && Blocked < 10.2f);
	TickFor(Wrapper, 1.f);
	TestTrue(TEXT("Играта продължава"), !Console->IsBlocked() && Console->GetShown(1) == 30.f && !Console->IsSolved());
	// 90 градуса още не е прегряване.
	Set(4, 1, 0);
	TickFor(Wrapper, 3.5f);
	TestTrue(TEXT("90 градуса не спират реактора"), !Console->IsBlocked() && Console->GetShown(1) == 90.f);

	// Вярното положение, пауза и продължаване.
	Set(4, 4, 3);
	TickFor(Wrapper, 3.2f);
	TestTrue(TEXT("А4 Б4 В3 е в зелено и броенето тръгва"), Console->IsGreen() && Console->GetHold().Held > 0.f && Says(TEXT("ЗАДРЪЖ ОЩЕ")));
	TickFor(Wrapper, 5.f);
	Set(4, 4, 1);
	TickFor(Wrapper, 3.f);
	const float Held = Console->GetHold().Held;
	TestTrue(TEXT("Извън зеленото е пауза"), Held > 4.f && Says(TEXT("ПАУЗА")));
	TickFor(Wrapper, 2.f);
	TestEqual(TEXT("На пауза числото стои"), Console->GetHold().Held, Held);
	Set(4, 4, 3);
	TickFor(Wrapper, 3.5f);
	TestTrue(TEXT("После продължава оттам"), Console->IsGreen() && Console->GetHold().Held >= Held && !Console->GetHold().bFault);

	// Отказът на клапана.
	while (!Console->GetHold().bFault && Console->GetHold().Held < 20.f && Console->IsGreen())
	{
		TickFor(Wrapper, 0.1f);
	}
	TestTrue(TEXT("Отказът е на 15-ата секунда"), Console->GetHold().bFault && FMath::IsNearlyEqual(Console->GetHold().Held, 15.f, 0.2f));
	TickFor(Wrapper, 3.2f);
	TestTrue(TEXT("Налягането е +20 и вече не е в зелено"), Console->GetShown(2) == 60.f && !Console->IsGreen());
	TestTrue(TEXT("Екранът казва отказа"), Says(TEXT("ОТКАЗ НА КЛАПАН: НАЛЯГАНЕ +20")));
	TickFor(Wrapper, 9.f);
	TestTrue(TEXT("След 10 секунди броенето е от начало, а отказът остава"), Console->GetHold().Held == 0.f && Console->GetHold().bFault && !Console->IsBlocked());

	// И прегряването не поправя клапана.
	Set(4, 0, 5);
	TickFor(Wrapper, 14.f);
	TestTrue(TEXT("След аварийно спиране клапанът още е отказал"), !Console->IsBlocked() && Console->GetHold().bFault && Console->GetShown(2) == 45.f);

	Set(4, 4, 3);
	TickFor(Wrapper, 5.f);
	TestTrue(TEXT("Старото решение вече не е вярно"), !Console->IsGreen());
	Set(4, 4, 5);
	TickFor(Wrapper, 25.f);
	TestTrue(TEXT("Преди 30 секунди още не е решена"), Console->IsGreen() && !Console->IsSolved() && Grille->IsLocked() && Lamp->GetBrightness() == 0.f);
	while (!Console->IsSolved() && Console->IsGreen() && Console->GetHold().Held < 32.f)
	{
		TickFor(Wrapper, 0.1f);
	}
	TestTrue(TEXT("30 секунди в зелено я решават"), Console->IsSolved() && Console->GetHold().Held >= 30.f && Console->GetHold().Held < 30.3f);
	TestTrue(TEXT("Екранът казва, че има захранване"), Says(TEXT("РЕАКТОРЪТ РАБОТИ")) && Says(TEXT("ДВИГАТЕЛИ: ЗАРЕЖДАТ")));
	TestTrue(TEXT("Лампата чака реда си"), Lamp->GetBrightness() == 0.f);
	TestFalse(TEXT("После лостовете не мърдат"), Console->MoveLever(0, true));

	// Запис точно сега, преди решетката да е тръгнала.
	FActorRecord Record;
	Grille->SaveState(Record);
	TickFor(Wrapper, 4.f);
	TestTrue(TEXT("Лампата свети, решетката се отваря"), Lamp->GetBrightness() == 1.f && Grille->IsFullyOpen());

	AReactorConsole* Restored = World->SpawnActor<AReactorConsole>(FVector(3000.0, 0.0, 0.0), FRotator::ZeroRotator);
	Grille->LoadState(Record);
	TestTrue(TEXT("Записът помни още затворената решетка"), Grille->IsFullyClosed());
	Restored->AddReceiver(Grille);
	Restored->RestoreSolved();
	TickFor(Wrapper, 0.5f);
	TestTrue(TEXT("От запис: решена, в зелено, А4 Б4 В5"), Restored->IsSolved() && Restored->IsGreen() && Restored->GetLever(0) == 4 && Restored->GetLever(1) == 4 && Restored->GetLever(2) == 5);
	TestTrue(TEXT("От запис решетката е отворена"), Grille->IsFullyOpen() && !Grille->IsLocked());
	Wrapper.ForwardErrorMessages(this);
	return true;
}

/** Шифърът: цифрите от лентата, набрани на телефона, дават точно думата на ключалката. Ключалката иска първо карта. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FReactorLockTest, "Nerey.Puzzle5.Lock", UnitFlags)
bool FReactorLockTest::RunTest(const FString&)
{
	TestEqual(TEXT("22 е B"), FPhoneCipher::Decode(TEXT("22")), FString(TEXT("B")));
	TestEqual(TEXT("7777 е S"), FPhoneCipher::Decode(TEXT("7777")), FString(TEXT("S")));
	for (const TCHAR* Bad : { TEXT(""), TEXT("1"), TEXT("0"), TEXT("23"), TEXT("2222"), TEXT("77777") })
	{
		TestTrue(FString(TEXT("Няма такава буква: ")) + Bad, FPhoneCipher::Decode(Bad).IsEmpty());
	}
	TSet<FString> Seen;
	for (TCHAR Letter = TEXT('A'); Letter <= TEXT('Z'); ++Letter)
	{
		const FString Presses = FPhoneCipher::Encode(Letter);
		TestEqual(TEXT("Буквата се връща същата"), FPhoneCipher::Decode(Presses), FString::Chr(Letter));
		Seen.Add(Presses);
	}
	TestEqual(TEXT("26 различни набирания"), Seen.Num(), 26);

	FTestWorldWrapper Wrapper;
	if (!Wrapper.CreateTestWorld(EWorldType::Game) || !Wrapper.BeginPlayInTestWorld())
	{
		Wrapper.ForwardErrorMessages(this);
		return false;
	}
	UWorld* World = Wrapper.GetTestWorld();
	ANereyCharacter* Hero = World->SpawnActor<ANereyCharacter>();
	UItemDefinition* First = NewObject<UItemDefinition>();
	UItemDefinition* Second = NewObject<UItemDefinition>();
	UItemDefinition* Card = NewObject<UItemDefinition>();

	// Втората лента: какво казва капитанът и че двете ленти се сменят без загуба.
	ATapeRecorder* Recorder = World->SpawnActorDeferred<ATapeRecorder>(ATapeRecorder::StaticClass(), FTransform(FVector(300.0, 0.0, 0.0)));
	FindFProperty<FObjectProperty>(ATapeRecorder::StaticClass(), TEXT("TapeItem"))->SetObjectPropertyValue_InContainer(Recorder, First);
	FindFProperty<FObjectProperty>(ATapeRecorder::StaticClass(), TEXT("SecondItem"))->SetObjectPropertyValue_InContainer(Recorder, Second);
	Recorder->FinishSpawning(FTransform(FVector(300.0, 0.0, 0.0)));
	Hero->GetInventory()->Add(First);
	Recorder->Interact(*Hero, Recorder->GetBodyPart());
	TestTrue(TEXT("Първата лента е вътре"), Recorder->HasTape() && !Recorder->HasSecondTape());
	Hero->GetInventory()->Add(Second);
	Recorder->Interact(*Hero, Recorder->GetPlayPart());
	Recorder->Interact(*Hero, Recorder->GetBodyPart());
	TestTrue(TEXT("Смяна: втората е вътре, първата е при играча, записът е спрян"), Recorder->HasSecondTape() && !Recorder->IsPlaying() && Hero->GetInventory()->Contains(First) && !Hero->GetInventory()->Contains(Second));
	Recorder->Interact(*Hero, Recorder->GetPlayPart());
	TArray<FString> Spoken;
	int32 Starts = 0;
	FString Last;
	for (float Time = 0.f; Time < 45.f; Time += 0.05f)
	{
		Wrapper.TickTestWorld(0.05f);
		const FString Line = Recorder->GetSpokenLine().ToString();
		if (Line != Last && !Line.IsEmpty())
		{
			Spoken.AddUnique(Line);
			Starts += Line == Spoken[0] ? 1 : 0;
		}
		Last = Line;
		TestFalse(TEXT("Втората лента няма морзов код"), Recorder->IsLampOn());
	}
	TestTrue(TEXT("Записът се повтаря"), Starts >= 2 && Recorder->IsPlaying());
	FString Word;
	for (const FString& Line : Spoken)
	{
		Word += FPhoneCipher::Decode(Line.Replace(TEXT(" "), TEXT("")));
	}
	FActorRecord Record;
	Recorder->SaveState(Record);
	ATapeRecorder* Copy = World->SpawnActor<ATapeRecorder>(FVector(600.0, 0.0, 0.0), FRotator::ZeroRotator);
	Copy->LoadState(Record);
	TestTrue(TEXT("Записът помни втората лента"), Copy->HasSecondTape());

	// Ключалката и вратата.
	const FTransform Place(FVector(900.0, 0.0, 0.0));
	AReactorLock* Lock = World->SpawnActorDeferred<AReactorLock>(AReactorLock::StaticClass(), Place);
	FindFProperty<FObjectProperty>(AReactorLock::StaticClass(), TEXT("CardItem"))->SetObjectPropertyValue_InContainer(Lock, Card);
	Lock->FinishSpawning(Place);
	const FTransform DoorPlace(FVector(1500.0, 0.0, 0.0));
	AHingedDoor* Door = World->SpawnActorDeferred<AHingedDoor>(AHingedDoor::StaticClass(), DoorPlace);
	FindFProperty<FBoolProperty>(AHingedDoor::StaticClass(), TEXT("bLocked"))->SetPropertyValue_InContainer(Door, true);
	Door->FinishSpawning(DoorPlace);
	Lock->AddReceiver(Door);
	TestEqual(TEXT("Цифрите от лентата дават думата на ключалката"), Word, Lock->GetWord());
	TestEqual(TEXT("Думата е с 4 букви"), Lock->GetWord().Len(), 4);

	const auto Type = [&](const FString& Text)
	{
		for (const TCHAR Letter : Text)
		{
			Lock->Interact(*Hero, Lock->GetKeyPart(Letter - TEXT('A')));
		}
	};
	Type(TEXT("MORE"));
	TickFor(Wrapper, 1.f);
	TestTrue(TEXT("Без карта думата не помага"), !Lock->HasCard() && !Lock->IsSolved() && Lock->GetEntered().IsEmpty() && Door->IsLocked());
	Hero->GetInventory()->Add(Card);
	Lock->Interact(*Hero, Lock->GetReaderPart());
	TestTrue(TEXT("Картата е приета и остава у играча"), Lock->HasCard() && Hero->GetInventory()->Contains(Card) && Door->IsLocked());
	Type(TEXT("MOM"));
	Lock->PressKey(AReactorLock::ClearKey);
	TestEqual(TEXT("Изтриването маха само последната буква"), Lock->GetEntered(), FString(TEXT("MO")));
	Type(TEXT("ON"));
	TickFor(Wrapper, 0.8f);
	TestTrue(TEXT("Грешната дума блокира за малко"), Lock->IsShowingError() && !Lock->PressKey(0) && Door->IsLocked());
	TickFor(Wrapper, 3.f);
	TestTrue(TEXT("После пак приема"), !Lock->IsShowingError() && Lock->GetEntered().IsEmpty());
	Lock->SaveState(Record);
	AReactorLock* Half = World->SpawnActor<AReactorLock>(FVector(2100.0, 0.0, 0.0), FRotator::ZeroRotator);
	Half->LoadState(Record);
	TestTrue(TEXT("Записът помни само картата"), Half->HasCard() && !Half->IsSolved());
	Type(TEXT("MORE"));
	TickFor(Wrapper, 4.f);
	TestTrue(TEXT("MORE отваря вратата"), Lock->IsSolved() && !Door->IsLocked() && Door->IsFullyOpen());
	Lock->SaveState(Record);
	Half->LoadState(Record);
	TestTrue(TEXT("Записът помни отключената"), Half->IsSolved() && !Half->PressKey(0));
	Wrapper.ForwardErrorMessages(this);
	return true;
}

/** Всички 24 реда на превключвателите: верен е само 2, 4, 1, 3. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLaunchRuleTest, "Nerey.Puzzle6.Rule", UnitFlags)
bool FLaunchRuleTest::RunTest(const FString&)
{
	TestEqual(TEXT("Редът на екрана"), FLaunchRule::GetLaunchText(), FString(TEXT("3 – 1 – 4 – 2")));
	int32 Count = 0;
	TArray<TArray<int32>> Right;
	for (int32 A = 1; A <= 4; ++A)
	{
		for (int32 B = 1; B <= 4; ++B)
		{
			for (int32 C = 1; C <= 4; ++C)
			{
				const int32 D = 10 - A - B - C;
				if (A == B || A == C || B == C || D < 1 || D > 4 || D == A || D == B || D == C)
				{
					continue;
				}
				++Count;
				if (FLaunchRule::IsRightOrder({ A, B, C, D }))
				{
					Right.Add({ A, B, C, D });
				}
			}
		}
	}
	TestEqual(TEXT("Проверени редове"), Count, 24);
	TestTrue(TEXT("Верен е само 2, 4, 1, 3"), Right.Num() == 1 && Right[0] == TArray<int32>({ 2, 4, 1, 3 }));
	TestFalse(TEXT("Непълният ред не е верен"), FLaunchRule::IsRightOrder({ 2, 4, 1 }));

	FLaunchLock Lock;
	TestTrue(TEXT("2.75 секунди не стигат"), Lock.Advance(true, false, 2.75f) == ELaunchEvent::None && !Lock.IsOpen());
	Lock.Advance(false, false, 0.25f);
	TestTrue(TEXT("Пуснат ключ нулира трите секунди"), Lock.Advance(true, false, 2.75f) == ELaunchEvent::None && !Lock.IsOpen());
	TestTrue(TEXT("На третата секунда се отключва за 60"), Lock.Advance(true, false, 0.25f) == ELaunchEvent::Unlocked && Lock.Left == 60.f);
	Lock.Advance(false, false, 59.f);
	Lock.Advance(false, true, 100.f);
	TestTrue(TEXT("Докато се ползват превключвателите, времето стои"), Lock.Left == 1.f);
	TestTrue(TEXT("После изтича"), Lock.Advance(false, false, 1.f) == ELaunchEvent::Locked && !Lock.IsOpen());
	return true;
}

/** Целият пулт: един и два ключа, трите предмета, 60-те секунди, кодът, всички грешни редове, люкът и записът. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMissileConsoleTest, "Nerey.Puzzle6.Console", UnitFlags)
bool FMissileConsoleTest::RunTest(const FString&)
{
	FTestWorldWrapper Wrapper;
	if (!Wrapper.CreateTestWorld(EWorldType::Game) || !Wrapper.BeginPlayInTestWorld())
	{
		Wrapper.ForwardErrorMessages(this);
		return false;
	}
	UWorld* World = Wrapper.GetTestWorld();
	UStorySubsystem* Story = World->GetSubsystem<UStorySubsystem>();
	// Тестът е дълъг и чистенето на паметта минава през него: предметите се пазят изрично.
	TArray<TStrongObjectPtr<UItemDefinition>> Kept;
	const auto MakeItem = [&Kept](const TCHAR* Kind)
	{
		UItemDefinition* Item = NewObject<UItemDefinition>();
		Kept.Emplace(Item);
		Item->Kind = Kind;
		return Item;
	};
	UItemDefinition* Items[] = { MakeItem(TEXT("Key")), MakeItem(TEXT("Key")), MakeItem(TEXT("Strap")), MakeItem(TEXT("Screwdriver")), MakeItem(TEXT("Spring")) };
	FArrayProperty* KeyList = FindFProperty<FArrayProperty>(AMissileConsole::StaticClass(), TEXT("KeyItems"));
	const auto MakeConsole = [&](double X)
	{
		AMissileConsole* Made = World->SpawnActor<AMissileConsole>(FVector(X, 0.0, 0.0), FRotator::ZeroRotator);
		*KeyList->ContainerPtrToValuePtr<TArray<TObjectPtr<UItemDefinition>>>(Made) = { Items[0], Items[1] };
		return Made;
	};
	AMissileConsole* Console = MakeConsole(0.0);
	const FTransform HatchPlace(FVector(900.0, 0.0, 0.0));
	AHingedDoor* Hatch = World->SpawnActorDeferred<AHingedDoor>(AHingedDoor::StaticClass(), HatchPlace);
	FindFProperty<FBoolProperty>(AHingedDoor::StaticClass(), TEXT("bLocked"))->SetPropertyValue_InContainer(Hatch, true);
	Hatch->FinishSpawning(HatchPlace);
	Console->AddReceiver(Hatch);
	ANereyCharacter* Hero = World->SpawnActor<ANereyCharacter>(FVector(100.0, 200.0, 90.0), FRotator::ZeroRotator);
	Hero->GetCharacterMovement()->DisableMovement();
	UInventoryComponent* Bag = Hero->GetInventory();
	Hero->GetWatch()->RememberCode(TEXT("725"));
	// Героят се събужда след 9 секунди и вдига часовника: тогава ръката пуска всичко.
	TickFor(Wrapper, 9.5f);
	if (Hero->GetWatch()->IsRaised())
	{
		Hero->GetWatch()->Toggle();
	}
	TickFor(Wrapper, 1.5f);

	const auto Says = [&](const TCHAR* Text) { return Console->GetShownText().ToString().Contains(Text); };
	const auto StandAt = [&](int32 Lock) { Hero->SetActorLocation(FVector(100.0, Lock == 0 ? 200.0 : -200.0, 90.0)); };
	const auto Press = [&](int32 Lock) { Console->Interact(*Hero, Console->GetLockPart(Lock)); };
	const auto Hold = [&](int32 Lock, float Seconds)
	{
		Press(Lock);
		for (float Time = 0.f; Time < Seconds; Time += 0.02f)
		{
			Hero->HoldUse();
			Wrapper.TickTestWorld(0.02f);
		}
	};
	const auto Choose = [&](UItemDefinition* Item) { Bag->Select(Bag->GetItems().IndexOfByKey(Item)); };
	const auto Enter = [&](const TCHAR* Code) { for (; *Code; ++Code) { Console->PressButton(*Code - TEXT('0')); } };

	// Без ток.
	Bag->Add(Items[0]);
	Press(0);
	TestTrue(TEXT("Без ток пултът е тъмен и не приема ключ"), !Console->HasPower() && !Console->HasKey(0) && Bag->Contains(Items[0]) && Console->GetStatusText().IsEmpty());
	for (int32 Number = 1; Number <= 5; ++Number)
	{
		Story->CompletePuzzle(Number);
	}
	TickFor(Wrapper, 0.1f);
	const FString Status = Console->GetStatusText().ToString();
	TestTrue(TEXT("С тока: 4 ракети и редът"), Status.Contains(TEXT("РАКЕТА 1: ГОТОВА")) && Status.Contains(TEXT("РАКЕТА 4: ГОТОВА")) && Status.Contains(TEXT("РЕД НА ИЗСТРЕЛВАНЕ:\n3 – 1 – 4 – 2")));
	Press(1);
	TestTrue(TEXT("Без ключ 2 нищо не става"), !Console->HasKey(1));

	// Един ключ.
	Press(0);
	TestTrue(TEXT("Ключ 1 е в пулта, а не в инвентара"), Console->HasKey(0) && !Bag->Contains(Items[0]));
	Hold(0, 1.6f);
	TestTrue(TEXT("Един ключ: чака се вторият"), Console->IsTurned(0) && Says(TEXT("ЧАКА СЕ\nВТОРИ КЛЮЧ")));
	Hold(0, 4.f);
	TestFalse(TEXT("Един ключ не отключва"), Console->GetLaunchLock().IsOpen());
	TickFor(Wrapper, 1.f);
	TestTrue(TEXT("Пуснатият ключ се връща"), !Console->IsTurned(0) && Says(TEXT("ПУЛТЪТ Е ЗАКЛЮЧЕН")));
	Bag->Add(Items[1]);
	StandAt(1);
	Press(1);
	Hold(1, 4.f);
	TestTrue(TEXT("И само ключ 2 не стига"), Console->IsTurned(1) && Says(TEXT("ЧАКА СЕ\nВТОРИ КЛЮЧ")) && !Console->GetLaunchLock().IsOpen());
	TickFor(Wrapper, 1.f);
	StandAt(0);
	Press(0);
	StandAt(1);
	Hero->HoldUse();
	Wrapper.TickTestWorld(0.02f);
	Hero->HoldUse();
	Wrapper.TickTestWorld(0.02f);
	TickFor(Wrapper, 1.f);
	TestFalse(TEXT("От единия ключ другият не се държи: далеч е"), Console->IsTurned(0));

	// Каиш и отвертка.
	StandAt(0);
	for (const int32 Wrong : { 2, 3 })
	{
		Bag->Add(Items[Wrong]);
		Choose(Items[Wrong]);
		Press(0);
		TickFor(Wrapper, 0.3f);
		TestFalse(TEXT("Ръката първо носи предмета, ключът още не е завъртян"), Console->IsTurned(0));
		float Waited = 0.f;
		while (!Console->IsTurned(0) && Waited < 4.f)
		{
			TickFor(Wrapper, 0.1f);
			Waited += 0.1f;
		}
		TestTrue(TEXT("Грешният предмет държи за малко"), Console->IsTurned(0) && Console->GetHolder() != EKeyHolder::None && !Bag->Contains(Items[Wrong]));
		TickFor(Wrapper, 3.5f);
		TestTrue(TEXT("После ключът се връща, а предметът е пак в инвентара"), !Console->IsTurned(0) && Console->GetHolder() == EKeyHolder::None && Bag->Contains(Items[Wrong]));
		TestTrue(TEXT("Казва какво е станало"), Hero->GetNote().ToString().Contains(Wrong == 2 ? TEXT("изплъзна") : TEXT("падна")));
	}

	// Пружината. Играчът веднага отива при ключ 2: ръката му е за него.
	Bag->Add(Items[4]);
	Choose(Items[4]);
	Press(0);
	TickFor(Wrapper, 0.5f);
	StandAt(1);
	Hold(1, 2.f);
	TestTrue(TEXT("Довършването на пружината не отнема ключ 2"), Console->IsTurned(1) && Hero->GetWatch()->IsHolding(Console->GetKeyPivot(1)));
	StandAt(0);
	TickFor(Wrapper, 10.f);
	TestTrue(TEXT("Пружината държи ключа"), Console->IsTurned(0) && Console->GetHolder() == EKeyHolder::Spring && !Bag->Contains(Items[4]));
	TestFalse(TEXT("Заключената клавиатура не приема цифри"), Console->PressButton(7));
	TestFalse(TEXT("Заключените превключватели не мърдат"), Console->FlipSwitch(2));
	StandAt(1);
	Hold(1, 2.5f);
	TickFor(Wrapper, 1.f);
	TestFalse(TEXT("Под 3 секунди не отключват"), Console->GetLaunchLock().IsOpen());
	Hold(1, 5.f);
	TestTrue(TEXT("Двата ключа за 3 секунди отключват"), Console->GetLaunchLock().IsOpen() && Says(TEXT("ОТКЛЮЧЕН")));
	TickFor(Wrapper, 1.f);
	TestTrue(TEXT("После ключ 2 може да се пусне"), !Console->IsTurned(1) && Console->GetLaunchLock().IsOpen());

	// 60-те секунди.
	Console->PressButton(7);
	TickFor(Wrapper, 55.f);
	TestTrue(TEXT("Към 57-ата секунда още работи"), Console->GetLaunchLock().IsOpen());
	TickFor(Wrapper, 6.f);
	TestTrue(TEXT("След 60 секунди е заключен, а пружината стои"), !Console->GetLaunchLock().IsOpen() && Console->IsTurned(0) && Console->GetHolder() == EKeyHolder::Spring && Console->GetEntered().IsEmpty());
	Hold(1, 5.f);
	TestTrue(TEXT("Само ключ 2 го отключва пак"), Console->GetLaunchLock().IsOpen());

	// Кодът.
	Enter(TEXT("527"));
	TickFor(Wrapper, 0.6f);
	TestTrue(TEXT("Грешен код: блокиран"), Console->IsShowingError() && Says(TEXT("ГРЕШЕН КОД")) && !Console->PressButton(7));
	TickFor(Wrapper, 4.6f);
	TestTrue(TEXT("Близо 5 секунди"), Console->IsShowingError());
	TickFor(Wrapper, 0.4f);
	TestFalse(TEXT("После пак приема"), Console->IsShowingError());
	TestFalse(TEXT("Без код превключвателите не мърдат"), Console->FlipSwitch(2));
	Enter(TEXT("725"));
	TickFor(Wrapper, 0.6f);
	TestTrue(TEXT("725 е приет, но загадката не е решена"), Console->IsCodeAccepted() && !Console->IsSolved() && Hatch->IsLocked());

	// Превключвателите: времето стои, докато се ползват.
	Console->Interact(*Hero, Console->GetSwitchPart(3));
	TestTrue(TEXT("Превключвателят чака ръката"), Console->IsHandBusy() && !Console->IsSwitchUp(3));
	TickFor(Wrapper, 1.2f);
	const float Left = Console->GetLaunchLock().Left;
	TickFor(Wrapper, 70.f);
	TestTrue(TEXT("Докато се ползват, 60-те секунди не изтичат"), Console->GetLaunchLock().Left == Left && Console->IsSwitchUp(3) && Console->GetStatusText().ToString().Contains(TEXT("РАКЕТА 3: СПРЯНА")));
	Console->FlipSwitch(3);
	TestTrue(TEXT("Превключвателят може да се върне"), Console->GetOrder().IsEmpty());
	int32 Wrong = 0;
	for (int32 A = 1; A <= 4; ++A)
	{
		for (int32 B = 1; B <= 4; ++B)
		{
			for (int32 C = 1; C <= 4; ++C)
			{
				const int32 D = 10 - A - B - C;
				if (A == B || A == C || B == C || D < 1 || D > 4 || D == A || D == B || D == C || (A == 2 && B == 4 && C == 1))
				{
					continue;
				}
				for (const int32 Missile : { A, B, C, D })
				{
					TestTrue(TEXT("Превключвателят мърда"), Console->FlipSwitch(Missile));
				}
				const bool bReset = !Console->IsSolved() && Console->GetOrder().IsEmpty() && !Console->IsSwitchUp(1) && !Console->IsSwitchUp(2) && !Console->IsSwitchUp(3) && !Console->IsSwitchUp(4);
				TestTrue(FString::Printf(TEXT("%d %d %d %d връща и четирите"), A, B, C, D), bReset);
				Wrong += bReset ? 1 : 0;
			}
		}
	}
	TestEqual(TEXT("Грешни редове"), Wrong, 23);
	TestTrue(TEXT("Люкът още е затворен"), Hatch->IsLocked() && Story->GetProgress() == 5);
	for (const int32 Missile : { 2, 4, 1, 3 })
	{
		Console->FlipSwitch(Missile);
	}
	const FString Done = TEXT("ИЗСТРЕЛВАНЕ: ОТМЕНЕНО САМОУНИЩОЖЕНИЕ: АКТИВНО РАКЕТИТЕ СА НА БОРДА");
	TestTrue(TEXT("2, 4, 1, 3 спира изстрелването"), Console->IsSolved() && Story->GetProgress() == 6 && Story->IsLaunchStopped());
	TestTrue(TEXT("Още не е тихо: първо се чува релето"), !Console->IsSilent());
	TestEqual(TEXT("Екранът"), Console->GetStatusText().ToString().Replace(TEXT("\n"), TEXT(" ")), Done);
	TestEqual(TEXT("Часовникът показва същото"), Hero->GetWatch()->GetShownMessage().ToString().Replace(TEXT("\n"), TEXT(" ")), Done);
	FActorRecord Record;
	Hatch->SaveState(Record);
	TickFor(Wrapper, 1.f);
	TestTrue(TEXT("После идва тишината, а ръката с часовника чака"), Console->IsSilent() && !Hero->GetWatch()->IsRaised());
	TickFor(Wrapper, 2.f);
	TestTrue(TEXT("След 2 секунди часовникът се вдига"), Hero->GetWatch()->IsRaised());
	TickFor(Wrapper, 12.f);
	TestTrue(TEXT("Люкът се отваря"), Hatch->IsFullyOpen() && !Hatch->IsLocked());
	TestEqual(TEXT("И след свалянето съобщението остава"), Hero->GetWatch()->GetShownMessage().ToString().Replace(TEXT("\n"), TEXT(" ")), Done);
	TestFalse(TEXT("После превключвателите не мърдат"), Console->FlipSwitch(1));

	// Запис.
	AMissileConsole* Restored = MakeConsole(3000.0);
	Hatch->LoadState(Record);
	TestTrue(TEXT("Записът помни още затворения люк"), Hatch->IsFullyClosed());
	Restored->AddReceiver(Hatch);
	Restored->RestoreSolved();
	TickFor(Wrapper, 0.5f);
	TestTrue(TEXT("От запис: ключовете и пружината са на място, екранът е същият"), Restored->IsSolved() && Restored->HasKey(0) && Restored->HasKey(1) && Restored->IsTurned(0)
		&& Restored->GetHolder() == EKeyHolder::Spring && Restored->IsSwitchUp(1) && Restored->GetStatusText().ToString().Contains(TEXT("ОТМЕНЕНО")));
	TestTrue(TEXT("От запис люкът е отворен"), Hatch->IsFullyOpen() && !Hatch->IsLocked());
	Wrapper.ForwardErrorMessages(this);
	return true;
}

namespace
{
	/** Всички 24 реда на четирите ракети. */
	TArray<TArray<int32>> AllReleaseOrders()
	{
		TArray<TArray<int32>> Orders;
		for (int32 A = 1; A <= 4; ++A)
		{
			for (int32 B = 1; B <= 4; ++B)
			{
				for (int32 C = 1; C <= 4; ++C)
				{
					const int32 D = 10 - A - B - C;
					if (A != B && A != C && B != C && D >= 1 && D <= 4 && D != A && D != B && D != C)
					{
						Orders.Add({ A, B, C, D });
					}
				}
			}
		}
		return Orders;
	}

	/** Пуска помпите докрай към равновесието. */
	void PumpToLevel(ABallastConsole& Console)
	{
		for (int32 Axis = 0; Axis < 2; ++Axis)
		{
			const int32 Tilt = Console.GetRule().GetTilt()[Axis];
			for (int32 Step = 0; Step < FMath::Abs(Tilt); ++Step)
			{
				Console.StartPump(Axis, FMath::Sign(Tilt));
			}
		}
	}
}

/** Правилото на баласта: всички 24 реда, границите на помпите и наклонът. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBallastRuleTest, "Nerey.Puzzle7.Rule", UnitFlags)
bool FBallastRuleTest::RunTest(const FString&)
{
	const FIntPoint Corners[] = { FIntPoint(2, -2), FIntPoint(2, 2), FIntPoint(-2, -2), FIntPoint(-2, 2) };
	for (int32 Missile = 1; Missile <= 4; ++Missile)
	{
		FBallastRule Rule;
		TestTrue(TEXT("От равно се освобождава"), Rule.Release(Missile));
		TestTrue(FString::Printf(TEXT("Ракета %d вдига своя ъгъл с 2 деления"), Missile), Rule.GetTilt() == Corners[Missile - 1]);
		TestFalse(TEXT("При наклон следващата е блокирана"), Rule.Release(5 - Missile) || Rule.CanRelease(5 - Missile));
	}

	FBallastRule Pumps;
	for (int32 Axis = 0; Axis < 2; ++Axis)
	{
		for (const int32 Way : { -1, 1 })
		{
			int32 Steps = 0;
			while (Pumps.MovePump(Axis, Way) && Steps < 10)
			{
				++Steps;
			}
			TestTrue(TEXT("Помпата спира на 2 деления от средата"), Pumps.Pump[Axis] == 2 * Way && !Pumps.CanPump(Axis, Way));
		}
	}
	TestTrue(TEXT("Водата натиска своята страна надолу"), Pumps.GetTilt() == FIntPoint(-2, -2));

	const TArray<TArray<int32>> Orders = AllReleaseOrders();
	TestEqual(TEXT("Проверени редове"), Orders.Num(), 24);
	int32 Clean = 0;
	for (const TArray<int32>& Order : Orders)
	{
		const int32 Emergencies = FBallastRule().CountEmergencies(Order);
		TestTrue(TEXT("Всеки ред може да се довърши"), Emergencies != INDEX_NONE && Emergencies <= 2);
		// Без аварийно изравняване: втората и четвъртата са от срещуположния ъгъл.
		const bool bPaired = Order[0] + Order[1] == 5 && Order[2] + Order[3] == 5;
		TestEqual(FString::Printf(TEXT("Ред %s"), *FBallastRule::ToText(Order)), Emergencies == 0, bPaired);
		Clean += Emergencies == 0 ? 1 : 0;
	}
	TestEqual(TEXT("Редове без аварийно изравняване"), Clean, 8);
	TestEqual(TEXT("Препоръчаният ред"), FBallastRule::ToText(FBallastRule().GetBestOrder()), FString(TEXT("1, 4, 2, 3")));

	// Наклонът на корпуса.
	const double Angle = FMath::DegreesToRadians(FVector2D(2.0, 2.0).Size() * ABallastConsole::DegreesPerMark);
	TestTrue(TEXT("Две деления в двете посоки са около 6 градуса"), FMath::IsNearlyEqual(FMath::RadiansToDegrees(Angle), FHullTilt::MaxAngle, 0.1));
	TestTrue(TEXT("Вдигнат нос: предметите тръгват към кърмата"), FHullTilt::GetDownhill(FVector2D(5.0, 0.0)).X < -0.08 && FMath::IsNearlyZero(FHullTilt::GetDownhill(FVector2D(5.0, 0.0)).Y, 0.001));
	TestTrue(TEXT("Вдигнат десен борд: предметите тръгват наляво"), FHullTilt::GetDownhill(FVector2D(0.0, 5.0)).Y < -0.08);
	return true;
}

/** Целият пулт на баласта: лостът, помпите, блокирането, аварийното изравняване, всички редове и записът по средата. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBallastConsoleTest, "Nerey.Puzzle7.Console", UnitFlags)
bool FBallastConsoleTest::RunTest(const FString&)
{
	FTestWorldWrapper Wrapper;
	if (!Wrapper.CreateTestWorld(EWorldType::Game) || !Wrapper.BeginPlayInTestWorld())
	{
		Wrapper.ForwardErrorMessages(this);
		return false;
	}
	UWorld* World = Wrapper.GetTestWorld();
	UStorySubsystem* Story = World->GetSubsystem<UStorySubsystem>();
	UHullSubsystem* Hull = World->GetSubsystem<UHullSubsystem>();
	for (int32 Number = 1; Number <= 6; ++Number)
	{
		Story->CompletePuzzle(Number);
	}
	const auto Place = [&](AHingedDoor*& Door)
	{
		const FTransform Where(FVector(900.0, 0.0, 0.0));
		Door = World->SpawnActorDeferred<AHingedDoor>(AHingedDoor::StaticClass(), Where);
		FindFProperty<FBoolProperty>(AHingedDoor::StaticClass(), TEXT("bLocked"))->SetPropertyValue_InContainer(Door, true);
		FindFProperty<FIntProperty>(AHingedDoor::StaticClass(), TEXT("OpensAfterPuzzle"))->SetPropertyValue_InContainer(Door, 7);
		Door->FinishSpawning(Where);
	};
	AHingedDoor* Bridge = nullptr;
	Place(Bridge);
	ABallastConsole* Console = World->SpawnActor<ABallastConsole>(FVector::ZeroVector, FRotator::ZeroRotator);
	ALooseItem* Mug = World->SpawnActor<ALooseItem>(FVector(300.0, 0.0, 0.0), FRotator::ZeroRotator);
	ANereyCharacter* Hero = World->SpawnActor<ANereyCharacter>(FVector(110.0, 112.0, 90.0), FRotator::ZeroRotator);
	Hero->GetCharacterMovement()->DisableMovement();
	TickFor(Wrapper, 9.5f);
	const auto Run = [&](float Seconds) { for (float Time = 0.f; Time < Seconds; Time += 0.1f) { Wrapper.TickTestWorld(0.1f); } };
	const auto Press = [&](UPrimitiveComponent* Part) { Console->Interact(*Hero, Part); };
	const auto Hold = [&](float Seconds)
	{
		Press(Console->GetReleaseGrip());
		for (float Time = 0.f; Time < Seconds; Time += 0.02f)
		{
			Hero->HoldUse();
			Wrapper.TickTestWorld(0.02f);
		}
	};
	const auto Says = [&](const TCHAR* Text) { return Console->GetStatusText().ToString().Contains(Text); };
	const auto Asks = [&](UPrimitiveComponent* Part) { return Console->GetInteractionPrompt(*Hero, Part).ToString(); };

	// Лостът.
	Hold(3.5f);
	TestTrue(TEXT("Без избрана ракета лостът не прави нищо"), Console->GetRule().Released.IsEmpty() && Asks(Console->GetReleaseGrip()).Contains(TEXT("избери ракета")));
	Press(Console->GetMissileButton(1));
	Hold(2.6f);
	Run(0.3f);
	TestTrue(TEXT("Под 3 секунди ракетата остава"), Console->GetRule().Released.IsEmpty() && Console->GetSelected() == 1);
	Hold(4.2f);
	TestTrue(TEXT("След 3 секунди с ръка на лоста е освободена"), Console->GetRule().Released == TArray<int32>({ 1 }) && Console->IsReleasing());
	Run(3.f);
	TestTrue(TEXT("Докато е в шахтата, няма наклон"), Console->GetRule().IsLevel() && Hull->GetTilt().IsNearlyZero());
	TestFalse(TEXT("Втора не се пуска, докато първата пада"), Console->SelectMissile(4) && Console->ReleaseSelected());
	Run(12.f);
	TestTrue(TEXT("Носът и левият борд са вдигнати с 2"), Console->GetRule().GetTilt() == FIntPoint(2, -2) && Console->GetTiltText().ToString() == TEXT("ВДИГНАТО: НОС 2, ЛЯВО 2"));
	TestTrue(TEXT("Корпусът се накланя до около 6 градуса"), FMath::IsNearlyEqual(Hull->GetTilt().Size(), 6.0, 0.2) && Hull->GetTilt().X > 0.0 && Hull->GetTilt().Y < 0.0);
	TestTrue(TEXT("Предметите се плъзгат надолу: към кърмата и надясно"), Mug->GetOffset().X < -10.0 && Mug->GetOffset().Y > 10.0);
	const bool bCalm = UNereyUserSettings::Get().bCalm;
	UNereyUserSettings::Get().bCalm = false;
	const double Full = FMath::RadiansToDegrees(Hull->GetViewTurn().GetAngle());
	UNereyUserSettings::Get().bCalm = true;
	const double Soft = FMath::RadiansToDegrees(Hull->GetViewTurn().GetAngle());
	UNereyUserSettings::Get().bCalm = bCalm;
	TestTrue(TEXT("Намаленото тресене смекчава наклона"), Full > 5.5 && Soft < 2.2 && Soft > 1.0);
	Run(14.f);
	TestTrue(TEXT("Ракетата е на дъното, но наклонът блокира следващата"), !Console->IsReleasing() && Says(TEXT("БЛОКИРАНО")) && Asks(Console->GetReleaseGrip()).Contains(TEXT("изравни")));
	Hold(3.5f);
	TestTrue(TEXT("Помпите не се стигат от лоста за ракетите"), Asks(Console->GetPumpGrip(0, 1)).Contains(TEXT("Застани до лоста")));
	Press(Console->GetPumpGrip(0, 1));
	TestFalse(TEXT("И не тръгват"), Console->IsPumping());
	Hero->SetActorLocation(FVector(110.0, -111.0, 90.0));
	TestEqual(TEXT("Лостът при наклон не пуска"), Console->GetRule().Released.Num(), 1);

	// Помпите.
	Press(Console->GetPumpGrip(0, 1));
	Run(1.6f);
	TestTrue(TEXT("Едно деление трае около 2 секунди"), Console->IsPumping() && Console->GetRule().Pump.X == 0 && Console->GetShownTilt().X < 1.7);
	Run(1.6f);
	TestTrue(TEXT("Водата е в носа с 1"), !Console->IsPumping() && Console->GetRule().Pump.X == 1 && Console->GetRule().GetTilt().X == 1);
	Press(Console->GetPumpGrip(0, 1));
	TestTrue(TEXT("Третото деление не се приема"), Asks(Console->GetPumpGrip(0, 1)).Contains(TEXT("края")) && !Console->StartPump(0, 1));
	Press(Console->GetPumpGrip(1, -1));
	Press(Console->GetPumpGrip(1, -1));

	// Запис по средата: наклонът, водата и освободените ракети.
	Run(1.f);
	FActorRecord Middle;
	Console->SaveState(Middle);
	ABallastConsole* Loaded = World->SpawnActor<ABallastConsole>(FVector(5000.0, 0.0, 0.0), FRotator::ZeroRotator);
	Loaded->LoadState(Middle);
	TestTrue(TEXT("Записът по средата помни ракетите, водата и наклона"), Loaded->GetRule().Released == Console->GetRule().Released && Loaded->GetRule().Pump == Console->GetRule().Pump
		&& Loaded->GetRule().Lift == Console->GetRule().Lift && !Loaded->IsSolved() && !Loaded->IsReleasing() && !Loaded->IsPumping());
	PumpToLevel(*Loaded);
	Run(5.f);
	TestTrue(TEXT("И от него се играе нататък"), Loaded->GetRule().IsLevel() && Loaded->SelectMissile(4) && Loaded->ReleaseSelected());
	Loaded->Destroy();
	TestTrue(TEXT("Наклонът е нула"), Console->GetRule().IsLevel() && !Console->IsPumping());
	Run(8.f);
	TestTrue(TEXT("Корпусът пак е равен"), Hull->GetTilt().Size() < 0.05);

	// Ракета от същата страна: помпите не стигат.
	Console->SelectMissile(2);
	TestTrue(TEXT("2 след 1 се пуска"), Console->ReleaseSelected());
	Run(FReleaseTimeline::Lift + 1.f);
	TestTrue(TEXT("Помпите не стигат"), !Console->GetRule().CanLevel() && Says(TEXT("ПОМПИТЕ НЕ СТИГАТ")));
	FActorRecord Stuck;
	Console->SaveState(Stuck);
	Run(ABallastConsole::EmergencyDelay);
	TestTrue(TEXT("Аварийното изравняване тръгва само"), Console->IsEmergency() && Says(TEXT("АВАРИЙНО ИЗРАВНЯВАНЕ")) && !Console->StartPump(0, 1));
	Run(28.f);
	TestTrue(TEXT("Трае 30 секунди"), Console->IsEmergency());
	Run(3.f);
	TestTrue(TEXT("Наклонът и помпите са в средата и играта продължава"), !Console->IsEmergency() && Console->GetRule().IsLevel() && Console->GetRule().Pump == FIntPoint::ZeroValue && !Console->IsSolved());
	ABallastConsole* Other = World->SpawnActor<ABallastConsole>(FVector(5000.0, 0.0, 0.0), FRotator::ZeroRotator);
	Other->LoadState(Stuck);
	Run(40.f);
	TestTrue(TEXT("И запис преди аварийното изравняване не засяда"), Other->GetRule().IsLevel() && Other->GetRule().Released.Num() == 2);
	Other->Destroy();

	// До края.
	for (const int32 Missile : { 3, 4 })
	{
		Console->SelectMissile(Missile);
		TestTrue(TEXT("Останалите също се пускат"), Console->ReleaseSelected());
		Run(FReleaseTimeline::End + 0.5f);
		TestFalse(TEXT("Преди изравняване не е решена"), Console->IsSolved());
		PumpToLevel(*Console);
		Run(40.f);
	}
	TestTrue(TEXT("Четирите са на дъното и е равно: решена"), Console->IsSolved() && Story->GetProgress() == 7 && Says(TEXT("РАКЕТИТЕ СА НА ДЪНОТО")) && Says(TEXT("ПОНЕ 3 КМ")));
	TestTrue(TEXT("Часовникът показва същото"), Hero->GetWatch()->GetShownMessage().ToString().Contains(TEXT("ОТДАЛЕЧИ СЕ НА ПОНЕ 3 КМ")));
	TestFalse(TEXT("Мостикът е отключен"), Bridge->IsLocked());
	Console->Destroy();

	// Всички 24 реда на истинския пулт.
	int32 Clean = 0;
	for (const TArray<int32>& Order : AllReleaseOrders())
	{
		ABallastConsole* One = World->SpawnActor<ABallastConsole>(FVector::ZeroVector, FRotator::ZeroRotator);
		bool bEmergency = false;
		const auto Watch = [&](float Seconds) { for (float Time = 0.f; Time < Seconds; Time += 0.25f) { Wrapper.TickTestWorld(0.25f); bEmergency |= One->IsEmergency(); } };
		for (const int32 Missile : Order)
		{
			const bool bReady = One->SelectMissile(Missile) && One->ReleaseSelected();
			TestTrue(FString::Printf(TEXT("Ред %s: ракета %d се пуска"), *FBallastRule::ToText(Order), Missile), bReady);
			Watch(FReleaseTimeline::Lift + 1.f);
			PumpToLevel(*One);
			Watch(One->GetRule().CanLevel() ? FReleaseTimeline::End : FReleaseTimeline::End + 14.f);
		}
		TestTrue(FString::Printf(TEXT("Ред %s стига до края"), *FBallastRule::ToText(Order)), One->IsSolved());
		Clean += bEmergency ? 0 : 1;
		One->Destroy();
	}
	TestEqual(TEXT("Точно 8 реда минават без аварийно изравняване"), Clean, 8);
	Wrapper.ForwardErrorMessages(this);
	return true;
}

/** Сцената отвън: къде лягат ракетите, колко далеч са и какво помни записът. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FOuterSeaTest, "Nerey.Puzzle7.Sea", UnitFlags)
bool FOuterSeaTest::RunTest(const FString&)
{
	FTestWorldWrapper Wrapper;
	if (!Wrapper.CreateTestWorld(EWorldType::Game) || !Wrapper.BeginPlayInTestWorld())
	{
		Wrapper.ForwardErrorMessages(this);
		return false;
	}
	AOuterSea* Sea = Wrapper.GetTestWorld()->SpawnActor<AOuterSea>(FVector(0.0, 0.0, -50000.0), FRotator::ZeroRotator);
	TestEqual(TEXT("20 м над платото на 250 м"), Sea->GetDepth(), 230);
	for (int32 Missile = 1; Missile <= 4; ++Missile)
	{
		Sea->Launch(Missile);
		const double Side = Missile % 2 ? -1.0 : 1.0;
		const FVector Rest = Sea->GetMissilePose(Missile, FReleaseTimeline::Impact).GetLocation();
		TestTrue(TEXT("Пада от своята страна и остава, където е записано"), Rest.Y * Side > 1000.0 && Rest.Equals(Sea->GetRest(Missile), 1.0));
		bool bClear = true;
		for (float Time = FReleaseTimeline::Free; Time <= FReleaseTimeline::Impact; Time += 0.1f)
		{
			// Корпусът е цилиндър с радиус 6 м и ос на 0.5 м, а палубата е на 6.55 м.
			const FTransform Pose = Sea->GetMissilePose(Missile, Time);
			for (double Along = -300.0; Along <= 300.0; Along += 50.0)
			{
				const FVector Point = Pose.TransformPosition(FVector(0.0, 0.0, Along));
				// Легналата ракета е дебела надолу, а изправената само встрани.
				const double Lying = FMath::Sqrt(1.0 - FMath::Square(Pose.GetUnitAxis(EAxis::Z).Z));
				const bool bOverDeck = FMath::Abs(Point.Y) < 320.0 + 40.0;
				const bool bFree = bOverDeck ? Point.Z - 88.0 * Lying > 655.0 : FVector2D(Point.Y, Point.Z - 50.0).Size() > 600.0 + 50.0;
				if (bClear && !bFree)
				{
					AddInfo(FString::Printf(TEXT("Допир: ракета %d, %.1f сек, %s"), Missile, Time, *Point.ToCompactString()));
				}
				bClear &= bFree;
			}
		}
		TestTrue(FString::Printf(TEXT("Ракета %d не минава през корпуса"), Missile), bClear);
	}
	Sea->FinishRelease();
	const double Near = Sea->GetDistanceToMissilesKm();
	TestTrue(TEXT("В началото ракетите са до подводницата"), Near < 0.05);
	Sea->SetBoat(FTransform(FVector(350000.0, 0.0, 0.0)));
	TestTrue(TEXT("Разстоянието расте с движението ѝ"), Sea->GetDistanceToMissilesKm() > FStoryRules::SafeDistanceKm);
	FActorRecord Record;
	Sea->SaveState(Record);
	AOuterSea* Loaded = Wrapper.GetTestWorld()->SpawnActor<AOuterSea>(FVector(0.0, 0.0, -90000.0), FRotator::ZeroRotator);
	Loaded->LoadState(Record);
	TestTrue(TEXT("Записът помни местата на ракетите и подводницата"), Loaded->IsLaunched(3) && Loaded->GetRest(3).Equals(Sea->GetRest(3), 1.0) && FMath::IsNearlyEqual(Loaded->GetDistanceToMissilesKm(), Sea->GetDistanceToMissilesKm(), 0.001));
	TestFalse(TEXT("Без зрител сцената спи"), Sea->IsAwake());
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

/** Кога идват подсказките и дали решението за парата е вярно от всяко налягане. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHintRuleTest, "Nerey.Systems.HintRule", UnitFlags)
bool FHintRuleTest::RunTest(const FString&)
{
	const struct { double Seconds; int32 Level; } Cases[] = { { 0.0, 0 }, { 179.0, 0 }, { 180.0, 1 }, { 299.0, 1 }, { 300.0, 2 }, { 419.0, 2 }, { 420.0, 3 }, { 3000.0, 3 } };
	for (const auto& Case : Cases)
	{
		TestEqual(FString::Printf(TEXT("След %.0f секунди"), Case.Seconds), FHintRule::GetLevel(Case.Seconds), Case.Level);
	}
	TestTrue(TEXT("От 2 е един от двата най-къси реда"), FHintRule::SolveSteam(2) == TEXT("А, Б, А, Б") || FHintRule::SolveSteam(2) == TEXT("А, Б, Б, А"));
	const FSteamRule Rule;
	for (int32 Start = 0; Start <= Rule.Maximum; ++Start)
	{
		if (Start == Rule.Working)
		{
			continue;
		}
		int32 Pressure = Start;
		EValveTurn Last = EValveTurn::Changed;
		TArray<FString> Turns;
		FHintRule::SolveSteam(Start).ParseIntoArray(Turns, TEXT(", "));
		for (const FString& Turn : Turns)
		{
			TestTrue(TEXT("По пътя нищо не гърми и не заяжда"), Last == EValveTurn::Changed);
			Last = Rule.Turn(Pressure, Turn == TEXT("А") ? 5 : -3);
		}
		TestTrue(FString::Printf(TEXT("От %d се стига до 6"), Start), Last == EValveTurn::Solved);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHintTest, "Nerey.Systems.Hints", UnitFlags)
bool FHintTest::RunTest(const FString&)
{
	FTestWorldWrapper Wrapper;
	if (!Wrapper.CreateTestWorld(EWorldType::Game) || !Wrapper.BeginPlayInTestWorld())
	{
		Wrapper.ForwardErrorMessages(this);
		return false;
	}
	UWorld* World = Wrapper.GetTestWorld();
	UStorySubsystem* Story = World->GetSubsystem<UStorySubsystem>();
	UCountdownSubsystem* Countdown = World->GetSubsystem<UCountdownSubsystem>();
	UHintSubsystem* Hints = World->GetSubsystem<UHintSubsystem>();
	Countdown->StartCountdown(3600.0);
	Hints->Tick(0.f);
	const auto Pass = [&](double Seconds) { Countdown->AdvanceBy(Seconds); Hints->Tick(0.f); };
	Hints->Ask(false);
	TestEqual(TEXT("В началото няма подсказка"), Hints->GetShown(), 0);
	TestTrue(TEXT("Казва кога ще има"), Hints->GetText().ToString().Contains(TEXT("ПОДСКАЗКА СЛЕД 03:00")));
	Pass(181.0);
	TestTrue(TEXT("След 3 минути има нова"), Hints->HasNew());
	Pass(240.0);
	Hints->Ask(false);
	TestEqual(TEXT("И след 7 минути първата е леката"), Hints->GetShown(), 1);
	Hints->Ask(false);
	TestEqual(TEXT("Без „още“ остава същата"), Hints->GetShown(), 1);
	Hints->Ask(true);
	Hints->Ask(true);
	TestEqual(TEXT("Решението е третата"), Hints->GetShown(), 3);
	Hints->Ask(true);
	TestEqual(TEXT("След решението няма друга"), Hints->GetShown(), 3);
	const double Before = Countdown->GetRemainingSeconds();
	TestTrue(TEXT("Подсказките не взимат време"), Before > 3600.0 - 181.0 - 240.0 - 1.0);
	TestEqual(TEXT("Три са ползвани"), Hints->TakeUsedCount(), 3);
	Story->CompletePuzzle(1);
	Hints->Tick(0.f);
	TestTrue(TEXT("Напредъкът ги връща отначало"), Hints->GetStep() == UHintSubsystem::EStep::SafeCode && Hints->GetShown() == 0 && Hints->GetLevel() == 0);
	Pass(421.0);
	for (int32 Index = 0; Index < 3; ++Index)
	{
		Hints->Ask(true);
	}
	TestTrue(TEXT("Решението на загадка 2"), Hints->GetText().ToString().Contains(TEXT("1409")));
	Story->CompletePuzzle(2);
	Hints->Tick(0.f);
	TestTrue(TEXT("После е картата"), Hints->GetStep() == UHintSubsystem::EStep::AccessCard);
	Story->CompletePuzzle(3);
	Story->CompletePuzzle(4);
	Hints->Tick(0.f);
	TestTrue(TEXT("После са картата и втората лента"), Hints->GetStep() == UHintSubsystem::EStep::ReactorCard);
	const FTransform Place(FVector(500.0, 0.0, 0.0));
	UItemDefinition* Card = NewObject<UItemDefinition>();
	UItemDefinition* Tape = NewObject<UItemDefinition>();
	AReactorLock* Lock = World->SpawnActorDeferred<AReactorLock>(AReactorLock::StaticClass(), Place);
	FindFProperty<FObjectProperty>(AReactorLock::StaticClass(), TEXT("CardItem"))->SetObjectPropertyValue_InContainer(Lock, Card);
	Lock->FinishSpawning(Place);
	ATapeRecorder* Recorder = World->SpawnActorDeferred<ATapeRecorder>(ATapeRecorder::StaticClass(), FTransform(FVector(900.0, 0.0, 0.0)));
	FindFProperty<FObjectProperty>(ATapeRecorder::StaticClass(), TEXT("SecondItem"))->SetObjectPropertyValue_InContainer(Recorder, Tape);
	Recorder->FinishSpawning(FTransform(FVector(900.0, 0.0, 0.0)));
	ANereyCharacter* Hero = World->SpawnActor<ANereyCharacter>();
	Hero->GetInventory()->Add(Card);
	Lock->Interact(*Hero, Lock->GetReaderPart());
	Hints->Tick(0.f);
	TestTrue(TEXT("Само картата не стига"), Hints->GetStep() == UHintSubsystem::EStep::ReactorCard);
	Hero->GetInventory()->Add(Tape);
	Recorder->Interact(*Hero, Recorder->GetBodyPart());
	Hints->Tick(0.f);
	TestTrue(TEXT("С картата и лентата идва думата"), Hints->GetStep() == UHintSubsystem::EStep::ReactorWord && Hints->GetShown() == 0);
	Pass(421.0);
	Hints->Ask(true);
	Hints->Ask(true);
	TestFalse(TEXT("Думата не се издава преди третата подсказка"), Hints->GetText().ToString().Contains(TEXT("MORE")));
	Hints->Ask(true);
	TestTrue(TEXT("Третата я казва"), Hints->GetText().ToString().Contains(Lock->GetWord()));
	for (const TCHAR Letter : Lock->GetWord())
	{
		Lock->PressKey(Letter - TEXT('A'));
	}
	TickFor(Wrapper, 1.f);
	Hints->Tick(0.f);
	TestTrue(TEXT("При отключена врата идват подсказките за реактора"), Hints->GetStep() == UHintSubsystem::EStep::HoldReactor && Hints->GetShown() == 0);
	Pass(421.0);
	const TCHAR* Texts[] = { TEXT("Първо нагласи мощността и температурата, после налягането"), TEXT("Пръти на 4, охлаждане на 4"), TEXT("В на 3, а след отказа на клапана В на 5") };
	for (const TCHAR* Text : Texts)
	{
		Hints->Ask(true);
		TestTrue(FString(TEXT("Подсказка: ")) + Text, Hints->GetText().ToString().Contains(Text));
	}
	Story->CompletePuzzle(5);
	Hints->Tick(0.f);
	TestTrue(TEXT("После е ключ 2"), Hints->GetStep() == UHintSubsystem::EStep::MissileRoom);
	AMissileConsole* Console = World->SpawnActor<AMissileConsole>(FVector(6000.0, 0.0, 0.0), FRotator::ZeroRotator);
	UItemDefinition* SecondKey = NewObject<UItemDefinition>();
	FArrayProperty* KeyList = FindFProperty<FArrayProperty>(AMissileConsole::StaticClass(), TEXT("KeyItems"));
	*KeyList->ContainerPtrToValuePtr<TArray<TObjectPtr<UItemDefinition>>>(Console) = { NewObject<UItemDefinition>(), SecondKey };
	Hints->Tick(0.f);
	TestTrue(TEXT("Без ключ 2 стъпката е същата"), Hints->GetStep() == UHintSubsystem::EStep::MissileRoom);
	Hero->GetInventory()->Add(SecondKey);
	Console->Interact(*Hero, Console->GetLockPart(1));
	Hints->Tick(0.f);
	TestTrue(TEXT("С ключ 2 идват ключовете на пулта"), Hints->GetStep() == UHintSubsystem::EStep::LaunchKeys && Hints->GetShown() == 0);
	Pass(421.0);
	const TCHAR* LaunchTexts[] = { TEXT("Някой трябва да държи втория ключ. Или нещо."), TEXT("Пружината от койката."), TEXT("Пружината на ключ 1, после дръж ключ 2. Код 725. Превключватели: 2, 4, 1, 3.") };
	for (const TCHAR* Text : LaunchTexts)
	{
		Hints->Ask(true);
		TestTrue(FString(TEXT("Подсказка: ")) + Text, Hints->GetText().ToString().Contains(Text));
	}
	Story->CompletePuzzle(6);
	Hints->Tick(0.f);
	TestTrue(TEXT("После е люкът към баласта"), Hints->GetStep() == UHintSubsystem::EStep::BallastHatch);
	ABallastConsole* Ballast = World->SpawnActor<ABallastConsole>(FVector(9000.0, 0.0, -300.0), FRotator::ZeroRotator);
	Hints->Tick(0.f);
	TestTrue(TEXT("Далеч от пулта стъпката е същата"), Hints->GetStep() == UHintSubsystem::EStep::BallastHatch);
	Hero->SetActorLocation(FVector(9500.0, 0.0, -210.0));
	Hints->Tick(0.f);
	TestTrue(TEXT("Долу идват ракетите"), Hints->GetStep() == UHintSubsystem::EStep::ReleaseMissiles && Hints->GetShown() == 0);
	Pass(421.0);
	const TCHAR* BallastTexts[] = { TEXT("Всяка ракета вдига своя ъгъл"), TEXT("След 1 пусни 4, след 2 пусни 3"), TEXT("Пусни поред 1, 4, 2, 3. Изравнявай с помпите след всяка") };
	for (const TCHAR* Text : BallastTexts)
	{
		Hints->Ask(true);
		TestTrue(FString(TEXT("Подсказка: ")) + Text, Hints->GetText().ToString().Contains(Text));
	}
	Ballast->SelectMissile(2);
	Ballast->ReleaseSelected();
	TickFor(Wrapper, FReleaseTimeline::Lift + 0.5f);
	Hints->Tick(0.f);
	TestEqual(TEXT("Освободената ракета е напредък"), Hints->GetLevel(), 0);
	Pass(421.0);
	for (int32 Index = 0; Index < 3; ++Index)
	{
		Hints->Ask(true);
	}
	TestTrue(TEXT("Решението е за останалите ракети"), Hints->GetText().ToString().Contains(TEXT("Пусни поред 3, 1, 4")));
	Story->CompletePuzzle(7);
	Hints->Tick(0.f);
	TestTrue(TEXT("Накрая е мостикът"), Hints->GetStep() == UHintSubsystem::EStep::BridgeHatch);
	Wrapper.ForwardErrorMessages(this);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAlarmTest, "Nerey.Systems.Alarm", UnitFlags)
bool FAlarmTest::RunTest(const FString&)
{
	const FAlarmRule Rule;
	const auto At = [&Rule](double Minute) { return Rule.GetVolume(Minute * 60.0, 3600.0 - Minute * 60.0); };
	TestEqual(TEXT("Първите минути"), At(1.0), Rule.First);
	TestEqual(TEXT("После е тиха"), At(5.0), Rule.Later);
	TestEqual(TEXT("И в средата"), At(49.0), Rule.Later);
	TestTrue(TEXT("В последните 10 минути се усилва"), At(50.5) >= Rule.LastStart);
	TestTrue(TEXT("Расте до края"), At(55.0) > At(51.0) && At(59.9) > At(55.0) && At(59.9) > Rule.First);
	TestEqual(TEXT("При 00:00 е най-силна"), At(60.0), Rule.LastEnd);
	return true;
}

/** С намалено мигане лампите светват и гаснат плавно. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCalmTest, "Nerey.Systems.Calm", UnitFlags)
bool FCalmTest::RunTest(const FString&)
{
	UNereyUserSettings& Settings = UNereyUserSettings::Get();
	const bool bBefore = Settings.bCalm;
	for (const bool bCalm : { false, true })
	{
		Settings.bCalm = bCalm;
		FTestWorldWrapper Wrapper;
		if (!Wrapper.CreateTestWorld(EWorldType::Game) || !Wrapper.BeginPlayInTestWorld())
		{
			Settings.bCalm = bBefore;
			return false;
		}
		ANereyLamp* Lamp = Wrapper.GetTestWorld()->SpawnActor<ANereyLamp>();
		float Largest = 0.f;
		for (const EPuzzleResult Result : { EPuzzleResult::TooLow, EPuzzleResult::Solved })
		{
			Lamp->OnPuzzleResult(Result);
			for (int32 Step = 0; Step < 110; ++Step)
			{
				const float Last = Lamp->GetBrightness();
				Wrapper.TickTestWorld(0.02f);
				Largest = FMath::Max(Largest, FMath::Abs(Lamp->GetBrightness() - Last));
			}
		}
		TestEqual(bCalm ? TEXT("Намалено: без резки скокове") : TEXT("Обикновено: примигва"), Largest < 0.05f, bCalm);
		TestEqual(TEXT("Накрая свети напълно"), Lamp->GetBrightness(), 1.f);
	}
	Settings.bCalm = bBefore;
	return true;
}

/** Състоянието на врата, табло, сейф и магнетофон минава през записа. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRestoreTest, "Nerey.Systems.Restore", UnitFlags)
bool FRestoreTest::RunTest(const FString&)
{
	FTestWorldWrapper Wrapper;
	if (!Wrapper.CreateTestWorld(EWorldType::Game) || !Wrapper.BeginPlayInTestWorld())
	{
		Wrapper.ForwardErrorMessages(this);
		return false;
	}
	UWorld* World = Wrapper.GetTestWorld();
	const auto MakeDoor = [&](double X)
	{
		const FTransform Place(FVector(X, 0.0, 0.0));
		AHingedDoor* Door = World->SpawnActorDeferred<AHingedDoor>(AHingedDoor::StaticClass(), Place);
		FindFProperty<FBoolProperty>(AHingedDoor::StaticClass(), TEXT("bLocked"))->SetPropertyValue_InContainer(Door, true);
		Door->FinishSpawning(Place);
		return Door;
	};
	AHingedDoor* Door = MakeDoor(0.0);
	AHingedDoor* Untouched = MakeDoor(500.0);
	ACodeSafe* Safe = World->SpawnActor<ACodeSafe>(FVector(1000.0, 0.0, 0.0), FRotator::ZeroRotator);
	ANereyLamp* Lamp = World->SpawnActor<ANereyLamp>(FVector(1500.0, 0.0, 0.0), FRotator::ZeroRotator);
	ASteamLeak* Leak = World->SpawnActor<ASteamLeak>(FVector(2000.0, 0.0, 0.0), FRotator::ZeroRotator);
	ASteamValves* Valves = World->SpawnActor<ASteamValves>(FVector(2500.0, 0.0, 0.0), FRotator::ZeroRotator);
	Safe->AddReceiver(Door);
	Safe->AddReceiver(Lamp);
	Valves->AddReceiver(Leak);
	Safe->RestoreSolved();
	Valves->RestoreSolved();
	TestTrue(TEXT("Сейфът е отворен и не приема код"), Safe->IsSolved() && Safe->IsFullyOpen() && !Safe->PressButton(1));
	TestTrue(TEXT("Вратата му е отворена веднага"), Door->IsFullyOpen() && !Door->IsLocked());
	TestEqual(TEXT("Лампата свети веднага"), Lamp->GetBrightness(), 1.f);
	TestTrue(TEXT("Парата я няма, а налягането е 6"), !Leak->IsActive() && Leak->GetThickness() == 0.f && Valves->GetPressure() == 6);

	FActorRecord Record;
	Door->SaveState(Record);
	Untouched->LoadState(Record);
	TestTrue(TEXT("Врата от запис: отключена и отворена"), !Untouched->IsLocked() && Untouched->IsFullyOpen());
	Record.Numbers = { 1, 0 };
	Untouched->LoadState(Record);
	TestTrue(TEXT("Врата от запис: заключена и затворена"), Untouched->IsLocked() && Untouched->IsFullyClosed());

	ATapeRecorder* Recorder = World->SpawnActor<ATapeRecorder>(FVector(3000.0, 0.0, 0.0), FRotator::ZeroRotator);
	Record.Numbers = { 1, 4 };
	Recorder->LoadState(Record);
	TestTrue(TEXT("Магнетофон от запис: лента и филтър 4"), Recorder->HasTape() && Recorder->GetFilter() == 4);
	TickFor(Wrapper, 1.f);
	TestTrue(TEXT("Нищо не се връща назад"), Door->IsFullyOpen() && Lamp->GetBrightness() == 1.f && !Leak->IsActive());
	Wrapper.ForwardErrorMessages(this);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FStoryOrderTest, "Nerey.Story.Order", UnitFlags)
bool FStoryOrderTest::RunTest(const FString&)
{
	FTestWorldWrapper Wrapper;
	if (!Wrapper.CreateTestWorld(EWorldType::Game) || !Wrapper.BeginPlayInTestWorld())
	{
		Wrapper.ForwardErrorMessages(this);
		return false;
	}
	UWorld* World = Wrapper.GetTestWorld();
	UStorySubsystem* Story = World->GetSubsystem<UStorySubsystem>();
	ANereyCharacter* Hero = World->SpawnActor<ANereyCharacter>();
	const auto MakeDoor = [&](int32 After)
	{
		const FTransform Place(FVector(500.0 * After, 0.0, 0.0));
		AHingedDoor* Door = World->SpawnActorDeferred<AHingedDoor>(AHingedDoor::StaticClass(), Place);
		FindFProperty<FBoolProperty>(AHingedDoor::StaticClass(), TEXT("bLocked"))->SetPropertyValue_InContainer(Door, true);
		FindFProperty<FIntProperty>(AHingedDoor::StaticClass(), TEXT("OpensAfterPuzzle"))->SetPropertyValue_InContainer(Door, After);
		Door->FinishSpawning(Place);
		return Door;
	};
	// Решетката след 5, мостикът след 7, капсулата след 8.
	const TMap<int32, AHingedDoor*> Doors = { { 5, MakeDoor(5) }, { 7, MakeDoor(7) }, { 8, MakeDoor(8) } };
	const auto CheckDoors = [&](int32 Progress)
	{
		TestEqual(TEXT("Напредък"), Story->GetProgress(), Progress);
		for (const TPair<int32, AHingedDoor*>& Entry : Doors)
		{
			TestEqual(FString::Printf(TEXT("Напредък %d, врата след %d"), Progress, Entry.Key), Entry.Value->IsLocked(), Progress < Entry.Key);
		}
	};

	Story->CompletePuzzle(0);
	Story->CompletePuzzle(10);
	Story->CompletePuzzle(8);
	Story->CompletePuzzle(5);
	CheckDoors(0);
	Doors[5]->Interact(*Hero, nullptr);
	TickFor(Wrapper, 1.f);
	TestTrue(TEXT("Заключената решетка не се отваря с E"), Doors[5]->IsFullyClosed());
	for (int32 Number = 1; Number <= 3; ++Number)
	{
		Story->CompletePuzzle(Number);
		CheckDoors(Number);
	}
	Story->CompletePuzzle(3);
	CheckDoors(3);
	Story->CompletePuzzle(4);
	CheckDoors(5);
	TestFalse(TEXT("След 5 изстрелването още не е спряно"), Story->IsLaunchStopped());
	Doors[5]->Interact(*Hero, nullptr);
	TickFor(Wrapper, 1.2f);
	TestTrue(TEXT("Отключената решетка се отваря"), Doors[5]->IsFullyOpen());
	Story->CompletePuzzle(6);
	CheckDoors(6);
	TestTrue(TEXT("След 6 изстрелването е спряно"), Story->IsLaunchStopped());
	Story->CompletePuzzle(7);
	CheckDoors(8);
	Wrapper.ForwardErrorMessages(this);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEndingsTest, "Nerey.Story.Endings", UnitFlags)
bool FEndingsTest::RunTest(const FString&)
{
	TestTrue(TEXT("3 км: добър"), FStoryRules::ChooseEscapeEnding(3.0) == EEnding::Good);
	TestTrue(TEXT("5 км: добър"), FStoryRules::ChooseEscapeEnding(5.0) == EEnding::Good);
	TestTrue(TEXT("2.99 км: горчив"), FStoryRules::ChooseEscapeEnding(2.99) == EEnding::Bitter);
	TestTrue(TEXT("0 км: горчив"), FStoryRules::ChooseEscapeEnding(0.0) == EEnding::Bitter);

	const struct { double Distance; EEnding Ending; } Cases[] = { { 3.0, EEnding::Good }, { 1.2, EEnding::Bitter }, { -1.0, EEnding::Bad } };
	for (const auto& Case : Cases)
	{
		FTestWorldWrapper Wrapper;
		if (!Wrapper.CreateTestWorld(EWorldType::Game) || !Wrapper.BeginPlayInTestWorld())
		{
			Wrapper.ForwardErrorMessages(this);
			return false;
		}
		UWorld* World = Wrapper.GetTestWorld();
		UStorySubsystem* Story = World->GetSubsystem<UStorySubsystem>();
		UCountdownSubsystem* Countdown = World->GetSubsystem<UCountdownSubsystem>();
		ANereyGameMode* GameMode = World->SpawnActor<ANereyGameMode>();
		GameMode->BeginGame();
		for (int32 Number = 1; Number < FStoryRules::PuzzleCount; ++Number)
		{
			Story->CompletePuzzle(Number);
		}
		TestTrue(TEXT("Изстрелването е спряно, а самоунищожението тече"), Story->IsLaunchStopped() && Countdown->IsRunning());
		GameMode->Escape(3.0);
		TestEqual(TEXT("Без загадка 9 няма бягство"), GameMode->GetPhase(), EGamePhase::Playing);
		Story->CompletePuzzle(FStoryRules::PuzzleCount);
		if (Case.Distance < 0.0)
		{
			Countdown->AdvanceBy(Countdown->GetRemainingSeconds() + 1.0);
			TestEqual(TEXT("00:00 е загуба и след всички загадки"), GameMode->GetPhase(), EGamePhase::Lost);
			GameMode->Escape(9.0);
			TestEqual(TEXT("След 00:00 няма бягство"), GameMode->GetPhase(), EGamePhase::Lost);
		}
		else
		{
			GameMode->Escape(Case.Distance);
			TestEqual(TEXT("Избягал е"), GameMode->GetPhase(), EGamePhase::Escaped);
			TestFalse(TEXT("Таймерът спира"), Countdown->IsRunning());
		}
		TestTrue(FString::Printf(TEXT("Краят при %.1f км"), Case.Distance), GameMode->GetEnding() == Case.Ending);
		Wrapper.ForwardErrorMessages(this);
	}
	return true;
}

/** Предмет в ръка: телефонът се държи, а не се чете. Изборът го вдига само когато играчът сам избира. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHeldItemTest, "Nerey.Systems.HeldItem", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)
bool FHeldItemTest::RunTest(const FString&)
{
	UItemDefinition* Phone = LoadObject<UItemDefinition>(nullptr, TEXT("/Game/Nerey/Items/DA_Phone.DA_Phone"));
	UItemDefinition* Card = LoadObject<UItemDefinition>(nullptr, TEXT("/Game/Nerey/Items/DA_ReactorCard.DA_ReactorCard"));
	if (!TestNotNull(TEXT("Телефонът"), Phone) || !TestNotNull(TEXT("Картата"), Card))
	{
		return false;
	}
	TestTrue(TEXT("Телефонът се държи в ръка"), UHeldItemComponent::CanHold(Phone));
	TestTrue(TEXT("Телефонът няма лист за четене"), Phone->Document.IsEmpty());
	TestEqual(TEXT("Бележката към телефона"), Phone->Hold.Note.ToString(), FString(TEXT("Екранът е счупен. Буквите по копчетата се четат.")));
	TestFalse(TEXT("Картата не се държи"), UHeldItemComponent::CanHold(Card));
	TestFalse(TEXT("Нищо не се държи"), UHeldItemComponent::CanHold(nullptr));
	const FVector Size = Phone->Mesh->GetBoundingBox().GetSize();
	TestTrue(TEXT("Телефонът е около 12 см без антената"), Size.Z > 13.5 && Size.Z < 15.0 && Size.Y < 6.0 && Size.X < 2.4);

	UInventoryComponent* Inventory = NewObject<UInventoryComponent>();
	int32 Picked = 0;
	Inventory->OnSelected.AddLambda([&Picked] { ++Picked; });
	Inventory->Add(Card);
	Inventory->Add(Phone);
	TestEqual(TEXT("Взимането не е избор"), Picked, 0);
	Inventory->Remove(Card);
	TestTrue(TEXT("Изборът минава на телефона"), Inventory->GetSelected() == Phone);
	TestEqual(TEXT("Но ръката не се вдига сама"), Picked, 0);
	Inventory->Add(Card);
	Inventory->Select(1);
	TestEqual(TEXT("Изборът на играча се брои"), Picked, 1);
	return true;
}

#endif
