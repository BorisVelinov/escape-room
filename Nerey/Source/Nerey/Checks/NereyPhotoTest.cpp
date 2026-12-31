#if WITH_DEV_AUTOMATION_TESTS

#include "Core/HintSubsystem.h"
#include "Core/CountdownSubsystem.h"
#include "Checks/GraphicsParam.h"
#include "Nerey.h"
#include "AssetRegistry/IAssetRegistry.h"
#include "Camera/CameraComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/Engine.h"
#include "Engine/PointLight.h"
#include "Engine/PostProcessVolume.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/GameViewportClient.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Inventory/InventoryComponent.h"
#include "Inventory/ItemDefinition.h"
#include "Inventory/ItemPickup.h"
#include "Materials/MaterialInterface.h"
#include "Misc/AutomationTest.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "Player/HeldItemComponent.h"
#include "Player/ArmRigComponent.h"
#include "Player/NereyCharacter.h"
#include "Player/NereyPlayerController.h"
#include "Player/WristWatchComponent.h"
#include "Puzzles/FusePanel.h"
#include "Core/StorySubsystem.h"
#include "Puzzles/ReactorConsole.h"
#include "Tests/AutomationCommon.h"
#include "UnrealClient.h"
#include "World/HingedDoor.h"
#include "World/NereyAtmosphere.h"
#include "World/NereyLamp.h"

/**
 * Снима отсека от избрани места без ток и с ток, за преглед на светлината и материалите.
 * Снимките са в Saved/Screenshots/Photo. Пуска се само в играта (-game).
 */
namespace
{
	struct FPhotoView
	{
		const TCHAR* Name;
		FVector Place;
		FVector Target;
	};

	const FPhotoView PhotoViews[] =
	{
		{ TEXT("1_door"), FVector(-330.0, -10.0, -210.0), FVector(280.0, 20.0, -185.0) },
		{ TEXT("2_back"), FVector(170.0, 40.0, -210.0), FVector(-420.0, -30.0, -190.0) },
		{ TEXT("3_bench"), FVector(-90.0, -30.0, -210.0), FVector(-165.0, -200.0, -205.0) },
		{ TEXT("4_panel"), FVector(50.0, 30.0, -210.0), FVector(60.0, 200.0, -170.0) },
		{ TEXT("5_box"), FVector(140.0, 60.0, -210.0), FVector(220.0, 200.0, -180.0) },
		{ TEXT("6_valve"), FVector(140.0, -60.0, -210.0), FVector(50.0, -200.0, -190.0) },
		{ TEXT("7_hall"), FVector(735.0, 40.0, 90.0), FVector(1020.0, 0.0, 115.0) },
		{ TEXT("8_canteen"), FVector(865.0, -130.0, 90.0), FVector(880.0, -430.0, 110.0) },
		{ TEXT("9_canteen_back"), FVector(900.0, -390.0, 90.0), FVector(900.0, -100.0, 110.0) },
		{ TEXT("a_cabin"), FVector(850.0, 145.0, 90.0), FVector(905.0, 330.0, 105.0) },
		{ TEXT("b_cabin_side"), FVector(830.0, 240.0, 90.0), FVector(1008.0, 190.0, 120.0) },
		{ TEXT("c_bunk"), FVector(885.0, 175.0, 90.0), FVector(745.0, 270.0, 95.0) },
		{ TEXT("d_table"), FVector(905.0, -250.0, 90.0), FVector(790.0, -310.0, 75.0) },
		{ TEXT("e_galley"), FVector(890.0, -290.0, 90.0), FVector(1000.0, -340.0, 110.0) },
		{ TEXT("g_steam_door"), FVector(985.0, 0.0, 90.0), FVector(1300.0, 0.0, 120.0) },
		{ TEXT("h_steam_hall"), FVector(1085.0, 10.0, 90.0), FVector(1600.0, 0.0, 115.0) },
		{ TEXT("i_steam_gauge"), FVector(1425.0, 20.0, 90.0), FVector(1420.0, -80.0, 140.0) },
		{ TEXT("j_steam_pipes"), FVector(1290.0, -20.0, 90.0), FVector(1420.0, 80.0, 80.0) },
		{ TEXT("k_steam_leak"), FVector(1470.0, 15.0, 90.0), FVector(1585.0, -60.0, 135.0) },
		{ TEXT("l_steam_back"), FVector(2030.0, 0.0, 90.0), FVector(1600.0, 0.0, 100.0) },
		{ TEXT("m_steam_floor"), FVector(1200.0, 0.0, 90.0), FVector(1290.0, 10.0, 0.0) },
		{ TEXT("n_radio"), FVector(2150.0, 0.0, 90.0), FVector(2400.0, 60.0, 105.0) },
		{ TEXT("o_radio_desk"), FVector(2300.0, -30.0, 90.0), FVector(2300.0, 118.0, 105.0) },
		{ TEXT("p_radio_terminal"), FVector(2280.0, 20.0, 90.0), FVector(2350.0, -110.0, 135.0) },
		{ TEXT("r_radio_rack"), FVector(2300.0, 60.0, 90.0), FVector(2200.0, -90.0, 120.0) },
		{ TEXT("q_vestibule"), FVector(2470.0, -60.0, 90.0), FVector(2700.0, 60.0, 115.0) },
		{ TEXT("s_stairs_low"), FVector(330.0, 0.0, -210.0), FVector(640.0, 0.0, 0.0) },
		{ TEXT("s_stairs_top"), FVector(675.0, 60.0, 90.0), FVector(330.0, -20.0, -120.0) },
		{ TEXT("t_bypass"), FVector(2600.0, 440.0, 90.0), FVector(1500.0, 420.0, 115.0) },
		{ TEXT("t_bypass_sign"), FVector(560.0, 410.0, 90.0), FVector(386.0, 500.0, 150.0) },
		{ TEXT("u_missile"), FVector(-510.0, 440.0, 90.0), FVector(-1200.0, 0.0, 115.0) },
		{ TEXT("u_missile_grille"), FVector(-1000.0, -60.0, 90.0), FVector(-1000.0, -470.0, 100.0) },
		{ TEXT("u_missile_officer"), FVector(-1090.0, -232.0, 90.0), FVector(-1190.0, -420.0, 20.0) },
		{ TEXT("u_missile_officer_near"), FVector(-1120.0, -340.0, 90.0), FVector(-1225.0, -425.0, 20.0) },
		{ TEXT("2_breather"), FVector(-250.0, 10.0, -210.0), FVector(-190.0, -66.0, -292.0) },
		{ TEXT("q_bridge_hatch"), FVector(2580.0, 40.0, 90.0), FVector(2690.0, -40.0, 235.0) },
		{ TEXT("u_missile_reactor"), FVector(-1320.0, 20.0, 90.0), FVector(-1660.0, 0.0, 130.0) },
		{ TEXT("u_missile_lock"), FVector(-1575.0, -95.0, 90.0), FVector(-1660.0, -104.0, 135.0) },
		{ TEXT("v_reactor"), FVector(-1760.0, 60.0, 90.0), FVector(-2100.0, 0.0, 130.0) },
		{ TEXT("v_reactor_console"), FVector(-1995.0, 0.0, 90.0), FVector(-2080.0, 0.0, 108.0) },
		{ TEXT("v_reactor_levers"), FVector(-2000.0, 45.0, 90.0), FVector(-2060.0, 45.0, 85.0) },
		{ TEXT("v_reactor_back"), FVector(-2000.0, -150.0, 90.0), FVector(-1690.0, 60.0, 110.0) },
		{ TEXT("v_reactor_bank"), FVector(-1800.0, 60.0, 90.0), FVector(-1960.0, 300.0, 105.0) },
		{ TEXT("v_reactor_side"), FVector(-1850.0, -90.0, 90.0), FVector(-1985.0, -300.0, 95.0) },
		{ TEXT("v_reactor_window"), FVector(-1998.0, 70.0, 90.0), FVector(-2370.0, -40.0, 150.0) },
		{ TEXT("t_bypass_middle"), FVector(1600.0, 432.0, 90.0), FVector(900.0, 425.0, 115.0) },
		{ TEXT("t_bypass_back"), FVector(200.0, 432.0, 90.0), FVector(1000.0, 440.0, 120.0) },
		{ TEXT("q_vestibule_left"), FVector(2600.0, 60.0, 90.0), FVector(2540.0, -150.0, 110.0) },
		{ TEXT("m6_console"), FVector(-1000.0, -310.0, 90.0), FVector(-1100.0, -500.0, 115.0) },
		{ TEXT("m6_lock1"), FVector(-1250.0, -340.0, 90.0), FVector(-1290.0, -480.0, 110.0) },
		{ TEXT("m6_lock2"), FVector(-900.0, -340.0, 90.0), FVector(-880.0, -480.0, 110.0) },
		{ TEXT("m6_bunk"), FVector(-620.0, -330.0, 90.0), FVector(-780.0, -470.0, 40.0) },
		{ TEXT("m6_lockers"), FVector(-660.0, -330.0, 90.0), FVector(-480.0, -370.0, 100.0) },
		{ TEXT("m6_officer"), FVector(-1520.0, -270.0, 90.0), FVector(-1570.0, -420.0, 10.0) },
		{ TEXT("m6_crate"), FVector(-1500.0, 370.0, 90.0), FVector(-1560.0, 465.0, 45.0) },
		{ TEXT("m6_hatch"), FVector(-1260.0, -350.0, 90.0), FVector(-1375.0, -400.0, 5.0) },
		{ TEXT("w7_entry"), FVector(-1362.0, -335.0, -210.0), FVector(-700.0, -330.0, -170.0) },
		{ TEXT("w7_middle"), FVector(-1420.0, -10.0, -210.0), FVector(-500.0, 0.0, -170.0) },
		{ TEXT("w7_pumps"), FVector(-1400.0, 60.0, -210.0), FVector(-1640.0, 120.0, -230.0) },
		{ TEXT("w7_manifold"), FVector(-1010.0, 296.0, -210.0), FVector(-820.0, 390.0, -195.0) },
		{ TEXT("w7_port"), FVector(-1000.0, -312.0, -210.0), FVector(-1210.0, -400.0, -165.0) },
		{ TEXT("w7_console"), FVector(-655.0, 0.0, -210.0), FVector(-480.0, 0.0, -160.0) },
		{ TEXT("w7_console_left"), FVector(-600.0, -70.0, -210.0), FVector(-488.0, -112.0, -170.0) },
		{ TEXT("w7_console_right"), FVector(-600.0, 90.0, -210.0), FVector(-500.0, 108.0, -190.0) },
		{ TEXT("w7_shaft_window"), FVector(-800.0, 15.0, 90.0), FVector(-800.0, -65.0, 118.0) },
		{ TEXT("f_desk"), FVector(880.0, 215.0, 90.0), FVector(985.0, 262.0, 85.0) },
	};

	/** Шкафовете и предметите на загадка 6 са зад ключ. Тук той не е нужен. */
	void UnlockLockers(UWorld* World)
	{
		for (AHingedDoor* Door : TActorRange<AHingedDoor>(World))
		{
			if (GetNameSafe(Door->GetRequiredItem()) == TEXT("DA_Locker_Tag"))
			{
				FindFProperty<FBoolProperty>(AHingedDoor::StaticClass(), TEXT("bLocked"))->SetPropertyValue_InContainer(Door, false);
			}
		}
	}

	void SkipPhotoIntro(APlayerController* Player)
	{
		if (ANereyPlayerController* Owner = Cast<ANereyPlayerController>(Player))
		{
			Owner->SkipIntro();
		}
	}

	UWorld* GetPhotoWorld()
	{
		for (const FWorldContext& Context : GEngine->GetWorldContexts())
		{
			if (Context.WorldType == EWorldType::Game && Context.World() && Context.World()->HasBegunPlay())
			{
				return Context.World();
			}
		}
		return nullptr;
	}
}

class FPhotoCommand : public IAutomationLatentCommand
{
public:
	virtual bool Update() override
	{
		UWorld* World = GetPhotoWorld();
		APlayerController* Player = World ? World->GetFirstPlayerController() : nullptr;
		ANereyCharacter* Hero = Player ? Cast<ANereyCharacter>(Player->GetPawn()) : nullptr;
		SkipPhotoIntro(Player);
		if (!Hero || !Hero->IsAwake())
		{
			return false;
		}
		const double Now = FPlatformTime::Seconds();
		if (Now < NextTime)
		{
			return false;
		}
		if (Index < 0)
		{
			ApplyGraphicsParam(*CastChecked<ANereyPlayerController>(Player));
			GEngine->GameViewport->RemoveAllViewportWidgets();
			Hero->GetCharacterMovement()->DisableMovement();
			Hero->GetWatch()->Toggle();
			Index = 0;
			// -PhotoOnly=steam: само местата с това в името и само с ток.
			FParse::Value(FCommandLine::Get(), TEXT("PhotoOnly="), Only);
			if (!Only.IsEmpty())
			{
				Index = UE_ARRAY_COUNT(PhotoViews);
			}
		}
		else if (bPlaced)
		{
			const FString Name = FString::Printf(TEXT("%s_%s.png"), bPower ? TEXT("on") : TEXT("off"), PhotoViews[Index].Name);
			FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir() / TEXT("Screenshots/Photo") / Name, false, false);
			bPlaced = false;
			++Index;
			NextTime = Now + 0.15;
			return false;
		}
		if (Index >= UE_ARRAY_COUNT(PhotoViews))
		{
			if (bPower)
			{
				return true;
			}
			TurnPowerOn(World);
			bPower = true;
			Index = 0;
			// Лампите се разпалват, димът се разсейва.
			NextTime = Now + 11.0;
			return false;
		}
		if (!Only.IsEmpty() && !MatchesOnly(PhotoViews[Index].Name))
		{
			++Index;
			return false;
		}
		const FPhotoView& View = PhotoViews[Index];
		Hero->SetActorLocation(View.Place, false, nullptr, ETeleportType::TeleportPhysics);
		Player->SetControlRotation((View.Target - View.Place - FVector(0.0, 0.0, 77.0)).Rotation());
		bPlaced = true;
		NextTime = Now + 1.1;
		return false;
	}

private:
	static void TurnPowerOn(UWorld* World)
	{
		for (AFusePanel* Panel : TActorRange<AFusePanel>(World))
		{
			int32 Slot = 0;
			for (const TCHAR* Amps : { TEXT("20"), TEXT("35"), TEXT("45") })
			{
				const FString Path = FString::Printf(TEXT("/Game/Nerey/Items/DA_Fuse_%s.DA_Fuse_%s"), Amps, Amps);
				Panel->InsertFuse(Slot++, LoadObject<UItemDefinition>(nullptr, *Path));
			}
			Panel->PullLever();
		}
		// -PhotoReactor: и загадка 5 е решена.
		if (FParse::Param(FCommandLine::Get(), TEXT("PhotoReactor")))
		{
			for (AReactorConsole* Console : TActorRange<AReactorConsole>(World))
			{
				Console->RestoreSolved();
				for (int32 Number = 1; Number <= Console->GetPuzzleNumber(); ++Number)
				{
					World->GetSubsystem<UStorySubsystem>()->CompletePuzzle(Number);
				}
			}
		}
	}

	/** PhotoOnly може да е няколко части от имена, разделени с +. */
	bool MatchesOnly(const TCHAR* Name) const
	{
		TArray<FString> Parts;
		Only.ParseIntoArray(Parts, TEXT("+"));
		return Parts.ContainsByPredicate([Name](const FString& Part) { return FString(Name).Contains(Part); });
	}

	FString Only;
	int32 Index = -1;
	double NextTime = 0.0;
	bool bPlaced = false;
	bool bPower = false;
};

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPhotoTest, "Nerey.Photo", EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)
bool FPhotoTest::RunTest(const FString&)
{
	AutomationOpenMap(TEXT("/Game/Nerey/Maps/L_Electrical"), true);
	ADD_LATENT_AUTOMATION_COMMAND(FPhotoCommand());
	return true;
}

/**
 * Снима ръката с часовника на различна светлина в Saved/Screenshots/Watch и проверява,
 * че текстът се побира, а ръката не минава през стени и врати.
 */
class FWatchPhotoCommand : public IAutomationLatentCommand
{
public:
	explicit FWatchPhotoCommand(FAutomationTestBase* InTest) : Test(InTest) {}

	virtual bool Update() override
	{
		UWorld* World = GetPhotoWorld();
		ANereyPlayerController* Player = World ? Cast<ANereyPlayerController>(World->GetFirstPlayerController()) : nullptr;
		ANereyCharacter* Hero = Player ? Cast<ANereyCharacter>(Player->GetPawn()) : nullptr;
		SkipPhotoIntro(Player);
		if (!Hero || !Hero->IsAwake())
		{
			return false;
		}
		enum EAct { None = 0, Power = 1, Torch = 2, Late = 4, Hint = 8, Code = 16, Moving = 32 };
		static const struct { const TCHAR* Name; FVector Place; double Yaw; int32 Act; } Shots[] =
		{
			{ TEXT("01_red"), FVector(-120.0, 0.0, -210.0), 0.0, None },
			{ TEXT("02_red_torch"), FVector(-120.0, 0.0, -210.0), 0.0, Torch },
			{ TEXT("03_power"), FVector(-120.0, 0.0, -210.0), 0.0, Power },
			{ TEXT("04_cabin"), FVector(872.0, 215.0, 90.0), 90.0, None },
			{ TEXT("05_canteen"), FVector(905.0, -200.0, 90.0), -90.0, None },
			{ TEXT("06_missile_torch"), FVector(-1000.0, -100.0, 90.0), 180.0, Torch },
			{ TEXT("07_moving_1"), FVector(905.0, -200.0, 90.0), -90.0, Moving },
			{ TEXT("08_moving_2"), FVector(905.0, -200.0, 90.0), -90.0, Moving },
			{ TEXT("09_hint"), FVector(872.0, 215.0, 90.0), 90.0, Hint },
			{ TEXT("10_code"), FVector(2340.0, 0.0, 90.0), -90.0, Code },
			{ TEXT("11_wall_radio"), FVector(2340.0, -70.0, 90.0), -90.0, None },
			{ TEXT("12_wall_bypass"), FVector(1250.0, 470.0, 90.0), 90.0, None },
			{ TEXT("13_wall_door"), FVector(985.0, 0.0, 90.0), 0.0, None },
			{ TEXT("14_wall_power"), FVector(-300.0, 160.0, -210.0), 90.0, None },
			{ TEXT("15_last_minutes"), FVector(905.0, -200.0, 90.0), -90.0, Late },
			{ TEXT("16_last_dark"), FVector(-1000.0, -100.0, 90.0), 180.0, None },
			{ TEXT("17_idle_1"), FVector(905.0, -200.0, 90.0), -90.0, None },
			{ TEXT("18_idle_2"), FVector(905.0, -200.0, 90.0), -90.0, None },
		};
		UWristWatchComponent* Watch = Hero->GetWatch();
		const double Now = FPlatformTime::Seconds();
		if (!bGraphics)
		{
			bGraphics = true;
			ApplyGraphicsParam(*Player);
			Test->TestTrue(TEXT("Моделът на ръката има всички кости за позите"), Watch->GetGlove() && Watch->GetGlove()->IsComplete());
		}
		if (Now < NextTime)
		{
			// Скоростта с вдигната ръка в столовата, след като картината се е успокоила.
			if (Index == 4 && bPlaced && NextTime - Now < 1.2)
			{
				FrameSum += FApp::GetDeltaTime();
				++FrameCount;
			}
			return false;
		}
		if (bPlaced)
		{
			if (!(Shots[Index].Act & Moving))
			{
				Test->TestTrue(FString(Shots[Index].Name) + TEXT(": текстът се побира на екрана"), Watch->GetScreenWidget() && Watch->GetScreenWidget()->DoesMessageFit());
				CheckWalls(*Hero, Shots[Index].Name);
			}
			FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir() / FString::Printf(TEXT("Screenshots/Watch/%s.png"), Shots[Index].Name), false, false);
			bPlaced = false;
			++Index;
			NextTime = Now + 0.15;
			return false;
		}
		if (Index >= UE_ARRAY_COUNT(Shots))
		{
			UE_LOG(LogNerey, Display, TEXT("Watch FPS: %.1f"), FrameCount / FMath::Max(FrameSum, 0.001));
			return true;
		}
		const int32 Act = Shots[Index].Act;
		if (Act & Power)
		{
			for (ANereyLamp* Lamp : TActorRange<ANereyLamp>(World))
			{
				Lamp->OnPuzzleResult(EPuzzleResult::Solved);
			}
		}
		if (Act & Torch && !Hero->HasFlashlight())
		{
			Hero->ReceiveItem(LoadObject<UItemDefinition>(nullptr, TEXT("/Game/Nerey/Items/DA_Flashlight.DA_Flashlight")));
		}
		if (Hero->HasFlashlight() && Hero->IsFlashlightOn() != ((Act & Torch) != 0))
		{
			Player->InputKey(FInputKeyEventArgs(GEngine->GameViewport->Viewport, FInputDeviceId::CreateFromInternalId(0), EKeys::F, IE_Pressed, 1.f, false, FPlatformTime::Cycles64()));
			bTorchKey = true;
			NextTime = Now + 0.1;
			return false;
		}
		if (bTorchKey)
		{
			Player->InputKey(FInputKeyEventArgs(GEngine->GameViewport->Viewport, FInputDeviceId::CreateFromInternalId(0), EKeys::F, IE_Released, 0.f, false, FPlatformTime::Cycles64()));
			bTorchKey = false;
		}
		if (Act & Late)
		{
			UCountdownSubsystem* Countdown = World->GetSubsystem<UCountdownSubsystem>();
			Countdown->AdvanceBy(Countdown->GetRemainingSeconds() - 547.0);
		}
		if (Act & Code)
		{
			Hero->RememberCode(TEXT("725"));
		}
		Hero->SetActorLocation(Shots[Index].Place, false, nullptr, ETeleportType::TeleportPhysics);
		Player->SetControlRotation(FRotator(0.0, Shots[Index].Yaw, 0.0));
		if (Act & Moving)
		{
			// Кадър от самото вдигане.
			if (Watch->GetRaise() > 0.f)
			{
				if (Watch->IsRaised())
				{
					Watch->Toggle();
				}
				return false;
			}
			Watch->Toggle();
			bPlaced = true;
			NextTime = Now + (Index % 2 ? 0.42 : 0.25);
			return false;
		}
		if (Act & Hint)
		{
			World->GetSubsystem<UCountdownSubsystem>()->AdvanceBy(425.0);
			for (int32 Press = 0; Press < 3; ++Press)
			{
				World->GetSubsystem<UHintSubsystem>()->Ask(true);
			}
			Watch->ShowHint();
		}
		else if (Watch->IsRaised())
		{
			// Без автоматичното сваляне: Toggle го спира.
			Watch->Toggle();
			Watch->Toggle();
		}
		else
		{
			Watch->Toggle();
		}
		bPlaced = true;
		NextTime = Now + 2.5;
		return false;
	}

private:
	/** От окото до всяко видимо място по ръката не бива да има нищо от нивото. */
	void CheckWalls(const ANereyCharacter& Hero, const TCHAR* Name) const
	{
		const FVector Eyes = Hero.GetCamera()->GetComponentLocation();
		const FTransform Arm = Hero.GetWatch()->GetComponentTransform();
		const FCollisionQueryParams Params(NAME_None, true, &Hero);
		for (const FVector& Point : { FVector(1.7, 17.0, 0.0), FVector(2.0, 16.0, 4.0), FVector(2.0, 12.0, -6.0), FVector(-1.0, 0.0, 3.0), FVector(3.0, 0.0, -3.5), FVector(0.0, -9.0, 4.0), FVector(3.0, -9.0, -5.0), FVector(4.0, -16.0, 3.0), FVector(6.0, 25.0, 0.0), FVector(3.0, 20.0, -6.0), FVector(5.0, 22.0, 5.0) })
		{
			FHitResult Hit;
			const bool bBlocked = Hero.GetWorld()->LineTraceSingleByChannel(Hit, Eyes, Arm.TransformPosition(Point), ECC_Visibility, Params);
			Test->TestFalse(FString::Printf(TEXT("%s: ръката не минава през %s"), Name, *GetNameSafe(Hit.GetActor())), bBlocked);
		}
	}

	FAutomationTestBase* Test;
	double NextTime = 0.0;
	int32 Index = 0;
	bool bPlaced = false;
	bool bTorchKey = false;
	bool bGraphics = false;
	double FrameSum = 0.0;
	int32 FrameCount = 0;
};

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchPhotoTest, "Nerey.Watch", EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)
bool FWatchPhotoTest::RunTest(const FString&)
{
	AutomationOpenMap(TEXT("/Game/Nerey/Maps/L_Electrical"), true);
	ADD_LATENT_AUTOMATION_COMMAND(FWatchPhotoCommand(this));
	return true;
}

/**
 * Снима телефона на бюрото и в ръката на различна светлина в Saved/Screenshots/Held и проверява,
 * че нито той, нито ръката минават през стени. Скоростта излиза в лога като „Held FPS“.
 */
class FHeldPhotoCommand : public IAutomationLatentCommand
{
public:
	explicit FHeldPhotoCommand(FAutomationTestBase* InTest) : Test(InTest) {}

	virtual bool Update() override
	{
		UWorld* World = GetPhotoWorld();
		ANereyPlayerController* Player = World ? Cast<ANereyPlayerController>(World->GetFirstPlayerController()) : nullptr;
		ANereyCharacter* Hero = Player ? Cast<ANereyCharacter>(Player->GetPawn()) : nullptr;
		SkipPhotoIntro(Player);
		if (!Hero || !Hero->IsAwake())
		{
			return false;
		}
		enum EAct { None = 0, Close = 1, Torch = 2, Desk = 4, Away = 8, Plan = 16 };
		static const struct { const TCHAR* Name; FVector Place; FRotator View; int32 Act; FVector2D Tilt; } Shots[] =
		{
			{ TEXT("01_desk"), FVector(2322.0, 45.0, 90.0), FRotator(-64.0, 90.0, 0.0), Desk, FVector2D::ZeroVector },
			{ TEXT("02_hand"), FVector(2322.0, 20.0, 90.0), FRotator(-8.0, 60.0, 0.0), None, FVector2D::ZeroVector },
			{ TEXT("03_close"), FVector(2322.0, 20.0, 90.0), FRotator(-8.0, 60.0, 0.0), Close, FVector2D::ZeroVector },
			{ TEXT("04_side"), FVector(2322.0, 20.0, 90.0), FRotator(-8.0, 60.0, 0.0), Close, FVector2D(-70.0, 10.0) },
			{ TEXT("05_other_side"), FVector(2322.0, 20.0, 90.0), FRotator(-8.0, 60.0, 0.0), Close, FVector2D(75.0, 0.0) },
			{ TEXT("06_back"), FVector(2322.0, 20.0, 90.0), FRotator(-8.0, 60.0, 0.0), Close, FVector2D(165.0, 0.0) },
			{ TEXT("07_dark_hand"), FVector(-1150.0, -80.0, 90.0), FRotator(0.0, 90.0, 0.0), None, FVector2D::ZeroVector },
			{ TEXT("08_dark_close"), FVector(-1150.0, -80.0, 90.0), FRotator(0.0, 90.0, 0.0), Close, FVector2D::ZeroVector },
			{ TEXT("09_torch_hand"), FVector(-1150.0, -80.0, 90.0), FRotator(0.0, 90.0, 0.0), Torch, FVector2D::ZeroVector },
			{ TEXT("10_torch_close"), FVector(-1150.0, -80.0, 90.0), FRotator(0.0, 90.0, 0.0), Torch | Close, FVector2D::ZeroVector },
			{ TEXT("11_wall_radio"), FVector(2340.0, -70.0, 90.0), FRotator(0.0, -90.0, 0.0), None, FVector2D::ZeroVector },
			{ TEXT("12_wall_radio_close"), FVector(2340.0, -70.0, 90.0), FRotator(0.0, -90.0, 0.0), Close, FVector2D::ZeroVector },
			{ TEXT("13_wall_bypass"), FVector(1250.0, 470.0, 90.0), FRotator(0.0, 90.0, 0.0), None, FVector2D::ZeroVector },
			{ TEXT("14_wall_bypass_back"), FVector(1250.0, 470.0, 90.0), FRotator(0.0, 90.0, 0.0), Close, FVector2D(165.0, 0.0) },
			{ TEXT("15_wall_door"), FVector(985.0, 0.0, 90.0), FRotator(0.0, 0.0, 0.0), None, FVector2D::ZeroVector },
			{ TEXT("16_lock"), FVector(-1585.0, -88.0, 90.0), FRotator(0.0, 180.0, 0.0), None, FVector2D::ZeroVector },
			{ TEXT("17_away"), FVector(2322.0, 20.0, 90.0), FRotator(-8.0, 60.0, 0.0), Away, FVector2D::ZeroVector },
			{ TEXT("18_plan"), FVector(2322.0, 20.0, 90.0), FRotator(-8.0, 60.0, 0.0), Plan, FVector2D::ZeroVector },
			{ TEXT("19_plan_close"), FVector(2322.0, 20.0, 90.0), FRotator(-8.0, 60.0, 0.0), Plan | Close, FVector2D::ZeroVector },
			{ TEXT("20_plan_side"), FVector(2322.0, 20.0, 90.0), FRotator(-8.0, 60.0, 0.0), Plan | Close, FVector2D(-60.0, 0.0) },
			{ TEXT("21_plan_away"), FVector(2322.0, 20.0, 90.0), FRotator(-8.0, 60.0, 0.0), Away, FVector2D::ZeroVector },
		};
		const auto Send = [Player](const FKey& Key, EInputEvent Event) { Player->InputKey(FInputKeyEventArgs(GEngine->GameViewport->Viewport, FInputDeviceId::CreateFromInternalId(0), Key, Event, Event == IE_Pressed ? 1.f : 0.f, false, FPlatformTime::Cycles64())); };
		const double Now = FPlatformTime::Seconds();
		if (Stage == 0)
		{
			ApplyGraphicsParam(*Player);
			Hero->GetWatch()->Toggle();
			for (ANereyLamp* Lamp : TActorRange<ANereyLamp>(World))
			{
				// Ракетният отсек остава тъмен: там е пробата на тъмно.
				if (!Lamp->IsEmergency() && (Lamp->GetActorLocation().X > -434.0 || Lamp->GetActorLocation().Z < 0.0))
				{
					Lamp->OnPuzzleResult(EPuzzleResult::Solved);
				}
				if (Lamp->IsEmergency() && Lamp->GetActorLocation().X < -464.0)
				{
					Lamp->OnPuzzleResult(EPuzzleResult::Solved);
				}
			}
			++Stage;
			NextTime = Now + 2.5;
			return false;
		}
		if (World->IsPaused())
		{
			// Някой е натиснал Esc на истинската клавиатура.
			Player->ResumeGame();
			NextTime = Now + 2.4;
			return false;
		}
		UHeldItemComponent* Held = Hero->GetHeldItem();
		if (Now < NextTime)
		{
			if (bPlaced && Shots[Index].Act & Close && Held->IsInspecting() && NextTime - Now < 1.4)
			{
				// Нагласява наклона през същата функция като мишката.
				Held->AddTilt(FVector2D((Held->GetTwist() - Shots[Index].Tilt.X) * 0.05, 0.0));
			}
			if (bPlaced && !(Shots[Index].Act & Desk) && NextTime - Now < 0.8)
			{
				FrameSum += FApp::GetDeltaTime();
				++FrameCount;
			}
			return false;
		}
		if (bPlaced)
		{
			const FString Name(Shots[Index].Name);
			if (!(Shots[Index].Act & (Desk | Away)))
			{
				Test->TestTrue(Name + TEXT(": телефонът е в ръката"), Held->GetRaise() >= 1.f);
				CheckWalls(*Hero, *Name);
			}
			if (Shots[Index].Act & Away)
			{
				Test->TestTrue(Name + TEXT(": ръката е прибрана"), Held->GetRaise() <= 0.f && !Held->GetItemPart()->IsVisible());
			}
			FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir() / FString::Printf(TEXT("Screenshots/Held/%s.png"), *Name), false, false);
			bPlaced = false;
			++Index;
			NextTime = Now + 0.15;
			return false;
		}
		if (Index >= UE_ARRAY_COUNT(Shots))
		{
			Send(EKeys::RightMouseButton, IE_Released);
			UE_LOG(LogNerey, Display, TEXT("Held FPS: %.1f"), FrameCount / FMath::Max(FrameSum, 0.001));
			return true;
		}
		const int32 Act = Shots[Index].Act;
		if (!(Act & Desk) && !(Act & Away) && !Held->IsHolding())
		{
			UItemDefinition* Phone = LoadObject<UItemDefinition>(nullptr, Act & Plan ? TEXT("/Game/Nerey/Items/DA_Plan_1.DA_Plan_1") : TEXT("/Game/Nerey/Items/DA_Phone.DA_Phone"));
			if (!Hero->GetInventory()->Contains(Phone))
			{
				Hero->ReceiveItem(Phone);
			}
			Held->Hold(Phone);
		}
		if (Act & Away)
		{
			Held->PutAway();
		}
		if (Act & Torch && !Hero->HasFlashlight())
		{
			Hero->ReceiveItem(LoadObject<UItemDefinition>(nullptr, TEXT("/Game/Nerey/Items/DA_Flashlight.DA_Flashlight")));
		}
		if (Hero->HasFlashlight() && Hero->IsFlashlightOn() != ((Act & Torch) != 0))
		{
			Send(EKeys::F, IE_Pressed);
			bTorchKey = true;
			NextTime = Now + 0.1;
			return false;
		}
		if (bTorchKey)
		{
			Send(EKeys::F, IE_Released);
			bTorchKey = false;
		}
		Send(EKeys::RightMouseButton, Act & Close ? IE_Pressed : IE_Released);
		Hero->SetActorLocation(Shots[Index].Place, false, nullptr, ETeleportType::TeleportPhysics);
		Player->SetControlRotation(Shots[Index].View);
		bPlaced = true;
		NextTime = Now + 2.4;
		return false;
	}

private:
	/** От окото до телефона, китката и предмишницата не бива да има нищо от нивото. */
	void CheckWalls(const ANereyCharacter& Hero, const TCHAR* Name) const
	{
		const UHeldItemComponent* Held = Hero.GetHeldItem();
		const FVector Eyes = Hero.GetCamera()->GetComponentLocation();
		const FTransform Item = Held->GetItemPart()->GetComponentTransform();
		const FBox Box = Held->GetItemPart()->GetStaticMesh()->GetBoundingBox();
		TArray<FVector> Points;
		for (int32 Corner = 0; Corner < 8; ++Corner)
		{
			Points.Add(FVector(Corner & 1 ? Box.Max.X : Box.Min.X, Corner & 2 ? Box.Max.Y : Box.Min.Y, Corner & 4 ? Box.Max.Z : Box.Min.Z));
		}
		// Кокалчетата зад телефона са най-далечната част на ръката.
		Points.Append({ FVector(-5.5, 1.0, 0.0), FVector(-5.5, -1.0, -3.0), FVector(-4.0, 3.5, -1.0), FVector(-4.0, -6.0, -6.0) });
		const FCollisionQueryParams Params(NAME_None, true, &Hero);
		for (const FVector& Point : Points)
		{
			FHitResult Hit;
			const bool bBlocked = Hero.GetWorld()->LineTraceSingleByChannel(Hit, Eyes, Item.TransformPosition(Point), ECC_Visibility, Params);
			Test->TestFalse(FString::Printf(TEXT("%s: телефонът и ръката не минават през %s"), Name, *GetNameSafe(Hit.GetActor())), bBlocked);
			// Нищо не бива да мине и през самата камера.
			Test->TestTrue(FString::Printf(TEXT("%s: има място пред камерата"), Name), FVector::DotProduct(Item.TransformPosition(Point) - Eyes, Hero.GetCamera()->GetForwardVector()) > 5.0);
		}
	}

	FAutomationTestBase* Test;
	double NextTime = 0.0;
	double FrameSum = 0.0;
	int32 FrameCount = 0;
	int32 Stage = 0;
	int32 Index = 0;
	bool bPlaced = false;
	bool bTorchKey = false;
};

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHeldPhotoTest, "Nerey.Held", EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)
bool FHeldPhotoTest::RunTest(const FString&)
{
	AutomationOpenMap(TEXT("/Game/Nerey/Maps/L_Electrical"), true);
	ADD_LATENT_AUTOMATION_COMMAND(FHeldPhotoCommand(this));
	return true;
}

/**
 * Върти камерата и снима поредни кадри. Така се вижда дали образът се къса или размазва в движение.
 * Снимките са в Saved/Screenshots/Turn. Накъсване от монитора (без VSync) не може да се снима.
 */
class FTurnCommand : public IAutomationLatentCommand
{
public:
	virtual bool Update() override
	{
		UWorld* World = GetPhotoWorld();
		APlayerController* Player = World ? World->GetFirstPlayerController() : nullptr;
		ANereyCharacter* Hero = Player ? Cast<ANereyCharacter>(Player->GetPawn()) : nullptr;
		SkipPhotoIntro(Player);
		if (!Hero || !Hero->IsAwake())
		{
			return false;
		}
		constexpr int32 FramesPerPlace = 60;
		const FVector Places[] = { FVector(-70.0, 0.0, -210.0), FVector(872.0, 215.0, 90.0) };
		if (Frame == 0)
		{
			GEngine->GameViewport->RemoveAllViewportWidgets();
			Hero->GetWatch()->Toggle();
		}
		const int32 Place = Frame / FramesPerPlace;
		if (Place >= UE_ARRAY_COUNT(Places))
		{
			return true;
		}
		const int32 Step = Frame % FramesPerPlace;
		if (Step == 0)
		{
			Hero->SetActorLocation(Places[Place], false, nullptr, ETeleportType::TeleportPhysics);
		}
		// Бързо завъртане с мишката: 3 градуса на кадър.
		Player->SetControlRotation(FRotator(0.0, Step * 3.0, 0.0));
		if (Step >= 50)
		{
			// -TurnTag=име: отделна папка, за да се сравняват настройки.
			FString Tag;
			FParse::Value(FCommandLine::Get(), TEXT("TurnTag="), Tag);
			FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir() / FString::Printf(TEXT("Screenshots/Turn%s/%d_%02d.png"), *Tag, Place, Step), false, false);
		}
		++Frame;
		return false;
	}

private:
	int32 Frame = 0;
};

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTurnTest, "Nerey.Turn", EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)
bool FTurnTest::RunTest(const FString&)
{
	AutomationOpenMap(TEXT("/Game/Nerey/Maps/L_Electrical"), true);
	ADD_LATENT_AUTOMATION_COMMAND(FTurnCommand());
	return true;
}

/** Снима всеки предмет за инвентара в Saved/Screenshots/Icons. После Tools/make_icons.py ги изрязва. */
class FIconCommand : public IAutomationLatentCommand
{
public:
	virtual bool Update() override
	{
		UWorld* World = GetPhotoWorld();
		APlayerController* Player = World ? World->GetFirstPlayerController() : nullptr;
		ANereyCharacter* Hero = Player ? Cast<ANereyCharacter>(Player->GetPawn()) : nullptr;
		SkipPhotoIntro(Player);
		if (!Hero || !Hero->IsAwake())
		{
			return false;
		}
		const double Now = FPlatformTime::Seconds();
		if (Now < NextTime)
		{
			return false;
		}
		const FVector Studio(0.0, 0.0, -5000.0);
		if (!Stand)
		{
			TArray<FAssetData> Assets;
			IAssetRegistry::GetChecked().GetAssetsByPath(TEXT("/Game/Nerey/Items"), Assets);
			for (const FAssetData& Asset : Assets)
			{
				Items.Add(Cast<UItemDefinition>(Asset.GetAsset()));
			}
			GEngine->GameViewport->RemoveAllViewportWidgets();
			Hero->GetWatch()->Toggle();
			Hero->GetCharacterMovement()->DisableMovement();
			Hero->SetActorLocation(Studio + FVector(90.0, 0.0, -77.0), false, nullptr, ETeleportType::TeleportPhysics);
			Player->SetControlRotation(FRotator(0.0, 180.0, 0.0));
			for (AActor* Actor : TActorRange<AActor>(World))
			{
				if (Actor->IsA<ANereyAtmosphere>() || Actor->IsA<APostProcessVolume>())
				{
					Actor->Destroy();
				}
			}
			Stand = World->SpawnActor<AStaticMeshActor>(Studio, FRotator::ZeroRotator);
			Stand->GetStaticMeshComponent()->SetMobility(EComponentMobility::Movable);
			const auto AddLight = [World, &Studio](const FVector& Place, float Power, const FLinearColor& Color)
			{
				APointLight* Light = World->SpawnActor<APointLight>(Studio + Place, FRotator::ZeroRotator);
				UPointLightComponent* Bulb = CastChecked<UPointLightComponent>(Light->GetLightComponent());
				Bulb->SetMobility(EComponentMobility::Movable);
				Bulb->SetIntensityUnits(ELightUnits::Candelas);
				Bulb->SetIntensity(Power);
				Bulb->SetLightColor(Color);
				Bulb->SetSourceRadius(18.f);
			};
			AddLight(FVector(70.0, 60.0, 70.0), 9.f, FLinearColor(1.f, 0.94f, 0.85f));
			AddLight(FVector(60.0, -80.0, 10.0), 3.5f, FLinearColor(0.7f, 0.82f, 1.f));
			AddLight(FVector(-60.0, 10.0, 60.0), 6.f, FLinearColor::White);
			// Постоянна яркост: иначе светъл предмет прегаря, след като е сниман тъмен.
			FPostProcessSettings& Look = Hero->GetCamera()->PostProcessSettings;
			Look.bOverride_AutoExposureMinBrightness = Look.bOverride_AutoExposureMaxBrightness = true;
			Look.AutoExposureMinBrightness = Look.AutoExposureMaxBrightness = 1.6f;
			Look.bOverride_BloomIntensity = true;
			Look.BloomIntensity = 0.f;
			// Голяма светеща плоскост зад камерата, за тъмния метал.
			AStaticMeshActor* Wall = World->SpawnActor<AStaticMeshActor>(Studio + FVector(260.0, 0.0, 40.0), FRotator::ZeroRotator);
			Wall->GetStaticMeshComponent()->SetMobility(EComponentMobility::Movable);
			Wall->GetStaticMeshComponent()->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube")));
			Wall->GetStaticMeshComponent()->SetMaterial(0, LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Nerey/Materials/MI_WarmGlow.MI_WarmGlow")));
			Wall->SetActorScale3D(FVector(0.05, 3.0, 2.4));
			// Светещи плоскости зад камерата: металът има какво да отразява.
			for (const double Side : { -1.0, 1.0 })
			{
				AStaticMeshActor* Panel = World->SpawnActor<AStaticMeshActor>(Studio + FVector(170.0, Side * 130.0, 60.0), FRotator(0.0, Side * 35.0, 0.0));
				Panel->GetStaticMeshComponent()->SetMobility(EComponentMobility::Movable);
				Panel->GetStaticMeshComponent()->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube")));
				Panel->GetStaticMeshComponent()->SetMaterial(0, LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Nerey/Materials/MI_WarmGlow.MI_WarmGlow")));
				Panel->SetActorScale3D(FVector(0.05, 1.6, 2.4));
			}
			NextTime = Now + 2.0;
			return false;
		}
		if (bPlaced)
		{
			FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir() / TEXT("Screenshots/Icons") / GetNameSafe(Items[Index]) + TEXT(".png"), false, false);
			bPlaced = false;
			++Index;
			NextTime = Now + 0.15;
			return false;
		}
		if (Index >= Items.Num())
		{
			return true;
		}
		const UItemDefinition* Item = Items[Index];
		UStaticMeshComponent* Mesh = Stand->GetStaticMeshComponent();
		Mesh->SetStaticMesh(Item->Mesh);
		Mesh->EmptyOverrideMaterials();
		for (int32 Slot = 0; Item->Material && Slot < Mesh->GetNumMaterials(); ++Slot)
		{
			Mesh->SetMaterial(Slot, Item->Material);
		}
		// Всички предмети са еднакво големи на картинката.
		const FQuat Turn = Item->IconRotation.Quaternion();
		const FBox Bounds = Item->Mesh->GetBoundingBox();
		const FBox Turned = Bounds.TransformBy(FTransform(Turn));
		const double Scale = 47.0 / FMath::Max(Turned.GetSize().Y, Turned.GetSize().Z);
		Stand->SetActorTransform(FTransform(Turn, Studio - Turned.GetCenter() * Scale, FVector(Scale)));
		bPlaced = true;
		NextTime = Now + 0.7;
		return false;
	}

private:
	TArray<UItemDefinition*> Items;
	AStaticMeshActor* Stand = nullptr;
	double NextTime = 0.0;
	int32 Index = 0;
	bool bPlaced = false;
};

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FIconTest, "Nerey.Icons", EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)
bool FIconTest::RunTest(const FString&)
{
	AutomationOpenMap(TEXT("/Game/Nerey/Maps/L_Electrical"), true);
	ADD_LATENT_AUTOMATION_COMMAND(FIconCommand());
	return true;
}

/**
 * Отваря всички шкафове наведнъж и ги снима. Проверява, че всеки предмет се вижда и може да се вземе, а затворен не може.
 * Снимките са в Saved/Screenshots/Cabinets.
 */
class FCabinetCommand : public IAutomationLatentCommand
{
public:
	explicit FCabinetCommand(FAutomationTestBase* InTest) : Test(InTest) {}

	virtual bool Update() override
	{
		UWorld* World = GetPhotoWorld();
		APlayerController* Player = World ? World->GetFirstPlayerController() : nullptr;
		ANereyCharacter* Hero = Player ? Cast<ANereyCharacter>(Player->GetPawn()) : nullptr;
		SkipPhotoIntro(Player);
		if (!Hero || !Hero->IsAwake())
		{
			return false;
		}
		const double Now = FPlatformTime::Seconds();
		if (Now < NextTime)
		{
			return false;
		}
		if (Stage == 0)
		{
			GEngine->GameViewport->RemoveAllViewportWidgets();
			Hero->GetWatch()->Toggle();
			Hero->GetCharacterMovement()->DisableMovement();
			for (AFusePanel* Panel : TActorRange<AFusePanel>(World))
			{
				int32 Slot = 0;
				for (const TCHAR* Amps : { TEXT("20"), TEXT("35"), TEXT("45") })
				{
					Panel->InsertFuse(Slot++, LoadObject<UItemDefinition>(nullptr, *FString::Printf(TEXT("/Game/Nerey/Items/DA_Fuse_%s.DA_Fuse_%s"), Amps, Amps)));
				}
				Panel->PullLever();
			}
			++Stage;
			NextTime = Now + 11.0;
			return false;
		}
		if (Stage == 1)
		{
			UnlockLockers(World);
			for (AHingedDoor* Door : TActorRange<AHingedDoor>(World))
			{
				if (!Door->IsLocked())
				{
					Hidden.Add(Door, Door->GetLeaf()->Bounds.Origin);
					if (!Door->IsOpen())
					{
						Door->Interact(*Hero, nullptr);
					}
				}
			}
			++Stage;
			// Вратата към радиорубката е тежка и се отваря за 2.8 секунди.
			NextTime = Now + 3.4;
			return false;
		}
		if (Stage == 2)
		{
			int32 Moved = 0;
			for (const TPair<AHingedDoor*, FVector>& Entry : Hidden)
			{
				Test->TestTrue(GetNameSafe(Entry.Key) + TEXT(" е отворен"), Entry.Key->IsFullyOpen());
				Moved += FVector::Dist(Entry.Key->GetLeaf()->Bounds.Origin, Entry.Value) > 5.0 ? 1 : 0;
			}
			UE_LOG(LogTemp, Display, TEXT("Cabinets: %d doors, %d moved"), Hidden.Num(), Moved);
			CheckReach(*World, *Hero);
			++Stage;
		}
		static const FPhotoView Views[] =
		{
			{ TEXT("1_control"), FVector(100.0, 80.0, -210.0), FVector(109.0, 180.0, -260.0) },
			{ TEXT("2_crate"), FVector(170.0, -75.0, -210.0), FVector(192.0, -152.0, -260.0) },
			{ TEXT("3_galley"), FVector(900.0, -290.0, 90.0), FVector(985.0, -335.0, 45.0) },
			{ TEXT("4_desk"), FVector(885.0, 225.0, 90.0), FVector(935.0, 306.0, 45.0) },
			{ TEXT("5_safe_low"), FVector(870.0, 210.0, 90.0), FVector(866.0, 310.0, 40.0) },
			{ TEXT("6_wardrobe"), FVector(880.0, 235.0, 90.0), FVector(970.0, 135.0, 90.0) },
			{ TEXT("7_bunk"), FVector(880.0, 180.0, 90.0), FVector(790.0, 262.0, 60.0) },
			{ TEXT("8_lockers"), FVector(885.0, 200.0, 90.0), FVector(755.0, 235.0, 190.0) },
			{ TEXT("9_rail"), FVector(885.0, 230.0, 90.0), FVector(799.0, 225.0, 165.0) },
			{ TEXT("b_crate_front"), FVector(100.0, -120.0, -210.0), FVector(192.0, -150.0, -255.0) },
			{ TEXT("c_bunk_corner"), FVector(885.0, 205.0, 90.0), FVector(835.0, 290.0, 40.0) },
			{ TEXT("d_exit"), FVector(140.0, 30.0, -210.0), FVector(340.0, -20.0, -200.0) },
			{ TEXT("e_wardrobe"), FVector(905.0, 240.0, 90.0), FVector(965.0, 140.0, 95.0) },
			{ TEXT("f_canteen_in"), FVector(865.0, -125.0, 90.0), FVector(880.0, -300.0, 70.0) },
			{ TEXT("g_lockers"), FVector(-600.0, -350.0, 90.0), FVector(-480.0, -350.0, 90.0) },
			{ TEXT("a_books"), FVector(866.0, 240.0, 90.0), FVector(860.0, 320.0, 178.0) },
		};
		if (bPlaced)
		{
			FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir() / FString::Printf(TEXT("Screenshots/Cabinets/%s.png"), Views[Index].Name), false, false);
			bPlaced = false;
			++Index;
			NextTime = Now + 0.15;
			return false;
		}
		if (Index >= UE_ARRAY_COUNT(Views))
		{
			return true;
		}
		Hero->SetActorLocation(Views[Index].Place, false, nullptr, ETeleportType::TeleportPhysics);
		Player->SetControlRotation((Views[Index].Target - Views[Index].Place - FVector(0.0, 0.0, 77.0)).Rotation());
		bPlaced = true;
		NextTime = Now + 1.0;
		return false;
	}

private:
	/** За всеки предмет търси място на пода, откъдето ръката го стига. */
	void CheckReach(UWorld& World, ANereyCharacter& Hero)
	{
		for (AItemPickup* Pickup : TActorRange<AItemPickup>(&World))
		{
			const FVector Item = Pickup->GetActorLocation();
			// Играчът може да затвори другите врати и чекмеджета, затова те не се броят.
			TArray<AActor*> OtherDoors;
			for (AHingedDoor* Door : TActorRange<AHingedDoor>(&World))
			{
				if (Door != Pickup->GetAttachParentActor())
				{
					OtherDoors.Add(Door);
				}
			}
			// Нещата в сейфа ги проверява минаването на играта.
			if (FVector::Dist(Item, FVector(866.0, 311.0, 95.0)) < 30.0)
			{
				continue;
			}
			// Подът на палубата, на която е предметът.
			const double Floor = Item.Z < -20.0 ? -300.0 : Item.Z > 540.0 ? 532.0 : Item.Z > 300.0 ? 300.0 : 0.0;
			bool bReached = false;
			for (double X = Item.X - 150.0; X <= Item.X + 150.0 && !bReached; X += 12.0)
			{
				for (double Y = Item.Y - 150.0; Y <= Item.Y + 150.0 && !bReached; Y += 12.0)
				{
					FCollisionQueryParams Params(NAME_None, false, &Hero);
					Params.AddIgnoredActors(OtherDoors);
					if (World.OverlapBlockingTestByChannel(FVector(X, Y, Floor + 92.0), FQuat::Identity, ECC_Pawn, FCollisionShape::MakeCapsule(28.f, 86.f), Params))
					{
						continue;
					}
					const FVector Eyes(X, Y, Floor + 167.0);
					FHitResult Hit;
					const FVector End = Eyes + (Item - Eyes).GetSafeNormal() * 190.0;
					bReached = FVector::Dist(Eyes, Item) < 188.0 && World.LineTraceSingleByChannel(Hit, Eyes, End, ECC_Visibility, Params) && Hit.GetActor() == Pickup;
				}
			}
			Test->TestTrue(FString::Printf(TEXT("%s се стига с ръка"), *GetNameSafe(Pickup->GetItem())), bReached);
		}
	}

	FAutomationTestBase* Test;
	TMap<AHingedDoor*, FVector> Hidden;
	double NextTime = 0.0;
	int32 Stage = 0;
	int32 Index = 0;
	bool bPlaced = false;
};

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCabinetTest, "Nerey.Cabinets", EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)
bool FCabinetTest::RunTest(const FString&)
{
	AutomationOpenMap(TEXT("/Game/Nerey/Maps/L_Electrical"), true);
	ADD_LATENT_AUTOMATION_COMMAND(FCabinetCommand(this));
	return true;
}

#endif
