#if WITH_DEV_AUTOMATION_TESTS

#include "Core/CountdownSubsystem.h"
#include "Core/HintSubsystem.h"
#include "Core/HullSubsystem.h"
#include "Core/NereyGameMode.h"
#include "Core/NereySave.h"
#include "Core/StorySubsystem.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Misc/AutomationTest.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Nerey.h"
#include "Player/NereyCharacter.h"
#include "Player/WristWatchComponent.h"
#include "Puzzles/HelmConsole.h"
#include "Puzzles/SonarPicture.h"
#include "Puzzles/VoyageRule.h"
#include "Tests/AutomationCommon.h"
#include "UI/LabelComponent.h"
#include "World/CameraScreen.h"
#include "World/HingedDoor.h"
#include "World/OuterSea.h"

namespace
{
	constexpr EAutomationTestFlags VoyageFlags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter;

	struct FSailResult
	{
		double Seconds = 0.0;
		double Tightest = UE_BIG_NUMBER;
		int32 WheelMoves = 0;
	};

	/** Автоматиката кара по линията, докато стигне 3 км по права линия от началото. Решава само през половин секунда, като човек. */
	FSailResult Sail(FVoyage& Voyage, EBoatSpeed Speed, const FSeaPath& Path, TFunctionRef<bool(const FVoyage&)> IsDone, double Limit = 1200.0)
	{
		FSailResult Result;
		for (int32 Tick = 0; !IsDone(Voyage) && Result.Seconds < Limit; ++Tick)
		{
			if (Tick % 10 == 0 && Voyage.CanSteer())
			{
				Voyage.Lever = Speed;
				const int32 Wheel = FTestPilot::ChooseWheel(Voyage, Path);
				Result.WheelMoves += Wheel != Voyage.Wheel;
				Voyage.Wheel = Wheel;
			}
			Voyage.Step(0.05);
			Result.Seconds += 0.05;
			Result.Tightest = FMath::Min(Result.Tightest, FSeaMap::Get().GetRoom(Voyage.Boat.Place));
		}
		return Result;
	}

	bool IsFar(const FVoyage& Voyage) { return Voyage.Boat.Place.Size() >= 3000.0; }
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSeaMapTest, "Nerey.Puzzle8.Map", VoyageFlags)
bool FSeaMapTest::RunTest(const FString&)
{
	const FSeaMap& Map = FSeaMap::Get();
	AddInfo(FString::Printf(TEXT("Скали: %d, път %.0f м, разклонение на %.0f м"), Map.Rocks.Num(), Map.Open.GetLength(), Map.Fork));
	TestTrue(TEXT("Скалите са разумен брой"), Map.Rocks.Num() > 200 && Map.Rocks.Num() < 1500);
	// Подводницата минава навсякъде по средата на верния път и на левия канал до задънването.
	const auto CheckPath = [&](const FSeaPath& Path, double End, const TCHAR* Name)
	{
		int32 Blocked = 0;
		for (double Along = 60.0; Along < End; Along += 5.0)
		{
			Blocked += Map.FindHit(Path.GetPoint(Along), Path.GetYaw(Along), 6.0) != nullptr;
		}
		TestEqual(FString(TEXT("Свободно по средата: ")) + Name, Blocked, 0);
	};
	CheckPath(Map.Open, Map.Open.Project({ 3500.0, -20.0 }), TEXT("верният път"));
	CheckPath(Map.Dead, Map.Fork + 250.0, TEXT("левият канал"));

	// 0–800 м открито, после три завоя, после разклонение.
	TestTrue(TEXT("В началото е открито"), Map.GetRoom({ 100.0, 0.0 }) > 200.0 && Map.GetRoom({ 100.0, 150.0 }) > 80.0);
	TestTrue(TEXT("След 800 м е канал"), Map.GetRoom({ 900.0, 120.0 }) < 0.0 && Map.GetRoom({ 900.0, -80.0 }) < 0.0);
	int32 Bends = 0;
	double Sign = 0.0;
	for (double Along = 400.0; Along < Map.Fork - 60.0; Along += 10.0)
	{
		const double Turn = FRotator::NormalizeAxis(Map.Open.GetYaw(Along + 10.0) - Map.Open.GetYaw(Along));
		if (FMath::Abs(Turn) > 0.5 && FMath::Sign(Turn) != Sign)
		{
			Sign = FMath::Sign(Turn);
			++Bends;
		}
	}
	TestEqual(TEXT("Завоите между 800 и 2000 м са три"), Bends, 3);
	const auto GetWidth = [&](const FSeaPath& Path, double Along) { return Map.GetRoom(Path.GetPoint(Along)); };
	TestTrue(TEXT("Левият е широк, десният е тесен"), GetWidth(Map.Dead, Map.Fork + 220.0) > GetWidth(Map.Open, Map.Fork + 400.0) * 1.6);
	const FVector2D ForkPlace = Map.Open.GetPoint(Map.Fork);
	double DeadEnd = 0.0;
	for (double Away = 100.0; Away < 800.0; Away += 1.0)
	{
		if (Map.GetRoom(ForkPlace + (Map.Dead.Points.Last() - ForkPlace).GetSafeNormal() * Away) > 0.0)
		{
			DeadEnd = Away;
		}
	}
	TestTrue(FString::Printf(TEXT("Левият свършва след 400 м (%.0f)"), DeadEnd), FMath::Abs(DeadEnd - 400.0) < 15.0);

	// Стената няма дупка: каквато и да е посоката, корпусът не излиза от каналите.
	int32 Escapes = 0;
	for (double Along = 0.0; Along < Map.Open.GetLength(); Along += 40.0)
	{
		for (double Yaw = 0.0; Yaw < 360.0; Yaw += 15.0)
		{
			FVector2D Place = Map.Open.GetPoint(Along);
			const FVector2D Way(FMath::Cos(FMath::DegreesToRadians(Yaw)), FMath::Sin(FMath::DegreesToRadians(Yaw)));
			for (int32 Step = 0; Step < 700 && !Map.FindHit(Place, Yaw); ++Step)
			{
				Place += Way * 2.0;
				if (Map.GetRoom(Place) < -30.0)
				{
					++Escapes;
					break;
				}
			}
		}
	}
	TestEqual(TEXT("От каналите не се излиза през скалите"), Escapes, 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FVoyageTest, "Nerey.Puzzle8.Voyage", VoyageFlags)
bool FVoyageTest::RunTest(const FString&)
{
	const FSeaMap& Map = FSeaMap::Get();
	// Целият път на трите скорости.
	const struct { EBoatSpeed Speed; const TCHAR* Name; double Low, High; } Runs[] = { { EBoatSpeed::Medium, TEXT("среден"), 300.0, 360.0 }, { EBoatSpeed::Full, TEXT("пълен"), 200.0, 260.0 }, { EBoatSpeed::Slow, TEXT("бавен"), 590.0, 680.0 } };
	for (const auto& Run : Runs)
	{
		FVoyage Voyage;
		const FSailResult Result = Sail(Voyage, Run.Speed, Map.Open, IsFar);
		AddInfo(FString::Printf(TEXT("%s ход: %.0f сек, %d удара, щурвалът е местен %d пъти, най-тясно %.0f м"), Run.Name, Result.Seconds, Voyage.GetHits(), Result.WheelMoves, Result.Tightest));
		TestTrue(FString::Printf(TEXT("%s ход стига до 3 км за %.0f секунди"), Run.Name, Result.Seconds), IsFar(Voyage) && Result.Seconds >= Run.Low && Result.Seconds <= Run.High);
		TestEqual(FString::Printf(TEXT("%s ход: без удар"), Run.Name), Voyage.GetHits(), 0);
	}

	// Тежко и плавно.
	{
		FVoyage Voyage;
		Voyage.Lever = EBoatSpeed::Full;
		Voyage.Step(5.0);
		TestTrue(TEXT("Ускорява бавно"), Voyage.Boat.Speed > 1.0 && Voyage.Boat.Speed < 3.0);
		Voyage.Step(40.0);
		TestEqual(TEXT("Пълен ход е 15 м/с"), Voyage.Boat.Speed, 15.0, 0.01);
		TestEqual(TEXT("На пълен ход сонарът е шумен"), Voyage.GetSonarNoise(), 1.0, 0.01);
		const double Before = Voyage.Boat.Place.X;
		Voyage.Lever = EBoatSpeed::Stop;
		Voyage.Step(5.0);
		TestTrue(TEXT("И спира бавно"), Voyage.Boat.Speed > 10.0 && Voyage.Boat.Place.X > Before + 50.0);
	}
	{
		FVoyage Voyage;
		Voyage.Wheel = 2;
		Voyage.Step(20.0);
		TestEqual(TEXT("Спряла не завива"), Voyage.Boat.Yaw, 0.0, 0.001);
		double Last = 0.0;
		for (int32 Wheel = 1; Wheel <= 2; ++Wheel)
		{
			FVoyage Turning;
			Turning.Lever = EBoatSpeed::Medium;
			Turning.Step(20.0);
			Turning.Wheel = Wheel;
			Turning.Step(0.5);
			TestTrue(TEXT("Завива със закъснение"), Turning.Boat.Yaw < 0.3);
			Turning.Step(10.0);
			TestTrue(TEXT("Силният рул завива повече"), Turning.Boat.Yaw > Last + 5.0);
			Last = Turning.Boat.Yaw;
		}
	}
	{
		FVoyage Voyage;
		Voyage.Lever = EBoatSpeed::Medium;
		Voyage.Step(40.0);
		TestEqual(TEXT("На среден ход сонарът е ясен"), Voyage.GetSonarNoise(), 0.0);
	}

	// Удар: направо в стената на първия завой.
	{
		FVoyage Voyage;
		Voyage.Lever = EBoatSpeed::Full;
		for (int32 Step = 0; Step < 6000 && Voyage.GetHits() == 0; ++Step)
		{
			Voyage.Step(0.05);
		}
		TestTrue(TEXT("Без завиване удря скала"), Voyage.GetHits() == 1 && Voyage.GetState() == EVoyageState::Hit);
		TestTrue(TEXT("Спира на място"), !Voyage.IsMoving() && Voyage.Lever == EBoatSpeed::Stop && !Voyage.CanSteer());
		const FSeaRock* Rock = Map.Rocks.FindByPredicate([&](const FSeaRock& R) { return FMath::Abs(FVector2D::Distance(R.Place, Voyage.GetHitPlace()) - R.Radius) < 1.5; });
		TestNotNull(TEXT("Допирът е точно на ръба на скала"), Rock);
		const FVector2D Where = Voyage.Boat.Place;
		Voyage.Step(2.5);
		TestTrue(TEXT("Първо стои до скалата"), Voyage.Boat.Place.Equals(Where, 0.01));
		Voyage.Step(7.3);
		TestTrue(TEXT("До 10-ата секунда не слуша"), !Voyage.CanSteer());
		Voyage.Step(0.3);
		TestTrue(TEXT("След 10 секунди пак слуша и е спряла"), Voyage.CanSteer() && !Voyage.IsMoving());
		double Distance = 0.0;
		const double Along = Map.Open.Project(Voyage.Boat.Place, &Distance);
		TestTrue(FString::Printf(TEXT("В средата на канала е (%.1f м)"), Distance), Distance < 1.0 && FMath::Abs(FRotator::NormalizeAxis(Map.Open.GetYaw(Along) - Voyage.Boat.Yaw)) < 6.0);
		const FSailResult Rest = Sail(Voyage, EBoatSpeed::Medium, Map.Open, IsFar);
		TestTrue(TEXT("И оттам се стига до края"), IsFar(Voyage) && Voyage.GetHits() == 1);
	}

	// Удар от всяко място: връща се на свободно и пътят продължава.
	int32 Bad = 0, Tried = 0;
	for (double Along = 100.0; Along < Map.Open.GetLength() - 60.0; Along += 45.0)
	{
		for (const double Off : { -70.0, 70.0 })
		{
			FVoyage Voyage;
			Voyage.PlaceAt(Map.Open.GetPoint(Along), Map.Open.GetYaw(Along) + Off);
			if (Map.FindHit(Voyage.Boat.Place, Voyage.Boat.Yaw))
			{
				continue;
			}
			Voyage.Lever = EBoatSpeed::Full;
			for (int32 Step = 0; Step < 3000 && Voyage.GetHits() == 0; ++Step)
			{
				Voyage.Step(0.05);
			}
			Voyage.Step(FVoyage::HitTime + 0.1);
			++Tried;
			if (Voyage.GetHits() != 1 || !Voyage.CanSteer() || Map.FindHit(Voyage.Boat.Place, Voyage.Boat.Yaw, 4.0))
			{
				++Bad;
				AddInfo(FString::Printf(TEXT("Лошо връщане: от %.0f м, %+.0f градуса, до %s"), Along, Off, *Voyage.Boat.Place.ToString()));
			}
		}
	}
	TestTrue(TEXT("Пробвани са много удари"), Tried > 40);
	TestEqual(TEXT("След удар винаги е на свободно място"), Bad, 0);

	// Задънен канал.
	{
		FVoyage Voyage;
		const FSailResult In = Sail(Voyage, EBoatSpeed::Medium, Map.Dead, [](const FVoyage& V) { return V.GetReturns() > 0 || V.GetHits() > 0; });
		TestTrue(TEXT("В левия канал стига до края му без удар"), Voyage.GetReturns() == 1 && Voyage.GetHits() == 0 && Voyage.GetState() == EVoyageState::Returning);
		double Seconds = 0.0;
		int32 Touches = 0;
		while (Voyage.GetState() == EVoyageState::Returning && Seconds < 90.0)
		{
			Voyage.Step(0.1);
			Seconds += 0.1;
			Touches += Map.FindHit(Voyage.Boat.Place, Voyage.Boat.Yaw) != nullptr;
		}
		AddInfo(FString::Printf(TEXT("Връщането трае %.0f секунди"), Seconds));
		TestTrue(TEXT("Връща се сама пред разклонението"), Voyage.CanSteer() && FMath::Abs(Map.Open.Project(Voyage.Boat.Place) - (Map.Fork - 60.0)) < 3.0 && Seconds < 45.0);
		TestEqual(TEXT("По пътя назад не минава през скала"), Touches, 0);
		Sail(Voyage, EBoatSpeed::Medium, Map.Open, IsFar);
		TestTrue(TEXT("После минава през десния"), IsFar(Voyage) && Voyage.GetHits() == 0);
	}

	// Заключване в движение.
	{
		FVoyage Voyage;
		Voyage.Lever = EBoatSpeed::Full;
		Voyage.Step(50.0);
		Voyage.Lock();
		Voyage.Step(14.0);
		TestTrue(TEXT("След заключване спира и не удря"), !Voyage.IsMoving() && Voyage.GetHits() == 0 && Voyage.GetState() == EVoyageState::Locked);
		Voyage.Lever = EBoatSpeed::Full;
		Voyage.Step(10.0);
		TestTrue(TEXT("И вече не тръгва"), !Voyage.IsMoving());
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSonarTest, "Nerey.Puzzle8.Sonar", VoyageFlags)
bool FSonarTest::RunTest(const FString&)
{
	const FSeaMap& Map = FSeaMap::Get();
	FVoyage Voyage;
	const double Along = Map.Fork - 150.0;
	Voyage.PlaceAt(Map.Open.GetPoint(Along), Map.Open.GetYaw(Along));
	FSonarPicture Sonar;
	Sonar.Ping(Voyage);
	Sonar.Draw(FSonarPicture::SweepTime + 0.1, false);
	const auto SaveImage = [&](const TCHAR* Name)
	{
		// За гледане от човек.
		TArray<uint8> Bytes;
		const FString Header = FString::Printf(TEXT("P6 %d %d 255\n"), FSonarPicture::Size, FSonarPicture::Size);
		for (const TCHAR C : Header) { Bytes.Add(static_cast<uint8>(C)); }
		for (const FColor& Pixel : Sonar.Pixels) { Bytes.Append({ Pixel.R, Pixel.G, Pixel.B }); }
		FFileHelper::SaveArrayToFile(Bytes, *(FPaths::ProjectSavedDir() / TEXT("Screenshots/Sonar") / Name + TEXT(".ppm")));
	};
	SaveImage(TEXT("fork_medium"));
	const FVector2D Forward = Voyage.Boat.GetForward(), Side(-Forward.Y, Forward.X);
	const auto LightAt = [&](const FVector2D& Place) { return Sonar.GetLight(FSonarPicture::ToScreen((Place - Voyage.Boat.Place) | Forward, (Place - Voyage.Boat.Place) | Side)); };
	const auto Middle = [&](const FSeaPath& Path, double From, double To)
	{
		double Most = 0.0;
		for (double At = From; At <= To; At += 10.0)
		{
			Most = FMath::Max(Most, LightAt(Path.GetPoint(At)));
		}
		return Most;
	};
	// Кръговете на разстоянията са по-слаби от ехата.
	TestTrue(TEXT("Преди разклонението се виждат и двата канала"), Middle(Map.Open, Map.Fork + 100.0, Map.Fork + 380.0) < 0.5 && Middle(Map.Dead, Map.Fork + 60.0, Map.Fork + 240.0) < 0.5);
	const FVector2D Wedge = (Map.Open.GetPoint(Map.Fork + 330.0) + Map.Dead.GetPoint(Map.Fork + 300.0)) / 2.0;
	const FSeaRock* Between = Algo::MinElementBy(Map.Rocks, [&](const FSeaRock& Rock) { return FVector2D::Distance(Rock.Place, Wedge); });
	TestTrue(TEXT("Между тях има скали"), LightAt(Between->Place) > 0.55);
	const FVector2D End = Map.Dead.GetPoint(Map.Fork) + (Map.Dead.Points.Last() - Map.Dead.GetPoint(Map.Fork)).GetSafeNormal() * 415.0;
	const FSeaRock* Wall = Algo::MinElementBy(Map.Rocks, [&](const FSeaRock& Rock) { return FVector2D::Distance(Rock.Place, End); });
	TestTrue(TEXT("Вижда се и че левият е задънен"), LightAt(Wall->Place) > 0.55);
	const int32 Clear = Sonar.GetEchoCount();
	Sonar.Ping(Voyage);
	Sonar.Draw(FSonarPicture::SweepTime + 0.1, true);
	SaveImage(TEXT("fork_path"));
	TestTrue(TEXT("Решението е линия по верния път"), Middle(Map.Open, Map.Fork + 100.0, Map.Fork + 300.0) > 0.7);

	FVoyage Fast = Voyage;
	Fast.Boat.Speed = 15.0;
	Sonar.Ping(Fast);
	Sonar.Draw(FSonarPicture::SweepTime + 0.1, false);
	SaveImage(TEXT("fork_full"));
	TestTrue(TEXT("На пълен ход картината е друга и шумна"), Fast.GetSonarNoise() > 0.9 && Sonar.GetEchoCount() != Clear);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHelmConsoleTest, "Nerey.Puzzle8.Console", VoyageFlags)
bool FHelmConsoleTest::RunTest(const FString&)
{
	for (const bool bSafe : { false, true })
	{
		FTestWorldWrapper Wrapper;
		if (!Wrapper.CreateTestWorld(EWorldType::Game) || !Wrapper.BeginPlayInTestWorld())
		{
			Wrapper.ForwardErrorMessages(this);
			return false;
		}
		UWorld* World = Wrapper.GetTestWorld();
		UStorySubsystem* Story = World->GetSubsystem<UStorySubsystem>();
		UHintSubsystem* Hints = World->GetSubsystem<UHintSubsystem>();
		UCountdownSubsystem* Countdown = World->GetSubsystem<UCountdownSubsystem>();
		for (int32 Number = 1; Number <= 7; ++Number)
		{
			Story->CompletePuzzle(Number);
		}
		const FTransform DoorPlace(FVector(2000.0, 0.0, 0.0));
		AHingedDoor* Hatch = World->SpawnActorDeferred<AHingedDoor>(AHingedDoor::StaticClass(), DoorPlace);
		FindFProperty<FBoolProperty>(AHingedDoor::StaticClass(), TEXT("bLocked"))->SetPropertyValue_InContainer(Hatch, true);
		FindFProperty<FIntProperty>(AHingedDoor::StaticClass(), TEXT("OpensAfterPuzzle"))->SetPropertyValue_InContainer(Hatch, 8);
		Hatch->FinishSpawning(DoorPlace);
		AOuterSea* Sea = World->SpawnActor<AOuterSea>(FVector(0.0, 0.0, -50000.0), FRotator::ZeroRotator);
		for (int32 Missile = 1; Missile <= 4; ++Missile)
		{
			Sea->Launch(Missile);
		}
		Sea->FinishRelease();
		ACameraScreen* Screen = World->SpawnActor<ACameraScreen>(FVector(26.0, 72.0, 150.0), FRotator::ZeroRotator);
		FindFProperty<FObjectProperty>(ACameraScreen::StaticClass(), TEXT("Sea"))->SetObjectPropertyValue_InContainer(Screen, Sea);
		AHelmConsole* Helm = World->SpawnActor<AHelmConsole>(FVector::ZeroVector, FRotator::ZeroRotator);
		FindFProperty<FObjectProperty>(AHelmConsole::StaticClass(), TEXT("Screen"))->SetObjectPropertyValue_InContainer(Helm, Screen);
		ANereyCharacter* Hero = World->SpawnActor<ANereyCharacter>(FVector(1500.0, 0.0, 90.0), FRotator::ZeroRotator);
		Hero->GetCharacterMovement()->DisableMovement();
		const auto Run = [&](double Seconds) { for (double Time = 0.0; Time < Seconds; Time += 0.1) { Wrapper.TickTestWorld(0.1f); } };
		const auto Says = [&](const TCHAR* Text) { return Helm->GetStatusText().ToString().Contains(Text); };
		// Ръката посяга до 0.9 секунди и чак тогава лостът тръгва.
		const auto Press = [&](EHelmGrip Grip) { Helm->Interact(*Hero, Helm->GetGrip(Grip)); Run(AHelmConsole::HandWait + 0.2); };
		Run(9.5);
		Countdown->StartCountdown(1800.0);

		if (!bSafe)
		{
			Hints->Tick(0.f);
			TestTrue(TEXT("Долу подсказката е за люка"), Hints->GetStep() == UHintSubsystem::EStep::BridgeHatch);
		}
		Hero->SetActorLocation(FVector(110.0, -40.0, 90.0));
		Run(0.3);
		TestTrue(TEXT("На мостика подсказката е за пътя"), Hints->GetStep() == UHintSubsystem::EStep::SteerAway);
		Press(EHelmGrip::Camera);
		TestTrue(TEXT("Нос"), Sea->GetCamera() == EOuterCamera::Bow);
		Press(EHelmGrip::Camera);
		TestTrue(TEXT("Кърма"), Sea->GetCamera() == EOuterCamera::Stern);
		Press(EHelmGrip::Camera);
		TestTrue(TEXT("Кула"), Sea->GetCamera() == EOuterCamera::Tower);
		Press(EHelmGrip::Camera);
		TestTrue(TEXT("Пак нос"), Sea->GetCamera() == EOuterCamera::Bow);

		// Петте положения на щурвала и четирите на лоста.
		TArray<FString> Names;
		for (int32 Index = 0; Index < 5; ++Index) { Press(EHelmGrip::WheelLeft); }
		TestEqual(TEXT("Силно ляво е краят"), Helm->GetVoyage().Wheel, -2);
		for (int32 Index = 0; Index < 5; ++Index)
		{
			Names.AddUnique(AHelmConsole::GetWheelName(Helm->GetVoyage().Wheel).ToString());
			Press(EHelmGrip::WheelRight);
		}
		TestTrue(TEXT("Щурвалът има 5 положения"), Names.Num() == 5 && Helm->GetVoyage().Wheel == 2);
		Press(EHelmGrip::WheelLeft);
		Press(EHelmGrip::WheelLeft);
		Names.Reset();
		for (int32 Index = 0; Index < 5; ++Index)
		{
			Names.AddUnique(AHelmConsole::GetSpeedName(Helm->GetVoyage().Lever).ToString());
			Press(EHelmGrip::SpeedUp);
		}
		TestTrue(TEXT("Лостът има 4 положения"), Names == TArray<FString>({ TEXT("СТОП"), TEXT("БАВЕН"), TEXT("СРЕДЕН"), TEXT("ПЪЛЕН") }) && Helm->GetVoyage().Lever == EBoatSpeed::Full);
		Run(10.0);
		TestTrue(TEXT("Сцената отвън се движи с нея, а лампите и нивото не"), Sea->GetBoat().GetLocation().X > 1000.0 && Sea->GetSpeed() > 3.0 && Hero->GetRumble() > 0.2f && Hero->GetActorLocation().X < 200.0);
		Sea->Watch();
		Run(0.2);
		TestTrue(TEXT("Около нея има дъно и скали само на части"), Sea->GetRockCount() < FSeaMap::Get().Rocks.Num() / 3 && Sea->GetFloorCount() > 0 && Sea->GetFloorCount() < 40);
		TestTrue(TEXT("Разстоянието е по права линия от ракетите"), FMath::IsNearlyEqual(Helm->GetDistanceKm(), Sea->GetDistanceToMissilesKm(), 1e-6));

		// Наклон в завой.
		Press(EHelmGrip::WheelRight);
		Press(EHelmGrip::WheelRight);
		Run(14.0);
		const FVector2D Tilt = World->GetSubsystem<UHullSubsystem>()->GetTilt();
		TestTrue(FString::Printf(TEXT("При завой се накланя до 3 градуса (%.1f)"), Tilt.Y), FMath::Abs(Tilt.Y) > 0.8 && FMath::Abs(Tilt.Y) <= 3.4);

		// Удар: през самия пулт.
		Helm->PlaceBoat({ 900.0, 40.0 }, 90.0);
		Press(EHelmGrip::SpeedUp);
		for (int32 Index = 0; Index < 600 && Helm->GetVoyage().GetHits() == 0; ++Index) { Run(0.1); }
		TestTrue(TEXT("Ударът тресе, казва се и пултът не слуша"), Hero->IsShaking() && Says(TEXT("УДАР В СКАЛА")) && !Helm->MoveSpeed(1) && !Helm->TurnWheel(1) && !Helm->IsSolved());
		Run(10.2);
		TestTrue(TEXT("След 10 секунди пак е в канала"), Says(TEXT("ОТДАЛЕЧИ СЕ")) && Helm->MoveSpeed(1));

		// Подсказките, третата рисува линията.
		Countdown->AdvanceBy(421.0);
		Hints->Tick(0.f);
		for (const TCHAR* Text : { TEXT("На среден ход сонарът е ясен"), TEXT("На разклонението десният канал е отворен"), TEXT("линия на сонара показва пътя") })
		{
			TestFalse(TEXT("Линията още я няма"), Helm->IsPathShown());
			Hints->Ask(true);
			TestTrue(FString(TEXT("Подсказка: ")) + Text, Hints->GetText().ToString().Contains(Text));
		}
		Run(0.2);
		TestTrue(TEXT("Третата подсказка показва линията"), Helm->IsPathShown());

		// Краят.
		Helm->PlaceBoat({ bSafe ? 3040.0 : 1500.0, bSafe ? -20.0 : -60.0 }, 0.0);
		Run(0.1);
		TestTrue(TEXT("Люкът към капсулата още е заключен"), Hatch->IsLocked());
		Press(EHelmGrip::Lock);
		if (!bSafe)
		{
			TestTrue(TEXT("Под 3 км първо пита"), !Helm->IsSolved() && Says(TEXT("ОПАСНО БЛИЗО ДО РАКЕТИТЕ. ПОТВЪРДИ?")));
			Run(AHelmConsole::ConfirmTime + 0.3);
			TestTrue(TEXT("Без потвърждение нищо не става"), !Helm->IsConfirming() && !Helm->IsSolved());
			Press(EHelmGrip::Lock);
			Press(EHelmGrip::Lock);
		}
		TestTrue(TEXT("Курсът е заключен"), Helm->IsSolved() && Story->GetProgress() == 8 && Says(bSafe ? TEXT("БЕЗОПАСНО РАЗСТОЯНИЕ") : TEXT("ОПАСНО БЛИЗО")));
		TestEqual(TEXT("Краят е според разстоянието"), Helm->IsSafe(), bSafe);
		TestFalse(TEXT("Люкът към капсулата е отключен"), Hatch->IsLocked());
		TestTrue(TEXT("Часовникът показва капсулата"), Hero->GetWatch()->GetShownMessage().ToString().Contains(TEXT("НАМЕРИ СПАСИТЕЛНАТА КАПСУЛА")));
		TestTrue(TEXT("Таймерът продължава"), Countdown->IsRunning());
		const double Km = Helm->GetDistanceKm();
		Press(EHelmGrip::SpeedUp);
		Press(EHelmGrip::Lock);
		Run(3.0);
		TestTrue(TEXT("Изборът е окончателен"), Helm->GetDistanceKm() == Km && !Helm->GetVoyage().IsMoving() && Helm->IsSafe() == bSafe);

		// Записът.
		FActorRecord Record;
		Helm->SaveState(Record);
		Helm->Destroy();
		AHelmConsole* Loaded = World->SpawnActor<AHelmConsole>(FVector::ZeroVector, FRotator::ZeroRotator);
		Loaded->LoadState(Record);
		Loaded->RestoreSolved();
		Run(0.3);
		TestTrue(TEXT("Записът помни избора и мястото"), Loaded->IsSolved() && Loaded->IsSafe() == bSafe && FMath::IsNearlyEqual(Loaded->GetDistanceKm(), Km, 0.001) && Loaded->GetVoyage().GetState() == EVoyageState::Locked && Loaded->IsPathShown());
		Wrapper.ForwardErrorMessages(this);
	}
	return true;
}

/** 00:00 идва и докато подводницата се движи. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FVoyageLossTest, "Nerey.Puzzle8.Loss", VoyageFlags)
bool FVoyageLossTest::RunTest(const FString&)
{
	FTestWorldWrapper Wrapper;
	if (!Wrapper.CreateTestWorld(EWorldType::Game) || !Wrapper.BeginPlayInTestWorld())
	{
		Wrapper.ForwardErrorMessages(this);
		return false;
	}
	UWorld* World = Wrapper.GetTestWorld();
	for (int32 Number = 1; Number <= 7; ++Number)
	{
		World->GetSubsystem<UStorySubsystem>()->CompletePuzzle(Number);
	}
	ANereyGameMode* GameMode = World->SpawnActor<ANereyGameMode>();
	GameMode->BeginGame(30.0);
	AHelmConsole* Helm = World->SpawnActor<AHelmConsole>(FVector::ZeroVector, FRotator::ZeroRotator);
	Helm->MoveSpeed(1);
	Helm->MoveSpeed(1);
	for (int32 Index = 0; Index < 200; ++Index) { Wrapper.TickTestWorld(0.1f); }
	TestTrue(TEXT("Движи се, а времето тече"), Helm->GetVoyage().IsMoving() && GameMode->GetPhase() == EGamePhase::Playing);
	World->GetSubsystem<UCountdownSubsystem>()->AdvanceBy(30.0);
	Wrapper.TickTestWorld(0.1f);
	TestTrue(TEXT("00:00 е загуба и по време на движение"), GameMode->GetPhase() == EGamePhase::Lost && GameMode->GetEnding() == EEnding::Bad);
	Wrapper.ForwardErrorMessages(this);
	return true;
}

#endif
