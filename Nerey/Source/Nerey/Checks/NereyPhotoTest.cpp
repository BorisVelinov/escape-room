#if WITH_DEV_AUTOMATION_TESTS

#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Inventory/ItemDefinition.h"
#include "Misc/AutomationTest.h"
#include "Misc/Paths.h"
#include "Player/NereyCharacter.h"
#include "Player/WristWatchComponent.h"
#include "Puzzles/FusePanel.h"
#include "Tests/AutomationCommon.h"
#include "UnrealClient.h"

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
		{ TEXT("1_door"), FVector(90.0, -10.0, 90.0), FVector(700.0, 20.0, 115.0) },
		{ TEXT("2_back"), FVector(590.0, 40.0, 90.0), FVector(0.0, -30.0, 110.0) },
		{ TEXT("3_bench"), FVector(330.0, -30.0, 90.0), FVector(255.0, -200.0, 95.0) },
		{ TEXT("4_panel"), FVector(470.0, 30.0, 90.0), FVector(480.0, 200.0, 130.0) },
		{ TEXT("5_box"), FVector(560.0, 60.0, 90.0), FVector(640.0, 200.0, 120.0) },
		{ TEXT("6_valve"), FVector(560.0, -60.0, 90.0), FVector(470.0, -200.0, 110.0) },
		{ TEXT("7_hall"), FVector(735.0, 40.0, 90.0), FVector(1020.0, 0.0, 115.0) },
		{ TEXT("8_canteen"), FVector(865.0, -130.0, 90.0), FVector(880.0, -430.0, 110.0) },
		{ TEXT("9_canteen_back"), FVector(900.0, -390.0, 90.0), FVector(900.0, -100.0, 110.0) },
		{ TEXT("a_cabin"), FVector(850.0, 145.0, 90.0), FVector(905.0, 330.0, 105.0) },
		{ TEXT("b_cabin_side"), FVector(830.0, 240.0, 90.0), FVector(1008.0, 190.0, 120.0) },
		{ TEXT("c_bunk"), FVector(885.0, 175.0, 90.0), FVector(745.0, 270.0, 95.0) },
		{ TEXT("d_table"), FVector(905.0, -250.0, 90.0), FVector(790.0, -310.0, 75.0) },
		{ TEXT("e_galley"), FVector(890.0, -290.0, 90.0), FVector(1000.0, -340.0, 110.0) },
		{ TEXT("f_desk"), FVector(880.0, 215.0, 90.0), FVector(985.0, 262.0, 85.0) },
	};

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
			GEngine->GameViewport->RemoveAllViewportWidgets();
			Hero->GetCharacterMovement()->DisableMovement();
			Hero->GetWatch()->Toggle();
			Index = 0;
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
	}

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

#endif
