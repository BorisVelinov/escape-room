#if WITH_DEV_AUTOMATION_TESTS

#include "Core/CountdownSubsystem.h"
#include "Core/HintSubsystem.h"
#include "Core/NereyGameMode.h"
#include "Core/NereyUserSettings.h"
#include "Core/StorySubsystem.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Inventory/InventoryComponent.h"
#include "Inventory/ItemDefinition.h"
#include "Misc/AutomationTest.h"
#include "Player/NereyCharacter.h"
#include "Player/WristWatchComponent.h"
#include "Puzzles/EscapeCapsule.h"
#include "Puzzles/EvacPlan.h"
#include "Puzzles/HelmConsole.h"
#include "Puzzles/PlanTable.h"
#include "Puzzles/TowerHatch.h"
#include "Tests/AutomationCommon.h"
#include "UI/EndingWidget.h"

namespace
{
	constexpr EAutomationTestFlags EscapeFlags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter;

	void PassTime(FTestWorldWrapper& Wrapper, float Seconds)
	{
		constexpr float Step = 0.05f;
		for (float Time = 0.f; Time < Seconds; Time += Step)
		{
			Wrapper.TickTestWorld(Step);
		}
	}

	void SetObject(UObject* Owner, const TCHAR* Name, UObject* Value)
	{
		FindFProperty<FObjectProperty>(Owner->GetClass(), Name)->SetObjectPropertyValue_InContainer(Owner, Value);
	}

	/** Капсулата с пулта на мостика, на това разстояние от ракетите, осем решени загадки и играч вътре. */
	AEscapeCapsule* MakeCapsule(UWorld& World, double Meters, double Seconds, ANereyCharacter*& Hero, ANereyGameMode*& GameMode)
	{
		for (int32 Number = 1; Number <= 7; ++Number)
		{
			World.GetSubsystem<UStorySubsystem>()->CompletePuzzle(Number);
		}
		GameMode = World.SpawnActor<ANereyGameMode>();
		GameMode->BeginGame(Seconds);
		AHelmConsole* Helm = World.SpawnActor<AHelmConsole>(FVector(0.0, 5000.0, 0.0), FRotator::ZeroRotator);
		Helm->PlaceBoat(FVector2D(Meters, 0.0), 0.0);
		if (!Helm->PullLock())
		{
			Helm->PullLock();
		}
		const FTransform Place(FVector::ZeroVector);
		AEscapeCapsule* Capsule = World.SpawnActorDeferred<AEscapeCapsule>(AEscapeCapsule::StaticClass(), Place);
		SetObject(Capsule, TEXT("Helm"), Helm);
		Capsule->FinishSpawning(Place);
		Hero = World.SpawnActor<ANereyCharacter>(FVector(-40.0, -55.0, 90.0), FRotator::ZeroRotator);
		return Capsule;
	}

	void Answer(FTestWorldWrapper& Wrapper, AEscapeCapsule& Capsule, const TCHAR* Number)
	{
		for (const TCHAR* Digit = Number; *Digit; ++Digit)
		{
			Capsule.PressButton(*Digit - TEXT('0'));
		}
		Capsule.PressButton(ACodePad::EnterButton);
		PassTime(Wrapper, 0.6f);
	}
}

/** Осемте положения на втория лист: само едно свързва стълбата с люк, и той е 4. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEvacPlanTest, "Nerey.Puzzle9.Plan", EscapeFlags)
bool FEvacPlanTest::RunTest(const FString&)
{
	int32 Matches = 0;
	for (int32 Quarters = 0; Quarters < 4; ++Quarters)
	{
		for (const bool bFlipped : { false, true })
		{
			const FPlanTurn Turn{ Quarters, bFlipped };
			const TArray<int32> Found = FEvacPlan::FindHatches(Turn);
			const bool bMatch = FEvacPlan::IsMatch(Turn);
			Matches += bMatch;
			TestEqual(FString::Printf(TEXT("Завъртане %d, обърнат %d: люкове"), Quarters * 90, bFlipped), Found.Num(), bMatch ? 1 : 0);
		}
	}
	TestEqual(TEXT("Само едно от 8 положения съвпада"), Matches, 1);
	TestFalse(TEXT("В началото листът не съвпада"), FEvacPlan::IsMatch(FEvacPlan::GetFirstTurn()));

	FTestWorldWrapper Wrapper;
	if (!Wrapper.CreateTestWorld(EWorldType::Game) || !Wrapper.BeginPlayInTestWorld())
	{
		Wrapper.ForwardErrorMessages(this);
		return false;
	}
	UWorld* World = Wrapper.GetTestWorld();
	ANereyCharacter* Hero = World->SpawnActor<ANereyCharacter>(FVector(500.0, 0.0, 0.0), FRotator::ZeroRotator);
	// От всяко начало с два бутона се стига до вярното.
	for (const bool bFlipFirst : { true, false })
	{
		const FTransform Place(FVector(0.0, bFlipFirst ? 0.0 : 900.0, 0.0));
		APlanTable* Table = World->SpawnActorDeferred<APlanTable>(APlanTable::StaticClass(), Place);
		UItemDefinition* Sheets[] = { NewObject<UItemDefinition>(), NewObject<UItemDefinition>() };
		SetObject(Table, TEXT("FirstItem"), Sheets[0]);
		SetObject(Table, TEXT("SecondItem"), Sheets[1]);
		Table->FinishSpawning(Place);
		TestFalse(TEXT("Без листа нищо не се върти"), Table->TurnSheet());
		Hero->GetInventory()->Add(Sheets[1]);
		Table->Interact(*Hero, Table->GetBoardPart());
		TestTrue(TEXT("Само вторият лист не стига"), Table->HasSheet(1) && !Table->HasBoth() && !Table->TurnSheet() && !Table->FlipSheet());
		Hero->GetInventory()->Add(Sheets[0]);
		Table->Interact(*Hero, Table->GetBoardPart());
		TestTrue(TEXT("Двата са на таблото"), Table->HasBoth() && !Hero->GetInventory()->Contains(Sheets[0]) && !Table->IsMatched());
		if (bFlipFirst)
		{
			Table->FlipSheet();
		}
		for (int32 Index = 0; Index < 4 && !Table->IsMatched(); ++Index) { Table->TurnSheet(); }
		if (!bFlipFirst)
		{
			TestFalse(TEXT("Само с въртене не става"), Table->IsMatched());
			Table->FlipSheet();
			for (int32 Index = 0; Index < 4 && !Table->IsMatched(); ++Index) { Table->TurnSheet(); }
		}
		TestTrue(TEXT("Съвпада"), Table->IsMatched() && FEvacPlan::IsMatch(Table->GetTurn()));
		TestFalse(TEXT("След това таблото ги държи"), Table->TurnSheet() || Table->FlipSheet());
	}
	Wrapper.ForwardErrorMessages(this);
	return true;
}

/** Шестте люка: пет са блокирани без наказание, четвъртият иска 5 секунди вентил. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTowerHatchTest, "Nerey.Puzzle9.Hatches", EscapeFlags)
bool FTowerHatchTest::RunTest(const FString&)
{
	FTestWorldWrapper Wrapper;
	if (!Wrapper.CreateTestWorld(EWorldType::Game) || !Wrapper.BeginPlayInTestWorld())
	{
		Wrapper.ForwardErrorMessages(this);
		return false;
	}
	UWorld* World = Wrapper.GetTestWorld();
	UCountdownSubsystem* Countdown = World->GetSubsystem<UCountdownSubsystem>();
	Countdown->StartCountdown(600.0);
	ANereyCharacter* Hero = World->SpawnActor<ANereyCharacter>(FVector(60.0, 0.0, 0.0), FRotator::ZeroRotator);
	Hero->GetCharacterMovement()->DisableMovement();
	for (int32 Number = 1; Number <= FEvacPlan::HatchCount; ++Number)
	{
		const FTransform Place(FVector(0.0, 500.0 * Number, 0.0));
		ATowerHatch* Hatch = World->SpawnActorDeferred<ATowerHatch>(ATowerHatch::StaticClass(), Place);
		Hatch->SetNumber(Number);
		Hatch->FinishSpawning(Place);
		TestEqual(FString::Printf(TEXT("Надписът на люк %d"), Number), Hatch->GetInteractionPrompt(*Hero, Hatch->GetWheelPart()).ToString(), FString::Printf(TEXT("Отвори люк %d"), Number));
		const double Before = Countdown->GetRemainingSeconds();
		Hatch->Interact(*Hero, Hatch->GetWheelPart());
		TestFalse(TEXT("Първо ръката хваща колелото"), Hatch->IsShowingBlocked());
		PassTime(Wrapper, 1.f);
		if (Number != 4)
		{
			TestTrue(TEXT("Грешен люк: блокиран"), Hatch->IsShowingBlocked() && Hatch->GetState() == ATowerHatch::EState::Closed && Hatch->GetInteractionPrompt(*Hero, Hatch->GetWheelPart()).ToString() == TEXT("БЛОКИРАН"));
			TestTrue(TEXT("Без наказание"), Before - Countdown->GetRemainingSeconds() < 2.5);
			PassTime(Wrapper, ATowerHatch::BlockedTime + 0.2f);
			TestTrue(TEXT("После пак може да се пробва"), !Hatch->IsShowingBlocked() && Hatch->GetState() == ATowerHatch::EState::Closed);
			Hatch->HoldValve(10.f);
			TestFalse(TEXT("Зад него няма вентил"), Hatch->IsOpen());
			continue;
		}
		TestFalse(TEXT("Люк 4 не е блокиран"), Hatch->IsShowingBlocked());
		PassTime(Wrapper, 2.8f);
		TestTrue(TEXT("Зад него е вентилът"), Hatch->GetState() == ATowerHatch::EState::Valve);
		Hatch->HoldValve(3.f);
		TestTrue(TEXT("3 секунди не стигат"), Hatch->GetState() == ATowerHatch::EState::Valve && FMath::IsNearlyEqual(Hatch->GetPressureShare(), 0.6f, 0.01f));
		PassTime(Wrapper, 2.f);
		TestTrue(TEXT("Пуснат, налягането пада"), Hatch->GetPressureShare() < 0.5f);
		Hatch->HoldValve(ATowerHatch::EqualizeTime);
		TestTrue(TEXT("Изравнено е"), Hatch->GetState() == ATowerHatch::EState::Inner);
		PassTime(Wrapper, 2.2f);
		TestTrue(TEXT("Капсулата е отворена"), Hatch->IsOpen());
		Hero->SetActorLocation(Place.GetLocation() + FVector(60.0, 0.0, -18.0));
		Hatch->Interact(*Hero, Hatch->GetPassagePart());
		TestTrue(TEXT("Влиза"), Hatch->IsPassing());
		PassTime(Wrapper, 4.f);
		TestTrue(TEXT("Вътре е"), !Hatch->IsPassing() && Hero->GetActorLocation().X < -40.0);
	}
	Wrapper.ForwardErrorMessages(this);
	return true;
}

/** „БРОЙ ОЦЕЛЕЛИ?“: само 1. После седалката, коланите и ръчката, която спира таймера. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCapsuleTest, "Nerey.Puzzle9.Capsule", EscapeFlags)
bool FCapsuleTest::RunTest(const FString&)
{
	FTestWorldWrapper Wrapper;
	if (!Wrapper.CreateTestWorld(EWorldType::Game) || !Wrapper.BeginPlayInTestWorld())
	{
		Wrapper.ForwardErrorMessages(this);
		return false;
	}
	UWorld* World = Wrapper.GetTestWorld();
	ANereyCharacter* Hero = nullptr;
	ANereyGameMode* GameMode = nullptr;
	AEscapeCapsule* Capsule = MakeCapsule(*World, 3200.0, 600.0, Hero, GameMode);
	UCountdownSubsystem* Countdown = World->GetSubsystem<UCountdownSubsystem>();
	TestTrue(TEXT("Терминалът пита"), Capsule->GetShownText().ToString().Contains(TEXT("ОЦЕЛЕЛИ?")));
	Capsule->PressButton(ACodePad::EnterButton);
	PassTime(Wrapper, 0.6f);
	TestFalse(TEXT("Празното не се проверява"), Capsule->IsShowingError());
	for (const TCHAR* Wrong : { TEXT("84"), TEXT("0"), TEXT("2"), TEXT("10"), TEXT("11"), TEXT("83"), TEXT("184") })
	{
		Answer(Wrapper, *Capsule, Wrong);
		TestTrue(FString(TEXT("Грешен отговор: ")) + Wrong, Capsule->IsShowingError() && !Capsule->IsAnswered() && Capsule->GetShownText().ToString() == TEXT("ТЕГЛОТО\nНЕ СЪВПАДА"));
		PassTime(Wrapper, 3.f);
		TestTrue(TEXT("После пита пак"), !Capsule->IsShowingError() && Capsule->GetEntered().IsEmpty());
	}
	Capsule->Interact(*Hero, Capsule->GetSeatPart());
	TestTrue(TEXT("Без отговор не се сяда"), Capsule->GetStage() == AEscapeCapsule::EStage::Waiting);
	Answer(Wrapper, *Capsule, TEXT("1"));
	TestTrue(TEXT("1 е прието"), Capsule->IsAnswered() && Capsule->GetShownText().ToString() == TEXT("ПРИЕТО. 1"));
	TestFalse(TEXT("Това още не е краят"), Capsule->IsSolved());
	TestFalse(TEXT("Ръчката я няма"), Capsule->PullLever());
	Capsule->Interact(*Hero, Capsule->GetSeatPart());
	PassTime(Wrapper, 1.6f);
	TestTrue(TEXT("Коланите се закопчават"), Capsule->GetStage() == AEscapeCapsule::EStage::Belting);
	TestTrue(TEXT("Времето още тече"), Countdown->IsRunning());
	PassTime(Wrapper, 3.8f);
	TestTrue(TEXT("Седи и ръчката е тук"), Capsule->GetStage() == AEscapeCapsule::EStage::Ready && FVector::Dist2D(Hero->GetActorLocation(), Capsule->GetSeatedEyes()) < 2.0);
	Capsule->Interact(*Hero, Capsule->GetLeverPart());
	TestTrue(TEXT("Ръчката тръгва, след като ръката я стисне"), Countdown->IsRunning() && Capsule->GetStage() == AEscapeCapsule::EStage::Pulling);
	PassTime(Wrapper, 1.8f);
	const double Left = Countdown->GetRemainingSeconds();
	TestTrue(TEXT("Ръчката спира таймера"), !Countdown->IsRunning() && Capsule->IsLaunched() && !Capsule->IsBitter());
	TestTrue(TEXT("Загадка 9 е решена"), Capsule->IsSolved() && World->GetSubsystem<UStorySubsystem>()->GetProgress() == 9);
	Countdown->AdvanceBy(10000.0);
	TestTrue(TEXT("След ръчката 00:00 вече го няма"), GameMode->GetPhase() != EGamePhase::Lost && Countdown->GetRemainingSeconds() == Left);
	// В тестовия свят GameMode не е закачен за капсулата: краят му се проверява отделно.
	GameMode->Escape(3.2);
	TestTrue(TEXT("Краят е добър"), GameMode->GetPhase() == EGamePhase::Escaped && GameMode->GetEnding() == EEnding::Good);

	UNereyUserSettings& Settings = UNereyUserSettings::Get();
	const bool bSeen = Settings.bEscapeSeen;
	Settings.bEscapeSeen = false;
	PassTime(Wrapper, 2.f);
	TestFalse(TEXT("Първия път не се прескача"), Capsule->SkipLaunch());
	Settings.bEscapeSeen = true;
	TestTrue(TEXT("След първото гледане се прескача"), Capsule->SkipLaunch() && Capsule->GetTime() > FEscapeTimeline::Rise);
	Settings.bEscapeSeen = false;
	PassTime(Wrapper, 1.f);
	TestTrue(TEXT("Стигне ли повърхността, помни се, че е гледано"), Settings.bEscapeSeen);
	TestEqual(TEXT("Часовникът вече е 00:00"), Hero->GetWatch()->GetShownTime().ToString(), FString(TEXT("00:00")));
	PassTime(Wrapper, FEscapeTimeline::Ending - FEscapeTimeline::Breach + 1.f);
	TestTrue(TEXT("Сцената свършва"), Capsule->GetStage() == AEscapeCapsule::EStage::Finished);
	Settings.bEscapeSeen = bSeen;
	Wrapper.ForwardErrorMessages(this);
	return true;
}

/** До ръчката 00:00 е загуба, където и да е играчът. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCapsuleLossTest, "Nerey.Puzzle9.Loss", EscapeFlags)
bool FCapsuleLossTest::RunTest(const FString&)
{
	for (const bool bSeated : { false, true })
	{
		FTestWorldWrapper Wrapper;
		if (!Wrapper.CreateTestWorld(EWorldType::Game) || !Wrapper.BeginPlayInTestWorld())
		{
			Wrapper.ForwardErrorMessages(this);
			return false;
		}
		UWorld* World = Wrapper.GetTestWorld();
		ANereyCharacter* Hero = nullptr;
		ANereyGameMode* GameMode = nullptr;
		AEscapeCapsule* Capsule = MakeCapsule(*World, 3200.0, 60.0, Hero, GameMode);
		if (bSeated)
		{
			Capsule->SeatNow(*Hero);
		}
		World->GetSubsystem<UCountdownSubsystem>()->AdvanceBy(61.0);
		TestTrue(TEXT("Загуба"), GameMode->GetPhase() == EGamePhase::Lost && GameMode->GetEnding() == EEnding::Bad);
		TestFalse(TEXT("Ръчката вече не помага"), Capsule->PullLever());
		PassTime(Wrapper, 2.f);
		TestTrue(TEXT("Краят остава лош"), GameMode->GetPhase() == EGamePhase::Lost && !Capsule->IsLaunched());
		Wrapper.ForwardErrorMessages(this);
	}
	return true;
}

/** Изстрелването по секунди: колко трае, кога какво се вижда. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEscapeTimelineTest, "Nerey.Puzzle9.Timeline", EscapeFlags)
bool FEscapeTimelineTest::RunTest(const FString&)
{
	using T = FEscapeTimeline;
	TestTrue(TEXT("От ръчката до думите: 60 до 90 секунди"), T::Ending >= 60.f && T::Ending <= 90.f);
	TestTrue(TEXT("Скобите са преди тласъка"), T::FirstClamp + T::ClampStep * (T::ClampCount - 1) < T::Boost);
	double Before = T::GetDistance(T::Boost);
	for (float Time = T::Boost + 1.f; Time < T::Blink; Time += 0.5f)
	{
		const double Now = T::GetDistance(Time);
		TestTrue(FString::Printf(TEXT("Отдалечава се на %.1f"), Time), Now > Before - 0.01 || Time < T::Clear);
		Before = Now;
	}
	TestTrue(TEXT("Излязла е от кулата, щом стъклото се избистри"), T::GetPlace(T::Clear).Z > 1050.0 + 200.0);
	TestTrue(TEXT("Когато светлините изчезват, е на около 60 метра"), T::GetDistance(T::Dark) > 52.0 && T::GetDistance(T::Dark) < 75.0);
	TestTrue(TEXT("Мехурчетата закриват стъклото и се разсейват"), T::GetFoam(T::Boost + 1.f) > 0.9f && T::GetFoam(T::Clear + 1.f) == 0.f);
	TestTrue(TEXT("От черно към синьо"), T::GetDaylight(T::Rise) == 0.f && T::GetDaylight(T::Breach) == 1.f);
	TestTrue(TEXT("Очите са затворени само за малко"), T::GetEyes(T::Dark) == 1.f && T::GetEyes(T::Wake - 0.1f) == 0.f && T::GetEyes(T::WatchUp + 1.f) == 1.f);
	TestTrue(TEXT("Вторият проблясък е само при горчивия край"), T::GetBlast(T::SecondFlash + 0.5f, true) > 0.5f && T::GetBlast(T::SecondFlash + 0.5f, false) < 0.05f);
	TestTrue(TEXT("Дозиметърът щрака все по-бързо"), T::GetTickRate(T::Rise) == 0.f && T::GetTickRate(T::Voice) > 2.f * T::GetTickRate(T::Breach + 1.5f));
	return true;
}

/** Думите на трите края и на двата вида загуба, точно както са в GDD.md. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEndingWordsTest, "Nerey.Story.Words", EscapeFlags)
bool FEndingWordsTest::RunTest(const FString&)
{
	const auto Words = [](EEnding Ending, bool bStopped, bool bProof)
	{
		FString All;
		for (const FText& Line : UEndingWidget::GetWords({ Ending, bStopped, bProof })) { All += Line.ToString() + TEXT("|"); }
		return All;
	};
	TestEqual(TEXT("Добър"), Words(EEnding::Good, true, false), FString(TEXT("Войната не започна.\nНа борда бяха 84 души.|")));
	TestEqual(TEXT("Добър с доказателствата"), Words(EEnding::Good, true, true), FString(TEXT("Войната не започна.\nНа борда бяха 84 души.|Доказателствата са у теб.|")));
	TestEqual(TEXT("Горчив"), Words(EEnding::Bitter, true, true), FString(TEXT("Ти оцеля.\nОкеанът няма да забрави.|")));
	TestEqual(TEXT("Лош, ракетите летят"), Words(EEnding::Bad, false, true), FString(TEXT("Ракетите излетяха.\nВойната започна.|")));
	TestEqual(TEXT("Лош, ракетите са спрени"), Words(EEnding::Bad, true, true), FString(TEXT("Войната не започна.\nТи остана с екипажа.|")));
	return true;
}

/** Подсказките за загадка 9, при 2 ползвани се броят за края. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEscapeHintTest, "Nerey.Puzzle9.Hints", EscapeFlags)
bool FEscapeHintTest::RunTest(const FString&)
{
	FTestWorldWrapper Wrapper;
	if (!Wrapper.CreateTestWorld(EWorldType::Game) || !Wrapper.BeginPlayInTestWorld())
	{
		Wrapper.ForwardErrorMessages(this);
		return false;
	}
	UWorld* World = Wrapper.GetTestWorld();
	for (int32 Number = 1; Number <= 8; ++Number)
	{
		World->GetSubsystem<UStorySubsystem>()->CompletePuzzle(Number);
	}
	UCountdownSubsystem* Countdown = World->GetSubsystem<UCountdownSubsystem>();
	UHintSubsystem* Hints = World->GetSubsystem<UHintSubsystem>();
	Countdown->StartCountdown(1800.0);
	ANereyCharacter* Hero = World->SpawnActor<ANereyCharacter>(FVector(0.0, 0.0, -300.0), FRotator::ZeroRotator);
	Hero->GetCharacterMovement()->DisableMovement();
	World->SpawnActor<ATowerHatch>(FVector(100.0, 0.0, 0.0), FRotator::ZeroRotator);
	Hints->Tick(0.f);
	TestTrue(TEXT("Първо е люкът към кулата"), Hints->GetStep() == UHintSubsystem::EStep::CapsuleHatch);
	Hero->SetActorLocation(FVector::ZeroVector);
	Hints->Tick(0.f);
	TestTrue(TEXT("Горе е планът"), Hints->GetStep() == UHintSubsystem::EStep::Evacuate);
	Countdown->AdvanceBy(421.0);
	Hints->Tick(0.f);
	for (const TCHAR* Text : { TEXT("Двата листа са част от един план"), TEXT("Завърти втория лист, докато линиите се свържат"), TEXT("Люк 4, после 1") })
	{
		Hints->Ask(true);
		TestTrue(FString(TEXT("Подсказка: ")) + Text, Hints->GetText().ToString().Contains(Text));
	}
	TestEqual(TEXT("Ползвани са три"), Hints->GetUsedCount(), 3);
	Wrapper.ForwardErrorMessages(this);
	return true;
}

#endif
