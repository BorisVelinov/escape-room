#if WITH_DEV_AUTOMATION_TESTS

#include "AudioMixerBlueprintLibrary.h"
#include "Camera/CameraComponent.h"
#include "Blueprint/WidgetBlueprintLibrary.h"
#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/Button.h"
#include "Blueprint/WidgetTree.h"
#include "Checks/GraphicsParam.h"
#include "Checks/MorseListener.h"
#include "Components/TextBlock.h"
#include "Components/ScrollBox.h"
#include "Components/Slider.h"
#include "Core/CountdownSubsystem.h"
#include "Core/HintSubsystem.h"
#include "Core/HullSubsystem.h"
#include "Core/NereyGameMode.h"
#include "Core/NereyUserSettings.h"
#include "Core/SaveSubsystem.h"
#include "Core/StorySubsystem.h"
#include "Effects/SparkSource.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Framework/Application/SlateApplication.h"
#include "HAL/FileManager.h"
#include "Interaction/InteractionComponent.h"
#include "Inventory/InventoryComponent.h"
#include "Inventory/ItemDefinition.h"
#include "Inventory/ItemPickup.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/AutomationTest.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "Nerey.h"
#include "Player/HeldItemComponent.h"
#include "Player/NereyCharacter.h"
#include "Player/NereyPlayerController.h"
#include "Player/WristWatchComponent.h"
#include "Puzzles/BallastConsole.h"
#include "Puzzles/CerberusTerminal.h"
#include "Puzzles/CodeSafe.h"
#include "Puzzles/EscapeCapsule.h"
#include "Puzzles/FusePanel.h"
#include "Puzzles/HelmConsole.h"
#include "Puzzles/MissileConsole.h"
#include "Puzzles/PlanTable.h"
#include "Puzzles/ReactorConsole.h"
#include "Puzzles/ReactorLock.h"
#include "Puzzles/SteamValves.h"
#include "Puzzles/TapeRecorder.h"
#include "Puzzles/TowerHatch.h"
#include "Tests/AutomationCommon.h"
#include "UI/DocumentWidget.h"
#include "UI/EndingWidget.h"
#include "UI/HUDWidget.h"
#include "UI/IntroWidget.h"
#include "UI/InventoryWidget.h"
#include "UI/MenuWidget.h"
#include "UI/ScreenWidget.h"
#include "UnrealClient.h"
#include "World/AlarmSpeaker.h"
#include "World/CameraScreen.h"
#include "World/HingedDoor.h"
#include "World/Ladder.h"
#include "World/LooseItem.h"
#include "World/MissileHall.h"
#include "World/NereyAtmosphere.h"
#include "World/NereyLamp.h"
#include "World/RadioStation.h"
#include "World/ReadableSign.h"
#include "World/SteamLeak.h"

/**
 * Минава прототипа от начало до край с истински клавиши и прави снимки в Saved/Screenshots/Playthrough.
 * Пуска се само в играта (-game), не в редактора. Виж docs/SETUP.md.
 */
namespace
{
	/** Точка в електроотсека. Там координатите са от Tools/models/room.py, а отсекът е преместен на долната палуба (ELECTRICAL). */
	FVector Electrical(double X, double Y, double Z)
	{
		return FVector(X - 420.0, Y, Z - 300.0);
	}

	UWorld* GetGameWorld()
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

	ANereyPlayerController* GetPlayer()
	{
		UWorld* World = GetGameWorld();
		return World ? Cast<ANereyPlayerController>(World->GetFirstPlayerController()) : nullptr;
	}

	ANereyCharacter* GetHero()
	{
		ANereyPlayerController* Player = GetPlayer();
		return Player ? Cast<ANereyCharacter>(Player->GetPawn()) : nullptr;
	}

	EGamePhase GetPhase()
	{
		return GetGameWorld()->GetAuthGameMode<ANereyGameMode>()->GetPhase();
	}

	UCountdownSubsystem* GetCountdown()
	{
		return GetGameWorld()->GetSubsystem<UCountdownSubsystem>();
	}

	template <typename T>
	T* FindActor(TFunctionRef<bool(T&)> Filter)
	{
		for (T* Actor : TActorRange<T>(GetGameWorld()))
		{
			if (Filter(*Actor))
			{
				return Actor;
			}
		}
		return nullptr;
	}

	AFusePanel* GetPanel()
	{
		return FindActor<AFusePanel>([](AFusePanel&) { return true; });
	}

	ACodeSafe* GetSafe()
	{
		return FindActor<ACodeSafe>([](ACodeSafe&) { return true; });
	}

	AHingedDoor* GetSteamDoor()
	{
		return FindActor<AHingedDoor>([](AHingedDoor& D) { return GetNameSafe(D.GetRequiredItem()) == TEXT("DA_AccessCard"); });
	}

	ASteamValves* GetValves()
	{
		return FindActor<ASteamValves>([](ASteamValves&) { return true; });
	}

	ASteamLeak* GetLeak()
	{
		return FindActor<ASteamLeak>([](ASteamLeak&) { return true; });
	}

	AHingedDoor* GetRadioDoor()
	{
		return FindActor<AHingedDoor>([](AHingedDoor& D) { return FMath::IsNearlyEqual(D.GetActorLocation().X, 2109.0, 20.0) && D.GetActorLocation().Z < 100.0; });
	}

	/** Вратата от радиорубката към тамбура и обходния проход. */
	AHingedDoor* GetBypassDoor()
	{
		return FindActor<AHingedDoor>([](AHingedDoor& D) { return FMath::IsNearlyEqual(D.GetActorLocation().X, 2433.0, 20.0) && D.GetActorLocation().Z < 100.0; });
	}

	AHingedDoor* GetMissileDoor()
	{
		return FindActor<AHingedDoor>([](AHingedDoor& D) { return FMath::IsNearlyEqual(D.GetActorLocation().X, -457.0, 10.0) && D.GetActorLocation().Z > -50.0; });
	}

	AHingedDoor* GetGrilleDoor()
	{
		return FindActor<AHingedDoor>([](AHingedDoor& D) { return FMath::IsNearlyEqual(D.GetActorLocation().X, -1045.0, 10.0); });
	}

	AHingedDoor* GetReactorDoor()
	{
		return FindActor<AHingedDoor>([](AHingedDoor& D) { return FMath::IsNearlyEqual(D.GetActorLocation().X, -1683.0, 10.0); });
	}

	AReactorLock* GetLock()
	{
		return FindActor<AReactorLock>([](AReactorLock&) { return true; });
	}

	AReactorConsole* GetReactor()
	{
		return FindActor<AReactorConsole>([](AReactorConsole&) { return true; });
	}

	AMissileConsole* GetLaunch()
	{
		return FindActor<AMissileConsole>([](AMissileConsole&) { return true; });
	}

	AHingedDoor* GetLocker(int32 Number)
	{
		return FindActor<AHingedDoor>([Number](AHingedDoor& D) { return FMath::IsNearlyEqual(D.GetActorLocation().X, -509.6, 3.0) && FMath::IsNearlyEqual(D.GetActorLocation().Y, -488.5 + 40.0 * (Number - 1), 3.0); });
	}

	AHingedDoor* GetBallastHatch()
	{
		return FindActor<AHingedDoor>([](AHingedDoor& D) { return FMath::IsNearlyEqual(D.GetActorLocation().X, -1423.0, 5.0) && FMath::IsNearlyEqual(D.GetActorLocation().Y, -400.0, 5.0); });
	}

	ABallastConsole* GetBallast()
	{
		return FindActor<ABallastConsole>([](ABallastConsole&) { return true; });
	}

	AOuterSea* GetSea()
	{
		return GetBallast()->GetScreen()->GetSea();
	}

	/** Стълбата към баласта е в ракетния отсек, а към мостика в тамбура. */
	ALadder* GetLadder(bool bBridge)
	{
		return FindActor<ALadder>([bBridge](ALadder& L) { return (L.GetActorLocation().X > 0.0) == bBridge && L.GetActorLocation().Z < 100.0; });
	}

	ALadder* GetCapsuleLadder()
	{
		return FindActor<ALadder>([](ALadder& L) { return L.GetActorLocation().Z > 100.0; });
	}

	AHingedDoor* GetCapsuleHatch()
	{
		return FindActor<AHingedDoor>([](AHingedDoor& D) { return D.GetOpensAfterPuzzle() == 8; });
	}

	AEscapeCapsule* GetCapsule()
	{
		return FindActor<AEscapeCapsule>([](AEscapeCapsule&) { return true; });
	}

	APlanTable* GetPlan()
	{
		return FindActor<APlanTable>([](APlanTable&) { return true; });
	}

	ATowerHatch* GetTowerHatch(int32 Number)
	{
		return FindActor<ATowerHatch>([Number](ATowerHatch& H) { return H.GetNumber() == Number; });
	}

	AHelmConsole* GetHelm()
	{
		return FindActor<AHelmConsole>([](AHelmConsole&) { return true; });
	}

	AHingedDoor* GetBridgeHatch()
	{
		return FindActor<AHingedDoor>([](AHingedDoor& D) { return D.GetOpensAfterPuzzle() == 7; });
	}

	/** Средното чекмедже на бюрото в радиорубката. */
	AHingedDoor* GetTapeDrawer()
	{
		return FindActor<AHingedDoor>([](AHingedDoor& D) { return D.GetActorLocation().X > 2150.0 && FMath::IsNearlyEqual(D.GetActorLocation().Z, 41.0, 5.0); });
	}

	ATapeRecorder* GetRecorder()
	{
		return FindActor<ATapeRecorder>([](ATapeRecorder&) { return true; });
	}

	ACerberusTerminal* GetTerminal()
	{
		return FindActor<ACerberusTerminal>([](ACerberusTerminal&) { return true; });
	}

	ARadioStation* GetRadio()
	{
		return FindActor<ARadioStation>([](ARadioStation&) { return true; });
	}

	/** Чете кода от знаците, както играчът: по таблицата на стената. */
	FString ReadMorse(const FString& Signs)
	{
		const AReadableSign* Table = FindActor<AReadableSign>([](AReadableSign& S) { return S.GetText().ToString().Contains(TEXT("· · · · ·")); });
		TArray<FString> Lines, Groups;
		(Table ? Table->GetText().ToString() : FString()).ParseIntoArrayLines(Lines);
		Signs.ParseIntoArray(Groups, TEXT("/"));
		FString Code;
		for (const FString& Group : Groups)
		{
			const FString* Line = Lines.FindByPredicate([&](const FString& L) { return L.Mid(1).TrimStartAndEnd() == Group; });
			Code += Line ? Line->Left(1) : TEXT("?");
		}
		return Code;
	}

	/** Коя част от играта минава тестът. */
	enum class ERoute : uint8 { Whole, SteamOnly, RadioOnly, BypassOnly, ReactorOnly, MissileOnly, BallastOnly, BridgeOnly, BridgeViews, VoyageOnly, CamerasOnly, CapsuleOnly, CapsuleViews, EndingsOnly, IntroOnly, SystemsOnly };

	bool HasItem(const TCHAR* AssetName)
	{
		return GetHero()->GetInventory()->GetItems().ContainsByPredicate([&](const UItemDefinition* Item) { return GetNameSafe(Item) == AssetName; });
	}

	void SendKey(const FKey& Key, EInputEvent Event, float Amount = 1.f)
	{
		if (ANereyPlayerController* Player = GetPlayer())
		{
			Player->InputKey(FInputKeyEventArgs(GEngine->GameViewport->Viewport, FInputDeviceId::CreateFromInternalId(0),
				Key, Event, Amount, false, FPlatformTime::Cycles64()));
		}
	}

	void AimAt(const FVector& Target)
	{
		const FVector Eyes = GetHero()->GetCamera()->GetComponentLocation();
		// При наклонен корпус погледът е завъртян спрямо отвеса, както при истински играч.
		const FQuat Turn = GetGameWorld()->GetSubsystem<UHullSubsystem>()->GetViewTurn();
		GetPlayer()->SetControlRotation(Turn.UnrotateVector(Target - Eyes).Rotation());
	}

	void Shot(const TCHAR* Name)
	{
		FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir() / TEXT("Screenshots/Playthrough") / Name + TEXT(".png"), true, false);
	}

	/** Една стъпка. Връща true, когато е готова. Time са секундите от началото ѝ. */
	struct FStep
	{
		FString Name;
		TFunction<bool(double Time)> Run;
		double Timeout = 25.0;
	};
}

class FPlaythroughCommand : public IAutomationLatentCommand
{
public:
	FPlaythroughCommand(FAutomationTestBase* InTest, ERoute Route) : Test(InTest)
	{
		switch (Route)
		{
		case ERoute::SteamOnly: BuildSteamSteps(); break;
		case ERoute::RadioOnly: BuildRadioSteps(); break;
		case ERoute::BypassOnly: BuildBypassSteps(); break;
		case ERoute::ReactorOnly: BuildReactorSteps(); break;
		case ERoute::MissileOnly: BuildMissileSteps(); break;
		case ERoute::BallastOnly: BuildBallastSteps(); break;
		case ERoute::BridgeOnly: BuildBridgeSteps(); break;
		case ERoute::BridgeViews: BuildBridgeViewSteps(); break;
		case ERoute::VoyageOnly: BuildVoyageSteps(); break;
		case ERoute::CamerasOnly: BuildCamerasSteps(); break;
		case ERoute::CapsuleOnly: BuildCapsuleSteps(); break;
		case ERoute::CapsuleViews: BuildCapsuleViewSteps(); break;
		case ERoute::EndingsOnly: BuildEndingSteps(); break;
		case ERoute::IntroOnly: BuildIntroSteps(); break;
		case ERoute::SystemsOnly: BuildSystemsSteps(); break;
		default: BuildSteps(); break;
		}
	}

	virtual bool Update() override
	{
		if (!Steps.IsValidIndex(Current))
		{
			ReportFrameTime(TEXT("Playthrough"), FrameTimes);
			ReportFrameTime(TEXT("Steam corridor"), SteamTimes);
			ReportFrameTime(TEXT("Radio room"), RadioTimes);
			ReportFrameTime(TEXT("Bypass and missile room"), BypassTimes);
			ReportFrameTime(TEXT("Reactor"), ReactorTimes);
			ReportFrameTime(TEXT("Missile console"), MissileTimes);
			ReportFrameTime(TEXT("Ballast with cameras"), BallastTimes);
			ReportFrameTime(TEXT("Bridge with cameras"), BridgeTimes);
			ReportFrameTime(TEXT("Capsule launch"), EscapeTimes);
			return true;
		}
		const double Now = FPlatformTime::Seconds();
		if (StepStart < 0.0)
		{
			StepStart = Now;
			UE_LOG(LogNerey, Display, TEXT("Playthrough: %s"), *Steps[Current].Name);
		}
		if (bBypassPart)
		{
			BypassTimes.Add(FApp::GetDeltaTime());
		}
		if (bMissilePart)
		{
			MissileTimes.Add(FApp::GetDeltaTime());
		}
		if (bBallastPart)
		{
			BallastTimes.Add(FApp::GetDeltaTime());
		}
		if (bBridgePart)
		{
			BridgeTimes.Add(FApp::GetDeltaTime());
		}
		if (GetGameWorld() && GetCapsule() && GetCapsule()->IsLaunched())
		{
			EscapeTimes.Add(FApp::GetDeltaTime());
		}
		if (bReactorPart)
		{
			ReactorTimes.Add(FApp::GetDeltaTime());
		}
		if (bMeasure)
		{
			FrameTimes.Add(FApp::GetDeltaTime());
			if (bSteamPart)
			{
				SteamTimes.Add(FApp::GetDeltaTime());
			}
			if (bRadioPart)
			{
				RadioTimes.Add(FApp::GetDeltaTime());
			}
		}
		FStep& Step = Steps[Current];
		if (Step.Run(Now - StepStart))
		{
			++Current;
			StepStart = -1.0;
		}
		else if (Now - StepStart > Step.Timeout)
		{
			Test->AddError(FString::Printf(TEXT("Стъпката не завърши: %s"), *Step.Name));
			Shot(TEXT("99_failed"));
			Current = Steps.Num();
		}
		return false;
	}

private:
	void Add(const FString& Name, TFunction<bool(double)> Run, double Timeout = 25.0)
	{
		Steps.Add({ Name, MoveTemp(Run), Timeout });
	}

	void Do(const FString& Name, TFunction<void()> Action)
	{
		Add(Name, [Action = MoveTemp(Action)](double) { Action(); return true; });
	}

	void Wait(double Seconds)
	{
		Add(FString::Printf(TEXT("чакане %.1f"), Seconds), [Seconds](double Time) { return Time >= Seconds; });
	}

	void TakeShot(const TCHAR* Name)
	{
		Do(FString(TEXT("снимка ")) + Name, [Name] { Shot(Name); });
		Wait(0.2);
	}

	void Tap(const FKey& Key)
	{
		Do(TEXT("клавиш ") + Key.ToString(), [Key] { SendKey(Key, IE_Pressed); });
		Wait(0.08);
		Do(TEXT("пусни ") + Key.ToString(), [Key] { SendKey(Key, IE_Released); });
		Wait(0.08);
	}

	/** Ходи с W към точката, докато стигне или опре в нещо. */
	void WalkTo(const FString& Name, TFunction<FVector()> GetTarget, float StopDistance)
	{
		Add(TEXT("ходене до ") + Name, [this, GetTarget, StopDistance](double Time)
		{
			const FVector Target = GetTarget();
			AimAt(FVector(Target.X, Target.Y, GetHero()->GetCamera()->GetComponentLocation().Z));
			if (Time < 0.1)
			{
				SendKey(EKeys::W, IE_Pressed);
				StuckSince = -1.0;
				return false;
			}
			const bool bMoving = GetHero()->GetVelocity().Size2D() > 8.0;
			StuckSince = bMoving || Time < 0.4 ? -1.0 : (StuckSince < 0.0 ? Time : StuckSince);
			const bool bArrived = FVector::Dist2D(GetHero()->GetActorLocation(), Target) <= StopDistance;
			if (bArrived || (StuckSince >= 0.0 && Time - StuckSince > 0.3))
			{
				SendKey(EKeys::W, IE_Released);
				if (!bArrived)
				{
					// Опрял е в нещо. Понякога е нарочно (врата), иначе логът казва в какво.
					const FVector Place = GetHero()->GetActorLocation();
					FHitResult Hit;
					FCollisionQueryParams Params(NAME_None, false, GetHero());
					GetGameWorld()->SweepSingleByChannel(Hit, Place + FVector(0.0, 0.0, 4.0), Place + (Target - Place).GetSafeNormal2D() * 30.0 + FVector(0.0, 0.0, 4.0), FQuat::Identity,
						ECC_Pawn, FCollisionShape::MakeCapsule(28.f, 86.f), Params);
					UE_LOG(LogNerey, Display, TEXT("Playthrough: stopped at %s by %s %s at %s"), *Place.ToCompactString(), *GetNameSafe(Hit.GetActor()),
						*GetNameSafe(Hit.GetComponent()), *Hit.ImpactPoint.ToCompactString());
				}
				return true;
			}
			return false;
		});
	}

	/** Гледа към точката и иска под мерника да има точно тази част. */
	void Use(const FString& Name, TFunction<FVector()> GetTarget, TFunction<bool(UPrimitiveComponent*)> IsRight)
	{
		Do(TEXT("поглед към ") + Name, [GetTarget] { AimAt(GetTarget()); });
		Wait(0.25);
		Do(TEXT("проверка ") + Name, [this, Name, IsRight]
		{
			UPrimitiveComponent* Part = GetHero()->GetInteraction()->GetFocusedPart();
			Test->TestTrue(FString::Printf(TEXT("%s е под мерника (там е: %s)"), *Name, *GetNameSafe(Part)), Part && IsRight(Part));
		});
		Tap(EKeys::E);
	}

	void PickUp(const FString& AssetName, const TCHAR* ShotName = nullptr, float StopDistance = 95.f)
	{
		const auto Location = [AssetName]
		{
			const AItemPickup* Pickup = FindActor<AItemPickup>([&](AItemPickup& P) { return GetNameSafe(P.GetItem()) == AssetName; });
			return Pickup ? Pickup->GetActorLocation() : FVector::ZeroVector;
		};
		WalkTo(AssetName, Location, StopDistance);
		if (ShotName)
		{
			Do(TEXT("поглед"), [Location] { AimAt(Location()); });
			Wait(0.5);
			TakeShot(ShotName);
		}
		Use(AssetName, Location, [AssetName](UPrimitiveComponent* Part)
		{
			const AItemPickup* Pickup = Cast<AItemPickup>(Part->GetOwner());
			return Pickup && GetNameSafe(Pickup->GetItem()) == AssetName;
		});
		Do(TEXT("взет ") + AssetName, [this, AssetName]
		{
			Test->TestNull(*(AssetName + TEXT(" вече не е в стаята")),
				FindActor<AItemPickup>([&](AItemPickup& P) { return GetNameSafe(P.GetItem()) == AssetName; }));
		});
	}

	void UseSlot(int32 Slot)
	{
		Use(FString::Printf(TEXT("гнездо %d"), Slot), [Slot] { return GetPanel()->GetSlotPart(Slot)->GetComponentLocation(); },
			[Slot](UPrimitiveComponent* Part) { return Part == GetPanel()->GetSlotPart(Slot); });
	}

	void InsertFuse(int32 Slot, int32 Amps)
	{
		// Колелцето се върти, докато излезе нужният бушон.
		Add(FString::Printf(TEXT("избор на %d A"), Amps), [Amps](double Time)
		{
			const UItemDefinition* Selected = GetHero()->GetInventory()->GetSelectedOfKind(TEXT("Fuse"));
			if (Selected && Selected->Value == Amps)
			{
				return true;
			}
			SendKey(EKeys::MouseWheelAxis, IE_Axis, -1.f);
			return false;
		}, 5.0);
		UseSlot(Slot);
	}

	void EnterCode(const FString& Code, TFunction<ACodePad*()> GetPad = [] { return GetSafe(); })
	{
		for (const TCHAR Digit : Code)
		{
			const int32 Button = Digit - TEXT('0');
			Use(FString::Printf(TEXT("бутон %d"), Button), [Button, GetPad] { return GetPad()->GetButtonPart(Button)->GetComponentLocation(); },
				[Button, GetPad](UPrimitiveComponent* Part) { return Part == GetPad()->GetButtonPart(Button); });
		}
	}

	/** Гледа табела и проверява, че нищо не я закрива. */
	void LookAtSign(const TCHAR* Contains, const TCHAR* ShotName)
	{
		const auto Find = [Text = FString(Contains)] { return FindActor<AReadableSign>([&](AReadableSign& S) { return S.GetText().ToString().Contains(Text); }); };
		Check(FString(TEXT("Има табела: ")) + Contains, [Find] { return Find() != nullptr; });
		Do(TEXT("поглед към табелата"), [Find] { if (Find()) { AimAt(Find()->GetActorLocation()); } });
		Wait(0.5);
		Check(FString(TEXT("Табелата се вижда: ")) + Contains, [Find]
		{
			FHitResult Hit;
			const FVector Eyes = GetHero()->GetCamera()->GetComponentLocation();
			const FCollisionQueryParams Params(NAME_None, false, GetHero());
			return Find() && GetGameWorld()->LineTraceSingleByChannel(Hit, Eyes, Eyes + GetHero()->GetCamera()->GetForwardVector() * 600.0, ECC_Visibility, Params)
				&& Hit.GetActor() == Find();
		});
		TakeShot(ShotName);
	}

	static void ClickSlot(const TCHAR* AssetName)
	{
		if (!GetPlayer()->GetInventoryPanel())
		{
			return;
		}
		for (const UItemDefinition* Item : GetHero()->GetInventory()->GetItems())
		{
			if (GetNameSafe(Item) == AssetName)
			{
				if (UItemSlotWidget* Entry = GetPlayer()->GetInventoryPanel()->FindSlot(Item))
				{
					Entry->OnClicked.Execute();
				}
				return;
			}
		}
	}

	void PlayPuzzle2()
	{
		WalkTo(TEXT("коридора"), [] { return FVector(865.0, 10.0, 100.0); }, 15.f);
		Check(TEXT("Играта продължава след първата врата и таймерът тече"), [] { return GetPhase() == EGamePhase::Playing && GetCountdown()->IsRunning(); });
		Do(TEXT("поглед напред"), [] { AimAt(FVector(1020.0, 0.0, 120.0)); });
		Wait(0.6);
		TakeShot(TEXT("21_hall"));

		const auto SteamDoor = [] { return FVector(1016.0, 0.0, 130.0); };
		const auto IsSteamDoor = [](UPrimitiveComponent* Part) { return Part->GetOwner() == GetSteamDoor(); };
		WalkTo(TEXT("вратата към парата"), [] { return FVector(1010.0, 0.0, 100.0); }, 80.f);
		Use(TEXT("вратата без карта"), SteamDoor, IsSteamDoor);
		Wait(0.5);
		Check(TEXT("Без карта не се отваря"), [] { return GetSteamDoor()->IsLocked(); });

		// Каютата: бележката и грешен код.
		WalkTo(TEXT("средата на коридора"), [] { return FVector(865.0, 0.0, 100.0); }, 15.f);
		Use(TEXT("вратата на каютата"), [] { return FVector(865.0, 104.0, 120.0); }, [](UPrimitiveComponent* Part) { return Part->GetOwner()->IsA<AHingedDoor>(); });
		Wait(1.2);
		WalkTo(TEXT("каютата"), [] { return FVector(872.0, 215.0, 100.0); }, 15.f);
		LookAtSign(TEXT("22.03"), TEXT("22_captain_photo"));
		Check(TEXT("Каютата е с мек под"), [] { const AActor* Floor = GetHero()->GetCharacterMovement()->CurrentFloor.HitResult.GetActor(); return Floor && Floor->ActorHasTag(TEXT("SoftFloor")); });
		PickUp(TEXT("DA_Safe_Note"), nullptr, 1000.f);
		Wait(0.4);
		Check(TEXT("Бележката е на екрана"), [] { return GetPlayer()->GetDocument() && GetPlayer()->GetDocument()->GetBody().ToString().Contains(TEXT("докосна водата")); });
		TakeShot(TEXT("23_note"));
		Do(TEXT("време и място при четене"), [this] { SavedTime = GetCountdown()->GetRemainingSeconds(); SavedPlace = GetHero()->GetActorLocation(); SendKey(EKeys::W, IE_Pressed); });
		Wait(1.0);
		Do(TEXT("пусни W"), [] { SendKey(EKeys::W, IE_Released); });
		Check(TEXT("При четене времето тече, а играчът стои"), [this]
		{
			return SavedTime - GetCountdown()->GetRemainingSeconds() > 0.8 && FVector::Dist(SavedPlace, GetHero()->GetActorLocation()) < 2.0;
		});
		Tap(EKeys::Escape);
		Check(TEXT("Esc затваря листа без пауза"), [] { return !GetPlayer()->GetDocument() && !GetPlayer()->GetScreen(); });

		// Бележката вече е в инвентара и се чете оттам.
		Tap(EKeys::I);
		Wait(0.5);
		Check(TEXT("I отваря инвентара"), [] { return GetPlayer()->GetInventoryPanel() != nullptr && GetPlayer()->bShowMouseCursor; });
		TakeShot(TEXT("23b_inventory"));
		Do(TEXT("избор на бушон с мишка"), [] { ClickSlot(TEXT("DA_Fuse_10")); });
		Wait(0.2);
		Check(TEXT("Избран е бушонът"), [] { return GetPlayer()->GetInventoryPanel()->GetSelectedName().ToString() == TEXT("Бушон 10 A"); });
		Do(TEXT("избор на бележката с мишка"), [] { ClickSlot(TEXT("DA_Safe_Note")); });
		Wait(0.2);
		Tap(EKeys::E);
		Wait(0.2);
		Check(TEXT("Бележката се чете от инвентара"), [] { return GetPlayer()->GetDocument() && GetPlayer()->GetDocument()->GetBody().ToString().Contains(TEXT("докосна водата")); });
		TakeShot(TEXT("23c_note_again"));
		Tap(EKeys::Escape);
		Check(TEXT("Esc се връща в инвентара"), [] { return !GetPlayer()->GetDocument() && GetPlayer()->GetInventoryPanel() && !GetPlayer()->GetScreen(); });
		Tap(EKeys::I);
		Check(TEXT("I затваря инвентара"), [] { return !GetPlayer()->GetInventoryPanel() && !GetPlayer()->bShowMouseCursor; });

		EnterCode(TEXT("2203"));
		Wait(0.45);
		Check(TEXT("Грешен код: червена лампа"), [] { return GetSafe()->IsShowingError(); });
		TakeShot(TEXT("24_wrong_code"));
		Wait(1.5);
		Check(TEXT("Грешният код не наказва"), [] { return !GetSafe()->IsSolved() && GetSafe()->GetEntered().IsEmpty() && GetPhase() == EGamePhase::Playing; });

		// Столовата: табелата и графикът.
		WalkTo(TEXT("вратата на каютата"), [] { return FVector(868.0, 130.0, 100.0); }, 15.f);
		WalkTo(TEXT("входа на столовата"), [] { return FVector(868.0, -130.0, 100.0); }, 15.f);
		WalkTo(TEXT("пътеката в столовата"), [] { return FVector(908.0, -165.0, 100.0); }, 15.f);
		WalkTo(TEXT("столовата"), [] { return FVector(905.0, -280.0, 100.0); }, 15.f);
		LookAtSign(TEXT("14.09.2019"), TEXT("25_launch_plate"));
		LookAtSign(TEXT("15.10"), TEXT("26_schedule"));

		WalkTo(TEXT("пътеката към изхода"), [] { return FVector(908.0, -165.0, 100.0); }, 15.f);
		WalkTo(TEXT("изхода на столовата"), [] { return FVector(868.0, -130.0, 100.0); }, 15.f);
		WalkTo(TEXT("прага на каютата"), [] { return FVector(868.0, 130.0, 100.0); }, 15.f);
		WalkTo(TEXT("сейфа"), [] { return FVector(872.0, 215.0, 100.0); }, 15.f);
		EnterCode(TEXT("1409"));
		Wait(2.4);
		Check(TEXT("1409 отваря сейфа"), [] { return GetSafe()->IsSolved() && GetSafe()->IsFullyOpen(); });
		Do(TEXT("поглед в сейфа"), [] { AimAt(FVector(866.0, 310.0, 105.0)); });
		Wait(0.4);
		TakeShot(TEXT("27_safe_open"));
		PickUp(TEXT("DA_Key_1"));
		PickUp(TEXT("DA_AccessCard"));
		PickUp(TEXT("DA_Logbook"));
		Wait(0.4);
		Check(TEXT("Дневникът се отваря на екрана"), [] { return GetPlayer()->GetDocument() && GetPlayer()->GetDocument()->GetBody().ToString().Contains(TEXT("Ден 70")); });
		TakeShot(TEXT("28_logbook"));
		Tap(EKeys::E);
		Check(TEXT("E затваря дневника"), [] { return !GetPlayer()->GetDocument(); });
		Tap(EKeys::R);
		Check(TEXT("R го отваря пак"), [] { return GetPlayer()->GetDocument() != nullptr; });
		Tap(EKeys::R);
		Tap(EKeys::I);
		Wait(0.5);
		TakeShot(TEXT("28b_inventory"));
		Tap(EKeys::I);
		Tap(EKeys::Tab);
		Wait(1.2);
		TakeShot(TEXT("28c_watch"));
		Tap(EKeys::Tab);
		Wait(0.8);
		Check(TEXT("Ключ 1, картата и дневникът са в инвентара"), [] { return HasItem(TEXT("DA_Key_1")) && HasItem(TEXT("DA_AccessCard")) && HasItem(TEXT("DA_Logbook")); });

		WalkTo(TEXT("изхода на каютата"), [] { return FVector(868.0, 130.0, 100.0); }, 15.f);
		WalkTo(TEXT("средата на коридора"), [] { return FVector(868.0, 0.0, 100.0); }, 15.f);
		WalkTo(TEXT("вратата към парата"), [] { return FVector(1010.0, 0.0, 100.0); }, 80.f);
		Use(TEXT("вратата с карта"), SteamDoor, IsSteamDoor);
		Wait(3.2);
		Check(TEXT("Картата отваря вратата"), [] { return !GetSteamDoor()->IsLocked() && GetSteamDoor()->IsFullyOpen(); });
		TakeShot(TEXT("29_steam_door"));
		Check(TEXT("До последната врата таймерът тече"), [] { return GetPhase() == EGamePhase::Playing && GetCountdown()->IsRunning(); });
	}

	void TurnValve(TCHAR Name)
	{
		const int32 Valve = Name == TEXT('А') ? 0 : 1;
		Use(FString(TEXT("вентил ")) + Name, [Valve] { return GetValves()->GetValvePart(Valve)->GetComponentLocation(); },
			[Valve](UPrimitiveComponent* Part) { return Part == GetValves()->GetValvePart(Valve); });
	}

	/** Опитва да мине с W и гледа докъде е стигнал. Парата е около X = 1580. */
	void TryToPass()
	{
		Do(TEXT("опит да мине"), [this] { Farthest = 0.0; AimAt(FVector(2000.0, 0.0, 165.0)); SendKey(EKeys::W, IE_Pressed); });
		Add(TEXT("върви срещу парата"), [this](double Time)
		{
			Farthest = FMath::Max(Farthest, GetHero()->GetActorLocation().X);
			return Time >= 4.0;
		});
		Do(TEXT("разбивка на кадъра"), []
		{
			// -ProfileSteam: в лога излиза колко време отнема всяка част от кадъра.
			if (FParse::Param(FCommandLine::Get(), TEXT("ProfileSteam")))
			{
				GEngine->Exec(GetGameWorld(), TEXT("ProfileGPU"));
			}
		});
		TakeShot(TEXT("31_steam_push"));
		Do(TEXT("пусни W"), [] { SendKey(EKeys::W, IE_Released); });
		Wait(0.8);
		Check(TEXT("Стигнал е до парата"), [this] { return Farthest > 1440.0; });
		Check(TEXT("Парата съска"), [] { return !FApp::CanEverRenderAudio() || GetLeak()->IsHissing(); });
		Check(TEXT("Парата не го пуска"), [this] { return Farthest < 1560.0; });
		Check(TEXT("Парата го е избутала назад"), [] { return GetHero()->GetActorLocation().X < 1485.0; });
		Check(TEXT("Парата не убива"), [] { return GetPhase() == EGamePhase::Playing && GetCountdown()->IsRunning(); });
	}

	void PlayPuzzle3(const FString& Solution)
	{
		WalkTo(TEXT("коридора с пара"), [] { return FVector(1100.0, 0.0, 100.0); }, 15.f);
		Check(TEXT("След картата играта продължава"), [] { return GetPhase() == EGamePhase::Playing && GetCountdown()->IsRunning() && !GetPlayer()->GetScreen(); });
		Do(TEXT("време в началото на коридора"), [this] { bSteamPart = true; SavedTime = GetCountdown()->GetRemainingSeconds(); SavedClock = FPlatformTime::Seconds(); });
		Do(TEXT("поглед напред"), [] { AimAt(FVector(1600.0, 0.0, 130.0)); });
		Wait(1.0);
		TakeShot(TEXT("30_steam_hall"));
		TryToPass();

		const auto Front = [] { return FVector(1420.0, 30.0, 100.0); };
		WalkTo(TEXT("манометъра"), Front, 12.f);
		Do(TEXT("поглед към манометъра"), [] { AimAt(FVector(1420.0, -70.0, 140.0)); });
		Wait(0.5);
		TakeShot(TEXT("32_gauge"));
		Check(TEXT("Налягането започва от 2"), [] { return GetValves()->GetPressure() == 2; });

		TurnValve(TEXT('Б'));
		Check(TEXT("Под 0 вентилът заяжда"), [] { return GetValves()->IsJammed() && GetValves()->GetPressure() == 2; });
		Wait(1.2);

		TurnValve(TEXT('А'));
		Wait(1.3);
		Check(TEXT("А вдига до 7"), [] { return GetValves()->GetPressure() == 7; });
		TurnValve(TEXT('А'));
		Wait(1.1);
		Check(TEXT("Над 10 тръбата изпуска, а екранът се тресе"), [] { return GetValves()->IsBlocked() && GetLeak()->IsBursting() && GetHero()->IsShaking(); });
		Wait(0.3);
		TakeShot(TEXT("33_burst"));
		Wait(3.6);
		Check(TEXT("Тресенето утихва"), [] { return !GetHero()->IsShaking() && !GetLeak()->IsBursting(); });
		TurnValve(TEXT('А'));
		Wait(0.3);
		Check(TEXT("Блокираният вентил не се върти"), [] { return GetValves()->IsBlocked() && GetValves()->GetPressure() == 2; });
		TryToPass();
		WalkTo(TEXT("манометъра"), Front, 12.f);
		Add(TEXT("вентилите се освобождават"), [](double) { return !GetValves()->IsBlocked(); }, 12.0);

		for (const TCHAR Valve : Solution)
		{
			Check(TEXT("Преди 6 парата тече"), [] { return GetLeak()->IsActive() && !GetValves()->IsSolved(); });
			TurnValve(Valve);
			Wait(1.4);
		}
		Check(Solution + TEXT(" спира парата"), [] { return GetValves()->IsSolved() && GetValves()->GetPressure() == 6 && !GetLeak()->IsActive(); });
		Wait(1.0);
		Check(TEXT("С парата угасва и червената лампа"), [] { return !FindActor<ANereyLamp>([](ANereyLamp& L) { return L.IsEmergency() && L.GetActorLocation().X > 1034.0 && L.GetBrightness() > 0.f; }); });
		TakeShot(TEXT("34_solved_gauge"));
		Check(TEXT("Парата се разсейва постепенно"), [] { return GetLeak()->GetThickness() > 0.3f && GetLeak()->GetThickness() < 0.95f; });
		Do(TEXT("поглед напред"), [] { AimAt(FVector(2000.0, 0.0, 130.0)); });
		Wait(1.5);
		TakeShot(TEXT("35_steam_clearing"));
		Check(TEXT("След решението е тихо"), [] { return !GetLeak()->IsHissing(); });

		Do(TEXT("край на парата"), [this] { bSteamPart = false; });
		const auto RadioDoor = [] { return FVector(2082.0, 0.0, 130.0); };
		WalkTo(TEXT("радиорубката"), RadioDoor, 95.f);
		TakeShot(TEXT("36_radio_door"));
		Do(TEXT("поглед назад"), [] { AimAt(FVector(1100.0, 0.0, 130.0)); });
		Add(TEXT("въздухът се изчиства"), [](double) { return GetLeak()->GetThickness() <= 0.f; }, 10.0);
		Wait(0.5);
		TakeShot(TEXT("37_steam_gone"));
		Check(TEXT("Пътят е свободен"), [] { return GetHero()->GetActorLocation().X > 1950.0; });
		Use(TEXT("вратата на радиорубката"), RadioDoor, [](UPrimitiveComponent* Part) { return Part->GetOwner() == GetRadioDoor(); });
		Wait(3.2);
		Check(TEXT("Вратата на радиорубката се отваря без ключ"), [] { return GetRadioDoor()->IsFullyOpen(); });
		Check(TEXT("Таймерът не е спирал в коридора"), [this]
		{
			const double Spent = SavedTime - GetCountdown()->GetRemainingSeconds();
			return GetPhase() == EGamePhase::Playing && FMath::Abs(Spent - (FPlatformTime::Seconds() - SavedClock)) < 0.2;
		});
	}

	void UseRecorder(const FString& Name, TFunction<UPrimitiveComponent*()> GetPart)
	{
		Use(Name, [GetPart] { return GetPart()->Bounds.Origin; }, [GetPart](UPrimitiveComponent* Part) { return Part == GetPart(); });
	}

	/** Следи лампичката от първия знак почти до повторението. */
	void Listen(double Seconds)
	{
		Add(TEXT("чака кода"), [](double) { return GetRecorder()->GetMorseTime() > -0.4; }, 12.0);
		Do(TEXT("започва да слуша"), [this] { Heard = FMorseListener(); });
		Add(TEXT("слуша кода"), [this, Seconds](double)
		{
			Heard.Add(GetRecorder()->GetMorseTime(), GetRecorder()->IsLampOn());
			return GetRecorder()->GetMorseTime() > Seconds;
		}, Seconds + 5.0);
	}

	void PlayPuzzle4()
	{
		const auto Play = [] { return GetRecorder()->GetPlayPart(); };
		const auto Knob = [] { return GetRecorder()->GetKnobPart(); };
		const auto Tape = [] { return GetRecorder()->GetBodyPart(); };
		const auto Pad = [] { return GetTerminal(); };
		const auto AtRecorder = [] { return FVector(2352.0, 12.0, 100.0); };
		Do(TEXT("време в началото на радиорубката"), [this] { bRadioPart = true; SavedTime = GetCountdown()->GetRemainingSeconds(); SavedClock = FPlatformTime::Seconds(); });
		WalkTo(TEXT("радиорубката"), [] { return FVector(2246.0, 5.0, 100.0); }, 12.f);
		Check(TEXT("В радиорубката играта продължава"), [] { return GetPhase() == EGamePhase::Playing && GetCountdown()->IsRunning() && !GetPlayer()->GetScreen(); });
		Do(TEXT("поглед към бюрото"), [] { AimAt(FVector(2330.0, 118.0, 105.0)); });
		Wait(0.6);
		TakeShot(TEXT("50_radio_room"));

		Check(TEXT("На радиостанцията пише НЯМА ВРЪЗКА"), [] { return GetRadio()->GetShownText().ToString() == TEXT("НЯМА ВРЪЗКА"); });
		Use(TEXT("радиостанцията"), [] { return GetRadio()->GetActorLocation() + FVector(0.0, -24.0, 15.0); }, [](UPrimitiveComponent* Part) { return Part->GetOwner() == GetRadio(); });
		Check(TEXT("Опитът да вика помощ тръгва"), [] { return GetRadio()->IsCalling(); });
		Wait(3.3);
		Check(TEXT("Никой не отговаря"), [] { return !GetRadio()->IsCalling() && GetRadio()->GetShownText().ToString() == TEXT("НЯМА ВРЪЗКА"); });

		Check(TEXT("Алармата в радиорубката е по-тиха"), [] { return FindActor<AAlarmSpeaker>([](AAlarmSpeaker& A) { return A.GetVolume() < 0.1f; }) != nullptr; });
		PickUp(TEXT("DA_Telegram"), TEXT("51_telegram"));
		Wait(0.4);
		Check(TEXT("Телеграмата е на екрана"), [] { return GetPlayer()->GetDocument() && GetPlayer()->GetDocument()->GetBody().ToString().Contains(TEXT("ИЗКЛЮЧВАНЕТО СЕ ЗАБРАНЯВА")); });
		TakeShot(TEXT("52_telegram_text"));
		Tap(EKeys::E);
		LookAtSign(TEXT("− − · · ·"), TEXT("53_morse_table"));

		const auto BypassDoor = [] { return FVector(2426.0, 0.0, 130.0); };
		const auto IsBypassDoor = [](UPrimitiveComponent* Part) { return Part->GetOwner() == GetBypassDoor(); };
		WalkTo(TEXT("вратата към прохода"), BypassDoor, 85.f);
		Use(TEXT("заключената врата"), BypassDoor, IsBypassDoor);
		Wait(0.4);
		Check(TEXT("Вратата към прохода е заключена"), [] { return GetBypassDoor()->IsLocked() && !GetBypassDoor()->IsOpen(); });
		TakeShot(TEXT("54_bypass_door"));

		WalkTo(TEXT("магнетофона"), AtRecorder, 10.f);
		UseRecorder(TEXT("магнетофона без лента"), Tape);
		Check(TEXT("Магнетофонът е празен"), [] { return !GetRecorder()->HasTape() && !GetRecorder()->IsPlaying(); });
		WalkTo(TEXT("чекмеджетата"), [] { return FVector(2212.0, 0.0, 100.0); }, 12.f);
		Use(TEXT("средното чекмедже"), [] { return GetTapeDrawer()->GetLeaf()->GetComponentLocation(); }, [](UPrimitiveComponent* Part) { return Part->GetOwner() == GetTapeDrawer(); });
		Wait(1.0);
		PickUp(TEXT("DA_Tape"), TEXT("55_tape"));
		Check(TEXT("Лентата е в инвентара"), [] { return HasItem(TEXT("DA_Tape")); });

		WalkTo(TEXT("магнетофона"), AtRecorder, 10.f);
		UseRecorder(TEXT("магнетофона с лента"), Tape);
		Check(TEXT("Лентата е сложена"), [] { return GetRecorder()->HasTape() && !HasItem(TEXT("DA_Tape")); });
		UseRecorder(TEXT("пуск"), Play);
		Add(TEXT("първото изречение"), [](double) { return GetHero()->GetSubtitle().ToString().Contains(TEXT("ЦЕРБЕР слуша гласовете ни.")); }, 4.0);
		Wait(0.3);
		TakeShot(TEXT("56_subtitle"));
		Add(TEXT("второто изречение"), [](double) { return GetHero()->GetSubtitle().ToString().Contains(TEXT("Затова ще го кажа на стария език.")); }, 6.0);
		Listen(5.0);
		Check(TEXT("Субтитрите изчезват след гласа"), [] { return GetHero()->GetSubtitle().IsEmpty(); });
		Check(TEXT("С грешен филтър лампичката лъже"), [this] { return !ReadMorse(Heard.GetSigns()).StartsWith(TEXT("7")); });
		// Копчето работи и докато лентата върви. На 3 кодът се чува само частично.
		for (int32 Position = 2; Position <= 3; ++Position)
		{
			UseRecorder(TEXT("филтъра"), Knob);
			Check(FString::Printf(TEXT("Филтърът е на %d"), Position), [Position] { return GetRecorder()->GetFilter() == Position; });
		}
		Add(TEXT("слуша на 3"), [](double) { return GetRecorder()->GetMorseTime() > 13.5; }, 12.0);
		UseRecorder(TEXT("стоп"), Play);
		Check(TEXT("Записът спира"), [] { return !GetRecorder()->IsPlaying() && !GetRecorder()->IsLampOn(); });
		UseRecorder(TEXT("филтъра"), Knob);
		Check(TEXT("Филтърът е на 4"), [] { return GetRecorder()->GetFilter() == 4; });
		UseRecorder(TEXT("пуск на ясната позиция"), Play);
		Listen(16.0);
		Check(TEXT("По лампичката и таблицата на стената излиза 725"), [this]
		{
			const FString Code = ReadMorse(Heard.GetSigns());
			UE_LOG(LogNerey, Display, TEXT("Morse heard: %s = %s"), *Heard.GetSigns(), *Code);
			return Code == TEXT("725");
		});
		Add(TEXT("повторението"), [](double) { return GetRecorder()->GetMorseTime() > 17.25 && GetRecorder()->IsLampOn(); }, 4.0);
		TakeShot(TEXT("57_lamp"));

		WalkTo(TEXT("терминала"), [] { return FVector(2340.0, -15.0, 100.0); }, 10.f);
		Do(TEXT("поглед към терминала"), [] { AimAt(FVector(2340.0, -105.0, 142.0)); });
		Wait(0.5);
		TakeShot(TEXT("58_terminal"));
		EnterCode(TEXT("527"), Pad);
		Wait(0.45);
		Check(TEXT("Грешният код блокира терминала"), [] { return GetTerminal()->IsShowingError() && !GetTerminal()->PressButton(7); });
		TakeShot(TEXT("59_terminal_wrong"));
		Add(TEXT("терминалът се отблокира"), [this](double Time)
		{
			if (GetTerminal()->IsShowingError())
			{
				Farthest = Time;
				return false;
			}
			return true;
		}, 7.0);
		Check(TEXT("Блокирането е било около 5 секунди"), [this] { return Farthest > 3.8 && Farthest < 5.1 && GetBypassDoor()->IsLocked(); });
		EnterCode(TEXT("725"), Pad);
		Wait(0.7);
		Check(TEXT("725 е приет"), [] { return GetTerminal()->IsSolved() && GetTerminal()->GetShownText().ToString().Contains(TEXT("САМОУНИЩОЖЕНИЕТО")); });
		Do(TEXT("поглед към терминала"), [] { AimAt(FVector(2340.0, -105.0, 142.0)); });
		Wait(0.3);
		TakeShot(TEXT("60_terminal_accepted"));
		Tap(EKeys::Tab);
		Wait(1.2);
		Check(TEXT("Часовникът помни 725"), [] { return GetHero()->GetWatch()->IsRaised() && GetHero()->GetWatch()->GetShownMessage().ToString().Contains(TEXT("725")); });
		TakeShot(TEXT("61_watch_code"));
		Tap(EKeys::Tab);
		Wait(2.5);
		Check(TEXT("Вратата към прохода се отваря сама"), [] { return GetBypassDoor()->IsFullyOpen(); });
		WalkTo(TEXT("средата на радиорубката"), [] { return FVector(2340.0, 0.0, 100.0); }, 10.f);
		Do(TEXT("поглед към тамбура"), [] { AimAt(FVector(2500.0, 0.0, 140.0)); });
		Wait(0.4);
		TakeShot(TEXT("62_bypass_open"));
		Check(TEXT("Таймерът не е спирал в радиорубката"), [this]
		{
			const double Spent = SavedTime - GetCountdown()->GetRemainingSeconds();
			return GetPhase() == EGamePhase::Playing && FMath::Abs(Spent - (FPlatformTime::Seconds() - SavedClock)) < 0.2;
		});
		FindReactorWord();
		Do(TEXT("край на радиорубката"), [this] { bRadioPart = false; });
	}

	/** Телефонът в ръката: вдигане, отблизо, обръщане към гърба, часовник, прибиране и пак вдигане. */
	void TryPhoneInHand()
	{
		const auto Held = [] { return GetHero()->GetHeldItem(); };
		const auto Press = [this](EInputEvent Event) { Do(TEXT("десен бутон"), [Event] { SendKey(EKeys::RightMouseButton, Event, Event == IE_Pressed ? 1.f : 0.f); }); };
		Wait(0.35);
		TakeShot(TEXT("66a_phone_rising"));
		Wait(0.8);
		Check(TEXT("Телефонът е в ръката, без лист и затъмнение"), [Held] { return Held()->IsHolding() && Held()->GetRaise() >= 1.f && Held()->GetItemPart()->IsVisible() && Held()->GetArmPart()->IsVisible() && !GetPlayer()->GetDocument(); });
		Check(TEXT("Бележката е долу на екрана"), [] { return GetHero()->GetShownSubtitle().ToString() == TEXT("Екранът е счупен. Буквите по копчетата се четат."); });
		Do(TEXT("време и място с телефона"), [this] { SavedTime = GetCountdown()->GetRemainingSeconds(); SavedPlace = GetHero()->GetActorLocation(); SavedClock = FPlatformTime::Seconds(); });
		TakeShot(TEXT("66_phone_in_hand"));
		Press(IE_Pressed);
		Wait(1.0);
		Check(TEXT("С десния бутон телефонът е отблизо"), [Held] { return Held()->IsInspecting() && Held()->GetClose() >= 1.f; });
		Check(TEXT("Всички копчета се побират на екрана"), []
		{
			FVector2D Size, Spot;
			GEngine->GameViewport->GetViewportSize(Size);
			const FTransform Phone = GetHero()->GetHeldItem()->GetItemPart()->GetComponentTransform();
			for (const FVector& Corner : { FVector(1.1, 2.5, -4.6), FVector(1.1, -2.5, -4.6), FVector(1.1, 2.5, 4.0), FVector(1.1, -2.5, 4.0) })
			{
				if (!GetPlayer()->ProjectWorldLocationToScreen(Phone.TransformPosition(Corner), Spot) || Spot.X < 0.0 || Spot.Y < 0.0 || Spot.X > Size.X || Spot.Y > Size.Y)
				{
					return false;
				}
			}
			return true;
		});
		Check(TEXT("Отблизо бележката не закрива копчетата"), [] { return GetHero()->GetShownSubtitle().IsEmpty(); });
		TakeShot(TEXT("66b_phone_close"));
		Do(TEXT("посока на погледа"), [this] { SavedView = GetPlayer()->GetControlRotation(); });
		Add(TEXT("обръща го с мишката"), [Held](double) { SendKey(EKeys::MouseX, IE_Axis, -12.f); return Held()->GetTwist() > 150.f; }, 5.0);
		Wait(0.3);
		Check(TEXT("Мишката върти телефона, а не погледа"), [this] { return GetPlayer()->GetControlRotation().Equals(SavedView, 0.01); });
		TakeShot(TEXT("66c_phone_back"));
		Press(IE_Released);
		Wait(1.0);
		Check(TEXT("Без бутона се връща както преди"), [this, Held] { return !Held()->IsInspecting() && Held()->GetClose() <= 0.f && FMath::Abs(Held()->GetTwist()) < 5.f && GetPlayer()->GetControlRotation().Equals(SavedView, 0.01); });
		Tap(EKeys::Tab);
		Wait(1.7);
		Check(TEXT("Часовникът се вдига, а телефонът му прави място"), [Held] { return GetHero()->GetWatch()->GetRaise() >= 1.f && Held()->GetRaise() <= 0.f && Held()->IsHolding(); });
		TakeShot(TEXT("66d_watch_instead"));
		Tap(EKeys::Tab);
		Wait(2.0);
		Check(TEXT("После телефонът се връща сам"), [Held] { return Held()->GetRaise() >= 1.f; });
		Check(TEXT("Таймерът не е спирал с телефона в ръка"), [this] { return FMath::Abs(SavedTime - GetCountdown()->GetRemainingSeconds() - (FPlatformTime::Seconds() - SavedClock)) < 0.2; });
		const auto LookAway = [this] { Do(TEXT("поглед към тавана"), [] { GetPlayer()->SetControlRotation(FRotator(60.0, -90.0, 0.0)); }); Wait(0.3); };
		LookAway();
		Tap(EKeys::E);
		Wait(0.8);
		Check(TEXT("E го прибира"), [Held] { return !Held()->IsHolding() && Held()->GetRaise() <= 0.f && HasItem(TEXT("DA_Phone")); });
		Tap(EKeys::I);
		Wait(0.3);
		TakeShot(TEXT("66e_phone_in_inventory"));
		Check(TEXT("Бутонът в инвентара е за ръката"), [] { return GetPlayer()->GetInventoryPanel() && GetPlayer()->GetInventoryPanel()->GetSelectedName().ToString() == TEXT("Стар телефон"); });
		Tap(EKeys::E);
		Wait(1.0);
		Check(TEXT("От инвентара пак е в ръката, без втора бележка"), [Held] { return !GetPlayer()->GetInventoryPanel() && Held()->GetRaise() >= 1.f && GetHero()->GetNote().IsEmpty(); });
		Do(TEXT("друг предмет с колелцето"), [] { SendKey(EKeys::MouseWheelAxis, IE_Axis, -1.f); });
		Wait(0.8);
		Check(TEXT("Друг предмет го прибира"), [Held] { return !Held()->IsHolding() && Held()->GetRaise() <= 0.f; });
		RaisePhone();
		Check(TEXT("Телефонът е избран и пак е в ръката"), [Held] { return Held()->GetRaise() >= 1.f; });
	}

	/** Избира телефона с колелцето, ако е у играча. */
	void RaisePhone()
	{
		Add(TEXT("избор на телефона"), [](double Time)
		{
			if (!HasItem(TEXT("DA_Phone")) || (GetNameSafe(GetHero()->GetInventory()->GetSelected()) == TEXT("DA_Phone") && GetHero()->GetHeldItem()->IsHolding()))
			{
				return true;
			}
			SendKey(EKeys::MouseWheelAxis, IE_Axis, -1.f);
			return false;
		}, 5.0);
		Wait(1.0);
	}

	/** Картата, втората лента и телефонът: по тях се познава думата за вратата на реактора. */
	void FindReactorWord()
	{
		const auto Drawer = [](double Z)
		{
			return [Z] { return FindActor<AHingedDoor>([Z](AHingedDoor& D) { return D.GetActorLocation().X > 2150.0 && D.GetActorLocation().X < 2300.0 && FMath::IsNearlyEqual(D.GetActorLocation().Z, Z, 5.0); }); };
		};
		const auto Toggle = [this](const FString& Name, TFunction<AHingedDoor*()> Get)
		{
			Use(Name, [Get] { return Get()->GetLeaf()->GetComponentLocation(); }, [Get](UPrimitiveComponent* Part) { return Part->GetOwner() == Get(); });
			Wait(1.0);
		};
		const auto AtDrawers = [] { return FVector(2212.0, 0.0, 100.0); };
		WalkTo(TEXT("чекмеджетата"), AtDrawers, 12.f);
		// Средното още е отворено от първата лента и закрива долното.
		Do(TEXT("затваря средното чекмедже, ако е отворено"), [] { if (GetTapeDrawer()->IsOpen()) { GetTapeDrawer()->Interact(*GetHero(), nullptr); } });
		Wait(1.0);
		Toggle(TEXT("долното чекмедже"), Drawer(18.0));
		PickUp(TEXT("DA_Tape_2"), TEXT("63_second_tape"));
		Toggle(TEXT("долното чекмедже пак"), Drawer(18.0));
		Toggle(TEXT("горното чекмедже"), Drawer(60.0));
		PickUp(TEXT("DA_ReactorCard"), TEXT("64_reactor_card"));
		WalkTo(TEXT("бюрото"), [] { return FVector(2322.0, 8.0, 100.0); }, 10.f);
		PickUp(TEXT("DA_Phone"), TEXT("65_phone"));
		TryPhoneInHand();
		WalkTo(TEXT("магнетофона"), [] { return FVector(2352.0, 12.0, 100.0); }, 10.f);
		UseRecorder(TEXT("смяна на лентата"), [] { return GetRecorder()->GetBodyPart(); });
		Check(TEXT("Втората лента е вътре, първата е в инвентара"), [] { return GetRecorder()->HasSecondTape() && HasItem(TEXT("DA_Tape")) && !HasItem(TEXT("DA_Tape_2")); });
		UseRecorder(TEXT("пуск на втората лента"), [] { return GetRecorder()->GetPlayPart(); });
		Do(TEXT("слуша цифрите"), [this] { PhoneWord.Reset(); LastSpoken.Reset(); });
		Add(TEXT("капитанът изрежда цифрите"), [this](double)
		{
			const FString Line = GetRecorder()->GetSpokenLine().ToString();
			if (Line != LastSpoken)
			{
				LastSpoken = Line;
				PhoneWord += FPhoneCipher::Decode(Line.Replace(TEXT(" "), TEXT("")));
				if (Line == TEXT("6 6 6"))
				{
					Shot(TEXT("67_cipher"));
				}
			}
			return Line.Contains(TEXT("телефон с копчета"));
		}, 40.0);
		Check(TEXT("Субтитрите казват, че е шифър"), [] { return GetHero()->GetSubtitle().ToString().Contains(TEXT("телефон с копчета")); });
		Check(TEXT("От цифрите и телефона излиза дума с 4 букви"), [this] { UE_LOG(LogNerey, Display, TEXT("Phone word: %s"), *PhoneWord); return PhoneWord.Len() == 4; });
		Wait(4.0);
		UseRecorder(TEXT("стоп"), [] { return GetRecorder()->GetPlayPart(); });
		Check(TEXT("Записът се слуша с телефона в ръка"), [] { return GetHero()->GetHeldItem()->IsHolding() && GetHero()->GetHeldItem()->GetRaise() >= 1.f; });
		WalkTo(TEXT("средата на радиорубката"), [] { return FVector(2340.0, 0.0, 100.0); }, 10.f);
	}

	/** Таблото до вратата на реактора. Думата е тази, която тестът сам е разчел. */
	void OpenReactorDoor()
	{
		const auto Reader = [] { return GetLock()->GetReaderPart(); };
		const auto UsePart = [this](const FString& Name, TFunction<UPrimitiveComponent*()> Get)
		{
			Use(Name, [Get] { return Get()->Bounds.Origin; }, [Get](UPrimitiveComponent* Part) { return Part == Get(); });
		};
		WalkTo(TEXT("таблото на реактора"), [] { return FVector(-1585.0, -88.0, 100.0); }, 10.f);
		Do(TEXT("поглед към таблото"), [] { AimAt(GetLock()->GetActorLocation() + FVector(0.0, 0.0, 4.0)); });
		RaisePhone();
		TakeShot(TEXT("77_lock"));
		UsePart(TEXT("четеца"), Reader);
		Check(TEXT("Картата е приета, вратата още е заключена"), [] { return GetLock()->HasCard() && GetReactorDoor()->IsLocked(); });
		for (const TCHAR Letter : FString(TEXT("NEMO")))
		{
			UsePart(FString(TEXT("буква ")) + Letter, [Letter] { return GetLock()->GetKeyPart(Letter - TEXT('A')); });
		}
		Wait(0.6);
		Check(TEXT("Грешната дума не отваря"), [] { return GetLock()->IsShowingError() && GetReactorDoor()->IsLocked(); });
		TakeShot(TEXT("78_lock_wrong"));
		Add(TEXT("таблото пак приема"), [](double) { return !GetLock()->IsShowingError(); }, 5.0);
		for (int32 Index = 0; Index < 4; ++Index)
		{
			UsePart(FString::Printf(TEXT("буква %d от думата"), Index + 1), [this, Index] { return GetLock()->GetKeyPart((PhoneWord.IsValidIndex(Index) ? PhoneWord[Index] : TEXT('A')) - TEXT('A')); });
		}
		Wait(0.7);
		Check(TEXT("Думата е приета"), [] { return GetLock()->IsSolved(); });
		Check(TEXT("Таблото се ползва и с телефона в ръка"), [] { return !HasItem(TEXT("DA_Phone")) || GetHero()->GetHeldItem()->IsHolding(); });
		Do(TEXT("поглед към таблото"), [] { AimAt(GetLock()->GetActorLocation() + FVector(0.0, 30.0, 4.0)); });
		Wait(0.4);
		TakeShot(TEXT("79_lock_open"));
		Add(TEXT("вратата на реактора се отваря сама"), [](double) { return GetReactorDoor()->IsFullyOpen(); }, 8.0);
	}

	/** От радиорубката по обходния проход и през ракетния отсек до пътеката към реактора. */
	void WalkToMissileRoom()
	{
		Do(TEXT("начало на прохода"), [this] { bBypassPart = true; });
		WalkTo(TEXT("тамбура"), [] { return FVector(2570.0, 0.0, 100.0); }, 15.f);
		Check(TEXT("В тамбура играта продължава"), [] { return GetPhase() == EGamePhase::Playing && GetCountdown()->IsRunning() && !GetPlayer()->GetScreen(); });
		Do(TEXT("поглед към торпедния отсек"), [] { AimAt(FVector(2740.0, 0.0, 140.0)); });
		Wait(0.6);
		TakeShot(TEXT("70_vestibule"));
		WalkTo(TEXT("запечатаната врата"), [] { return FVector(2740.0, 0.0, 100.0); }, 75.f);
		Use(TEXT("запечатаната врата"), [] { return FVector(2752.0, 0.0, 130.0); }, [](UPrimitiveComponent* Part) { return Part->GetOwner()->IsA<AHingedDoor>(); });
		Check(TEXT("Торпедният отсек е запечатан"), [] { return FindActor<AHingedDoor>([](AHingedDoor& D) { return D.GetActorLocation().X > 2700.0 && D.IsLocked() && !D.IsOpen(); }) != nullptr; });
		WalkTo(TEXT("средата на тамбура"), [] { return FVector(2570.0, 0.0, 100.0); }, 12.f);
		WalkTo(TEXT("завоя"), [] { return FVector(2570.0, 430.0, 100.0); }, 15.f);
		Do(TEXT("поглед към кърмата"), [] { AimAt(FVector(1500.0, 430.0, 130.0)); });
		Wait(0.6);
		TakeShot(TEXT("71_bypass"));
		WalkTo(TEXT("средата на прохода"), [] { return FVector(1250.0, 430.0, 100.0); }, 15.f);
		TakeShot(TEXT("72_bypass_middle"));
		WalkTo(TEXT("вратата на ракетния отсек"), [] { return FVector(-434.0, 430.0, 100.0); }, 85.f);
		TakeShot(TEXT("73_missile_door"));
		Use(TEXT("вратата на ракетния отсек"), [] { return FVector(-446.0, 430.0, 130.0); }, [](UPrimitiveComponent* Part) { return Part->GetOwner() == GetMissileDoor(); });
		Wait(3.2);
		Check(TEXT("Вратата на ракетния отсек се отваря"), [] { return GetMissileDoor()->IsFullyOpen(); });
		// Вратата не затиска играча: чака го да се дръпне.
		WalkTo(TEXT("пътя на вратата"), [] { return FVector(-530.0, 425.0, 100.0); }, 8.f);
		Use(TEXT("отворената врата"), [] { return FVector(-505.0, 470.0, 130.0); }, [](UPrimitiveComponent* Part) { return Part->GetOwner() == GetMissileDoor(); });
		Do(TEXT("място до вратата"), [this] { SavedPlace = GetHero()->GetActorLocation(); });
		Wait(3.5);
		TakeShot(TEXT("73b_door_waits"));
		Check(TEXT("Вратата е спряла пред играча"), [this] { return !GetMissileDoor()->IsFullyClosed() && !GetMissileDoor()->IsFullyOpen() && FVector::Dist2D(SavedPlace, GetHero()->GetActorLocation()) < 6.0; });
		WalkTo(TEXT("ракетния отсек"), [] { return FVector(-640.0, 420.0, 100.0); }, 15.f);
		Wait(3.2);
		Check(TEXT("После вратата се затваря докрай"), [] { return GetMissileDoor()->IsFullyClosed(); });
		// Ако нещо го извади от нивото, играчът се връща.
		Do(TEXT("падане извън нивото"), [this] { SavedPlace = GetHero()->GetActorLocation(); GetHero()->SetActorLocation(SavedPlace - FVector(0.0, 0.0, 700.0), false, nullptr, ETeleportType::TeleportPhysics); });
		Wait(0.6);
		Check(TEXT("Играчът е върнат на пода"), [this] { return FVector::Dist(SavedPlace, GetHero()->GetActorLocation()) < 260.0 && FMath::Abs(GetHero()->GetActorLocation().Z - 90.0) < 5.0; });
		Do(TEXT("поглед към шахтите"), [] { AimAt(FVector(-1150.0, 100.0, 120.0)); });
		Wait(0.8);
		TakeShot(TEXT("74_missile_room"));
		WalkTo(TEXT("между шахтите"), [] { return FVector(-1000.0, 430.0, 100.0); }, 15.f);
		WalkTo(TEXT("решетката"), [] { return FVector(-1000.0, -235.0, 100.0); }, 15.f);
		Do(TEXT("поглед към пулта"), [] { AimAt(FVector(-1000.0, -470.0, 110.0)); });
		Wait(0.6);
		TakeShot(TEXT("75_console"));
		Use(TEXT("вратата на решетката"), [] { return FVector(-970.0, -300.0, 104.0); }, [](UPrimitiveComponent* Part) { return Part->GetOwner() == GetGrilleDoor(); });
		Wait(0.4);
		Check(TEXT("Решетката към пулта е заключена"), [] { return GetGrilleDoor()->IsLocked() && !GetGrilleDoor()->IsOpen(); });
		Check(TEXT("В ракетния отсек свети аварийно"), []
		{
			int32 Red = 0;
			for (ANereyLamp* Lamp : TActorRange<ANereyLamp>(GetGameWorld()))
			{
				Red += Lamp->GetActorLocation().X < -464.0 && Lamp->GetActorLocation().X > -1660.0 && Lamp->GetActorLocation().Z > 0.0 && Lamp->IsEmergency() && Lamp->GetBrightness() == 1.f ? 1 : 0;
			}
			return Red == 5;
		});
		WalkTo(TEXT("мястото до решетката"), [] { return FVector(-1070.0, -232.0, 100.0); }, 8.f);
		Do(TEXT("поглед към помощник-капитана"), [] { AimAt(FVector(-1500.0, -400.0, 20.0)); });
		Wait(0.6);
		TakeShot(TEXT("75b_officer"));
		WalkTo(TEXT("мястото пред решетката"), [] { return FVector(-1000.0, -225.0, 100.0); }, 10.f);
		WalkTo(TEXT("пътеката"), [] { return FVector(-1000.0, 0.0, 100.0); }, 15.f);
	}

	/** От ракетния отсек през вратата на реактора до пулта. */
	void EnterReactor()
	{
		WalkTo(TEXT("края на пътеката"), [] { return FVector(-1400.0, 0.0, 100.0); }, 15.f);
		Do(TEXT("поглед към реактора"), [] { AimAt(FVector(-1660.0, 0.0, 130.0)); });
		Wait(0.6);
		TakeShot(TEXT("76_reactor_door"));
		Check(TEXT("Кодът 725 не отключва реактора, а прототипът продължава"), [] { return GetReactorDoor() && GetReactorDoor()->IsLocked() && GetPhase() == EGamePhase::Playing; });
		Do(TEXT("край на прохода"), [this] { bBypassPart = false; });
		WalkTo(TEXT("вратата на реактора"), [] { return FVector(-1665.0, 0.0, 100.0); }, 80.f);
		Use(TEXT("вратата на реактора"), [] { return FVector(-1672.0, 0.0, 130.0); }, [](UPrimitiveComponent* Part) { return Part->GetOwner() == GetReactorDoor(); });
		Wait(0.4);
		Check(TEXT("Вратата на реактора е заключена"), [] { return GetReactorDoor()->IsLocked() && !GetReactorDoor()->IsOpen(); });
		OpenReactorDoor();
		WalkTo(TEXT("мястото пред вратата"), [] { return FVector(-1560.0, 0.0, 100.0); }, 10.f);
	}

	void Lever(const FString& Name, bool bUp, int32 Expected)
	{
		const int32 Index = Name == TEXT("А") ? 0 : Name == TEXT("Б") ? 1 : 2;
		const auto Grip = [Index, bUp] { return GetReactor()->GetGripPart(Index, bUp); };
		Use(FString::Printf(TEXT("лост %s %s"), *Name, bUp ? TEXT("нагоре") : TEXT("надолу")), [Grip] { return Grip()->Bounds.Origin; }, [Grip](UPrimitiveComponent* Part) { return Part == Grip(); });
		Add(FString::Printf(TEXT("Лост %s отива на %d"), *Name, Expected), [this, Index, Expected](double)
		{
			if (GetHero()->GetWatch()->IsHolding(GetReactor()->GetLeverPivot(Index)))
			{
				CheckReach();
			}
			return GetReactor()->GetLever(Index) == Expected;
		}, 3.0);
		Check(TEXT("Лостът е преместен от ръката"), [Index] { return GetHero()->GetWatch()->IsHolding(GetReactor()->GetLeverPivot(Index)); });
	}

	/** Ръката не минава през пулта, стените и стъклото, а дръжката е в дланта. */
	void CheckReach()
	{
		const UWristWatchComponent* Arm = GetHero()->GetWatch();
		const FCollisionQueryParams Params(NAME_None, true, GetHero());
		for (float Along = 4.f; Along < 70.f; Along += 6.f)
		{
			FHitResult Hit;
			if (GetGameWorld()->SweepSingleByChannel(Hit, Arm->GetReachPoint(Along), Arm->GetReachPoint(Along + 6.f), FQuat::Identity, ECC_Camera, FCollisionShape::MakeSphere(2.4f), Params) && !Hit.GetComponent()->IsA<UBoxComponent>())
			{
				Test->AddError(FString::Printf(TEXT("Ръката минава през %s на %.0f см от дръжката"), *GetNameSafe(Hit.GetComponent()), Along));
				return;
			}
		}
	}

	void LookAtConsole()
	{
		Do(TEXT("поглед към уредите"), [] { AimAt(FVector(-2085.0, 0.0, 118.0)); });
		Wait(0.4);
	}

	/** Загадка 5 с E върху лостовете. bHints: чете и трите подсказки от часовника. */
	void PlayPuzzle5(bool bHints)
	{
		const auto Says = [](const TCHAR* Text) { return [Text] { return GetReactor()->GetShownText().ToString().Contains(Text); }; };
		Do(TEXT("начало на реактора"), [this] { bReactorPart = true; });
		WalkTo(TEXT("контролната зала"), [] { return FVector(-1800.0, 0.0, 100.0); }, 15.f);
		Check(TEXT("В контролната зала играта продължава"), [] { return GetPhase() == EGamePhase::Playing && GetCountdown()->IsRunning() && !GetPlayer()->GetScreen(); });
		Do(TEXT("поглед към прозореца"), [] { AimAt(FVector(-2100.0, 0.0, 135.0)); });
		Wait(0.8);
		TakeShot(TEXT("80_reactor_room"));
		Check(TEXT("При реактора свети само аварийно"), []
		{
			int32 Red = 0;
			for (ANereyLamp* Lamp : TActorRange<ANereyLamp>(GetGameWorld()))
			{
				if (Lamp->GetActorLocation().X < -1690.0)
				{
					if (Lamp->GetBrightness() != (Lamp->IsEmergency() ? 1.f : 0.f))
					{
						return false;
					}
					Red += Lamp->IsEmergency() ? 1 : 0;
				}
			}
			return Red == 7;
		});
		WalkTo(TEXT("пулта"), [] { return FVector(-2100.0, 0.0, 100.0); }, 60.f);
		Check(TEXT("Пултът спира играча"), [] { return GetHero()->GetActorLocation().X > -2005.0 && GetHero()->GetActorLocation().X < -1990.0; });
		LookAtConsole();
		Wait(0.6);
		TakeShot(TEXT("81_console"));
		Check(TEXT("Екранът казва, че няма захранване"), Says(TEXT("РЕАКТОРЪТ Е В АВАРИЕН РЕЖИМ")));
		Do(TEXT("поглед към лостовете"), [] { AimAt(FVector(-2060.0, 0.0, 88.0)); });
		Wait(0.6);
		TakeShot(TEXT("82_levers"));
		if (bHints)
		{
			Do(TEXT("минават 7 минути"), [] { GetCountdown()->AdvanceBy(421.0); });
			for (const TCHAR* Text : { TEXT("Първо нагласи мощността"), TEXT("Пръти на 4, охлаждане на 4"), TEXT("В на 3") })
			{
				Tap(EKeys::H);
				Wait(1.0);
				Check(FString(TEXT("Подсказката се чете: ")) + Text, [Text] { return GetHero()->GetWatch()->GetShownMessage().ToString().Contains(Text) && GetHero()->GetWatch()->GetScreenWidget()->DoesMessageFit(); });
			}
			TakeShot(TEXT("83_hint"));
			Tap(EKeys::Tab);
			Wait(1.0);
		}

		// Ръката: посяга, стиска и мести. Снима се и по средата.
		Do(TEXT("поглед към лост Б"), [] { AimAt(GetReactor()->GetGripPart(1, false)->Bounds.Origin); });
		Wait(0.3);
		Do(TEXT("натиска E"), [] { SendKey(EKeys::E, IE_Pressed); });
		Wait(0.2);
		TakeShot(TEXT("83b_reaching"));
		Do(TEXT("пуска E"), [] { SendKey(EKeys::E, IE_Released); });
		Add(TEXT("ръката стиска"), [](double) { return GetHero()->GetWatch()->IsHolding(GetReactor()->GetLeverPivot(1)); }, 2.0);
		TakeShot(TEXT("83c_holding_b"));
		Add(TEXT("Б е на 0"), [](double) { return GetReactor()->GetLever(1) == 0; }, 2.0);
		Add(TEXT("ръката се прибира сама"), [](double) { return GetHero()->GetWatch()->GetGrip() <= 0.f; }, 4.0);

		// Прегряване: А 4, Б 0.
		Lever(TEXT("А"), true, 2);
		Lever(TEXT("А"), true, 3);
		Lever(TEXT("А"), true, 4);
		TakeShot(TEXT("83d_holding_a"));
		LookAtConsole();
		Add(TEXT("аварийно спиране"), [](double) { return GetReactor()->IsBlocked(); }, 5.0);
		Wait(0.8);
		TakeShot(TEXT("84_shutdown"));
		Check(TEXT("Лостовете са в началото, играчът е жив"), [] { return GetReactor()->GetLever(0) == 1 && GetReactor()->GetLever(1) == 1 && GetReactor()->GetLever(2) == 0 && GetPhase() == EGamePhase::Playing; });
		Use(TEXT("блокиран лост"), [] { return GetReactor()->GetGripPart(0, true)->Bounds.Origin; }, [](UPrimitiveComponent* Part) { return Part == GetReactor()->GetGripPart(0, true); });
		Check(TEXT("Блокираният лост не мърда"), [] { return GetReactor()->IsBlocked() && GetReactor()->GetLever(0) == 1; });
		Add(TEXT("лостовете се освобождават"), [](double) { return !GetReactor()->IsBlocked(); }, 12.0);

		for (int32 Position = 2; Position <= 4; ++Position)
		{
			Lever(TEXT("Б"), true, Position);
			Lever(TEXT("А"), true, Position);
		}
		for (int32 Position = 1; Position <= 3; ++Position)
		{
			Lever(TEXT("В"), true, Position);
		}
		TakeShot(TEXT("83e_holding_v"));
		LookAtConsole();
		Add(TEXT("всичко е в зелено"), [](double) { return GetReactor()->IsGreen() && GetReactor()->GetHold().Held > 5.f; }, 12.0);
		TakeShot(TEXT("85_holding"));
		Tap(EKeys::Escape);
		Wait(0.3);
		Do(TEXT("броенето при пауза"), [this] { Farthest = GetReactor()->GetHold().Held; });
		Wait(1.5);
		Check(TEXT("Паузата на играта спира и броенето"), [this] { return GetPlayer()->GetScreen() && GetReactor()->GetHold().Held == static_cast<float>(Farthest); });
		Do(TEXT("Esc затваря паузата"), [] { FSlateApplication::Get().ProcessKeyDownEvent(FKeyEvent(EKeys::Escape, FModifierKeysState(), 0, false, 0, 0)); });
		Wait(0.3);
		Add(TEXT("клапанът отказва"), [](double) { return GetReactor()->GetHold().bFault; }, 16.0);
		Check(TEXT("Отказът е на 15-ата секунда"), [] { return FMath::IsNearlyEqual(GetReactor()->GetHold().Held, 15.f, 0.2f); });
		Wait(2.0);
		Check(TEXT("Броенето е на пауза, а екранът казва отказа"), [] { const FString Text = GetReactor()->GetShownText().ToString(); return Text.Contains(TEXT("ОТКАЗ НА КЛАПАН: НАЛЯГАНЕ +20")) && Text.Contains(TEXT("ПАУЗА")); });
		TakeShot(TEXT("86_valve_fault"));
		Lever(TEXT("В"), true, 4);
		Lever(TEXT("В"), true, 5);
		LookAtConsole();
		Add(TEXT("пак е в зелено"), [](double) { return GetReactor()->IsGreen(); }, 5.0);
		Check(TEXT("Броенето продължава от 15, без нулиране"), [] { return GetReactor()->GetHold().Held > 14.9f && !GetReactor()->IsSolved() && GetGrilleDoor()->IsLocked(); });
		Add(TEXT("реакторът тръгва"), [](double) { return GetReactor()->IsSolved(); }, 18.0);
		Do(TEXT("проверка на реда"), [this] { SavedClock = FPlatformTime::Seconds(); });
		Check(TEXT("Историята е на загадка 5 и има запис"), [] { return GetGameWorld()->GetSubsystem<UStorySubsystem>()->GetProgress() == 5 && GetSaves()->GetLastSlot().EndsWith(TEXT("_5")) && GetSaves()->GetSecondsSinceSave() < 2.0; });
		Wait(2.0);
		TakeShot(TEXT("87_power_near"));
		Check(TEXT("Светва се поред: тук вече да, в ракетния отсек още не"), []
		{
			const ANereyLamp* Far = FindActor<ANereyLamp>([](ANereyLamp& L) { return !L.IsEmergency() && L.GetActorLocation().Z > 0.0 && L.GetActorLocation().X > -1600.0 && L.GetActorLocation().X < -464.0 && L.GetBrightness() > 0.f; });
			const ANereyLamp* Near = FindActor<ANereyLamp>([](ANereyLamp& L) { return !L.IsEmergency() && L.GetActorLocation().X < -1690.0 && L.GetBrightness() > 0.f; });
			return Near && !Far;
		});
		Add(TEXT("съобщението на ЦЕРБЕР"), [](double) { return GetHero()->GetWatch()->IsRaised() && GetHero()->GetWatch()->GetShownMessage().ToString().Contains(TEXT("ОТКРИТА НЕРАЗРЕШЕНА ДЕЙНОСТ")); }, 8.0);
		Wait(1.2);
		Check(TEXT("Съобщението се побира"), [] { return GetHero()->GetWatch()->GetScreenWidget()->DoesMessageFit(); });
		TakeShot(TEXT("88_cerberus_message"));
		Tap(EKeys::Tab);
		Wait(3.0);
		LookAtConsole();
		TakeShot(TEXT("89_solved"));
		CheckReactorPower();
		Do(TEXT("край на реактора"), [this] { bReactorPart = false; });
	}

	/** След загадка 5: светло е, решетката е отворена. */
	void CheckReactorPower()
	{
		Check(TEXT("При реактора и в ракетния отсек има ток, а червените лампи са угасени"), []
		{
			return !FindActor<ANereyLamp>([](ANereyLamp& L) { return L.GetActorLocation().X < -464.0 && L.GetActorLocation().Z > -100.0 && L.GetBrightness() != (L.IsEmergency() ? 0.f : 1.f); });
		});
		Check(TEXT("Решетката към ракетния пулт се е отворила"), [] { return !GetGrilleDoor()->IsLocked() && GetGrilleDoor()->IsFullyOpen(); });
	}

	/** Обратно в осветения ракетен отсек и през решетката до пулта. */
	void WalkToTheConsole()
	{
		WalkTo(TEXT("изхода на реактора"), [] { return FVector(-1800.0, 0.0, 100.0); }, 15.f);
		WalkTo(TEXT("ракетния отсек"), [] { return FVector(-1560.0, 0.0, 100.0); }, 15.f);
		Do(TEXT("поглед към шахтите"), [] { AimAt(FVector(-900.0, 60.0, 120.0)); });
		Wait(1.0);
		TakeShot(TEXT("90_missile_lit"));
		WalkTo(TEXT("пътеката"), [] { return FVector(-1000.0, 0.0, 100.0); }, 15.f);
		WalkTo(TEXT("мястото пред решетката"), [] { return FVector(-1000.0, -200.0, 100.0); }, 12.f);
		Do(TEXT("поглед към пулта"), [] { AimAt(FVector(-1000.0, -470.0, 110.0)); });
		Wait(0.6);
		TakeShot(TEXT("91_grille_open"));
		Check(TEXT("Пред решетката играта още върви"), [] { return GetPhase() == EGamePhase::Playing; });
	}

	void Choose(const TCHAR* AssetName)
	{
		Add(FString(TEXT("избор на ")) + AssetName, [AssetName](double)
		{
			if (GetNameSafe(GetHero()->GetInventory()->GetSelected()) == AssetName)
			{
				return true;
			}
			SendKey(EKeys::MouseWheelAxis, IE_Axis, -1.f);
			return false;
		}, 5.0);
	}

	/** Гледа към ключалката и натиска E, без да го пуска. */
	void HoldKey(int32 Lock)
	{
		Do(TEXT("поглед към ключа"), [Lock] { AimAt(GetLaunch()->GetLockPart(Lock)->Bounds.Origin); });
		Wait(0.25);
		Check(TEXT("Ключалката е под мерника"), [Lock] { return GetHero()->GetInteraction()->GetFocusedPart() == GetLaunch()->GetLockPart(Lock); });
		Do(TEXT("държи E"), [] { SendKey(EKeys::E, IE_Pressed); });
		Add(TEXT("ръката държи дръжката"), [](double) { return GetHero()->GetWatch()->GetGrip() >= 1.f; }, 2.0);
		Check(TEXT("Стисната е точно тази дръжка"), [Lock] { return GetHero()->GetWatch()->IsHolding(GetLaunch()->GetKeyPivot(Lock)); });
		Do(TEXT("ръката и пултът"), [this] { CheckLaunchReach(); });
	}

	/** Ръкавът и предмишницата не минават през пулта, решетката и стените. */
	void CheckLaunchReach()
	{
		for (float Along = 16.f; Along <= 40.f; Along += 6.f)
		{
			const FVector Point = GetHero()->GetWatch()->GetReachPoint(Along);
			FHitResult Hit;
			FCollisionQueryParams Params(NAME_None, true, GetHero());
			const bool bHit = GetGameWorld()->OverlapBlockingTestByChannel(Point, FQuat::Identity, ECC_Visibility, FCollisionShape::MakeSphere(2.f), Params);
			Test->TestFalse(FString::Printf(TEXT("Ръката не минава през нищо на %.0f см от дръжката"), Along), bHit);
		}
	}

	void ReleaseKey()
	{
		Do(TEXT("пуска E"), [] { SendKey(EKeys::E, IE_Released); });
	}

	void UseLock(int32 Lock)
	{
		Use(FString::Printf(TEXT("ключалка %d"), Lock + 1), [Lock] { return GetLaunch()->GetLockPart(Lock)->Bounds.Origin; }, [Lock](UPrimitiveComponent* Part) { return Part == GetLaunch()->GetLockPart(Lock); });
	}

	void UseSwitch(int32 Missile)
	{
		Use(FString::Printf(TEXT("ракета %d"), Missile), [Missile] { return GetLaunch()->GetSwitchPart(Missile)->GetComponentLocation(); }, [Missile](UPrimitiveComponent* Part) { return Part == GetLaunch()->GetSwitchPart(Missile); });
		Add(TEXT("ръката мести превключвателя"), [](double) { return !GetLaunch()->IsHandBusy(); }, 2.0);
	}

	/** Загадка 6 от пътеката пред решетката до люка, с всички грешки по пътя. */
	void PlayPuzzle6()
	{
		const auto Says = [](const TCHAR* Text) { return [Text] { return GetLaunch()->GetShownText().ToString().Contains(Text); }; };
		Do(TEXT("начало на ракетния пулт"), [this] { bMissilePart = true; });
		Do(TEXT("поглед нагоре"), [] { AimAt(FVector(-1200.0, 60.0, 420.0)); });
		Wait(0.8);
		TakeShot(TEXT("b0_shafts"));
		Check(TEXT("Отсекът бръмчи и кънти"), [] { return FindActor<AMissileHall>([](AMissileHall& H) { return H.IsEchoing() && (H.IsHumming() || !FApp::CanEverRenderAudio()); }) != nullptr; });
		Check(TEXT("Ключ 1 е у играча, а пултът има ток"), [] { return HasItem(TEXT("DA_Key_1")) && GetLaunch()->HasPower(); });

		// Помощник-капитанът: в дъното, откъм реактора.
		WalkTo(TEXT("пътеката"), [] { return FVector(-1000.0, 0.0, 100.0); }, 15.f);
		WalkTo(TEXT("края на пътеката"), [] { return FVector(-1550.0, 0.0, 100.0); }, 15.f);
		WalkTo(TEXT("помощник-капитана"), [] { return FVector(-1515.0, -340.0, 100.0); }, 12.f);
		PickUp(TEXT("DA_Locker_Tag"), TEXT("b1_officer"), 1000.f);
		// Сандъкът с каиша и отвертката е от другата страна.
		WalkTo(TEXT("обратно"), [] { return FVector(-1550.0, 0.0, 100.0); }, 15.f);
		WalkTo(TEXT("сандъка"), [] { return FVector(-1560.0, 390.0, 100.0); }, 15.f);
		PickUp(TEXT("DA_Strap"), TEXT("b2_crate"), 1000.f);
		PickUp(TEXT("DA_Long_Screwdriver"), nullptr, 1000.f);
		WalkTo(TEXT("пътеката по борда"), [] { return FVector(-1000.0, 400.0, 100.0); }, 15.f);
		WalkTo(TEXT("края на борда"), [] { return FVector(-600.0, 400.0, 100.0); }, 15.f);
		WalkTo(TEXT("шкафовете"), [] { return FVector(-600.0, -340.0, 100.0); }, 15.f);
		Do(TEXT("поглед към шкафовете"), [] { AimAt(FVector(-509.0, -370.0, 110.0)); });
		Wait(0.5);
		TakeShot(TEXT("b3_lockers"));
		Use(TEXT("шкаф 3"), [] { return FVector(-509.0, -390.0, 110.0); }, [](UPrimitiveComponent* Part) { return Part->GetOwner() == GetLocker(3); });
		Wait(0.3);
		Check(TEXT("Шкаф 3 не се отваря с ключа за 4"), [] { return GetLocker(3)->IsLocked() && GetLocker(3)->IsFullyClosed(); });
		Use(TEXT("шкаф 4"), [] { return FVector(-509.0, -350.0, 110.0); }, [](UPrimitiveComponent* Part) { return Part->GetOwner() == GetLocker(4); });
		Wait(1.2);
		Check(TEXT("Отваря се само шкаф 4"), []
		{
			int32 Open = 0;
			for (int32 Number = 1; Number <= 6; ++Number) { Open += GetLocker(Number)->IsFullyOpen() ? 1 : 0; }
			return Open == 1 && GetLocker(4)->IsFullyOpen();
		});
		PickUp(TEXT("DA_Key_2"), TEXT("b4_locker_4"), 1000.f);
		PickUp(TEXT("DA_Officer_Note"), nullptr, 1000.f);
		Wait(0.4);
		Check(TEXT("Бележката"), [] { return GetPlayer()->GetDocument() && GetPlayer()->GetDocument()->GetBody().ToString() == TEXT("Затова винаги сме двама."); });
		TakeShot(TEXT("b5_note"));
		Tap(EKeys::E);
		WalkTo(TEXT("койката"), [] { return FVector(-690.0, -385.0, 100.0); }, 12.f);
		PickUp(TEXT("DA_Bunk_Spring"), TEXT("b6_bunk"), 1000.f);

		// През решетката до ключ 1.
		WalkTo(TEXT("покрай койката"), [] { return FVector(-600.0, -340.0, 100.0); }, 12.f);
		WalkTo(TEXT("покрай шахтата"), [] { return FVector(-620.0, 0.0, 100.0); }, 12.f);
		WalkTo(TEXT("пътеката"), [] { return FVector(-990.0, 0.0, 100.0); }, 12.f);
		WalkTo(TEXT("зад решетката"), [] { return FVector(-990.0, -365.0, 100.0); }, 12.f);
		Check(TEXT("При пулта играта продължава"), [] { return GetPhase() == EGamePhase::Playing && GetCountdown()->IsRunning(); });
		Do(TEXT("поглед към екрана"), [] { AimAt(FVector(-1120.0, -476.0, 135.0)); });
		Wait(0.6);
		TakeShot(TEXT("b7_console"));
		WalkTo(TEXT("ключ 1"), [] { return FVector(-1270.0, -372.0, 100.0); }, 10.f);
		UseLock(0);
		Check(TEXT("Ключ 1 е в пулта"), [] { return GetLaunch()->HasKey(0) && !HasItem(TEXT("DA_Key_1")); });
		Choose(TEXT("DA_Locker_Tag"));
		HoldKey(0);
		Wait(1.0);
		Check(TEXT("Само с един ключ: чака се вторият"), Says(TEXT("ЧАКА СЕ")));
		TakeShot(TEXT("b8_one_key"));
		ReleaseKey();
		Wait(0.8);
		Check(TEXT("Пуснатият ключ се връща"), [] { return !GetLaunch()->IsTurned(0); });
		for (const TCHAR* Wrong : { TEXT("DA_Strap"), TEXT("DA_Long_Screwdriver") })
		{
			Choose(Wrong);
			UseLock(0);
			Wait(0.75);
			TakeShot(FCString::Strcmp(Wrong, TEXT("DA_Strap")) == 0 ? TEXT("b9_strap_hand") : TEXT("b9_screwdriver_hand"));
			Add(TEXT("ключът се завърта"), [](double) { return GetLaunch()->IsTurned(0); }, 4.0);
			Wait(0.6);
			Check(TEXT("Предметът държи за малко"), [Wrong] { return GetLaunch()->GetHolder() != EKeyHolder::None && !HasItem(Wrong); });
			TakeShot(FCString::Strcmp(Wrong, TEXT("DA_Strap")) == 0 ? TEXT("b9_strap") : TEXT("b9_screwdriver"));
			Wait(3.0);
			Check(TEXT("После пуска и е пак в инвентара"), [Wrong] { return GetLaunch()->GetHolder() == EKeyHolder::None && HasItem(Wrong) && !GetLaunch()->IsTurned(0); });
		}
		Choose(TEXT("DA_Bunk_Spring"));
		UseLock(0);
		Wait(0.65);
		Check(TEXT("Ръката носи пружината"), [] { return GetHero()->GetWatch()->IsHolding(GetLaunch()->GetHook()) || GetHero()->GetWatch()->IsHolding(GetLaunch()->GetKeyPivot(0)); });
		TakeShot(TEXT("b10_spring_carry"));
		Add(TEXT("ключът се завърта"), [](double) { return GetLaunch()->IsTurned(0); }, 4.0);
		TakeShot(TEXT("b10_spring_turn"));
		Wait(1.6);
		Check(TEXT("Пружината държи ключа"), [] { return GetLaunch()->IsTurned(0) && GetLaunch()->GetHolder() == EKeyHolder::Spring; });
		TakeShot(TEXT("b10_spring"));
		WalkTo(TEXT("ключ 2"), [] { return FVector(-890.0, -372.0, 100.0); }, 10.f);
		UseLock(1);
		HoldKey(1);
		Wait(1.2);
		TakeShot(TEXT("b11_two_keys"));
		Add(TEXT("пултът се отключва"), [](double) { return GetLaunch()->GetLaunchLock().IsOpen(); }, 4.0);
		ReleaseKey();

		// Времето изтича веднъж.
		Do(TEXT("чака 60-те секунди"), [this] { SavedClock = FPlatformTime::Seconds(); });
		Add(TEXT("времето изтича"), [](double) { return !GetLaunch()->GetLaunchLock().IsOpen(); }, 63.0);
		Check(TEXT("Били са 60 секунди, а пружината стои"), [this] { return FMath::IsNearlyEqual(FPlatformTime::Seconds() - SavedClock, 60.0, 1.5) && GetLaunch()->IsTurned(0); });
		HoldKey(1);
		Add(TEXT("пак се отключва само с ключ 2"), [](double) { return GetLaunch()->GetLaunchLock().IsOpen(); }, 5.0);
		ReleaseKey();

		WalkTo(TEXT("клавиатурата"), [] { return FVector(-1060.0, -372.0, 100.0); }, 10.f);
		const auto Pad = [] { return static_cast<ACodePad*>(GetLaunch()); };
		EnterCode(TEXT("572"), Pad);
		Wait(0.5);
		Check(TEXT("Грешният код блокира"), [] { return GetLaunch()->IsShowingError(); });
		TakeShot(TEXT("b12_wrong_code"));
		Add(TEXT("освобождава се за 5 секунди"), [](double) { return !GetLaunch()->IsShowingError(); }, 5.5);
		EnterCode(TEXT("725"), Pad);
		Wait(0.6);
		Check(TEXT("725 е приет"), [] { return GetLaunch()->IsCodeAccepted() && !GetLaunch()->IsSolved(); });
		WalkTo(TEXT("превключвателите"), [] { return FVector(-990.0, -372.0, 100.0); }, 8.f);
		Wait(0.4);
		for (const int32 Missile : { 3, 1, 4, 2 })
		{
			UseSwitch(Missile);
		}
		Check(TEXT("Редът на изстрелване не ги спира: всички се връщат"), [] { return !GetLaunch()->IsSolved() && GetLaunch()->GetOrder().IsEmpty(); });
		UseSwitch(2);
		TakeShot(TEXT("b13_switch_hand"));
		UseSwitch(4);
		TakeShot(TEXT("b13_switches"));
		UseSwitch(1);
		UseSwitch(3);
		Check(TEXT("Изстрелването е спряно"), [] { return GetLaunch()->IsSolved() && GetGameWorld()->GetSubsystem<UStorySubsystem>()->IsLaunchStopped(); });
		Check(TEXT("Има запис след загадка 6"), [] { return GetSaves()->GetLastSlot().EndsWith(TEXT("_6")) && GetSaves()->GetSecondsSinceSave() < 2.0; });
		Wait(1.0);
		Check(TEXT("Тишина"), [] { return GetLaunch()->IsSilent(); });
		TakeShot(TEXT("b13_silence"));
		Add(TEXT("часовникът се вдига след тишината"), [](double) { return GetHero()->GetWatch()->IsRaised(); }, 4.0);
		Wait(1.2);
		Check(TEXT("Часовникът казва същото и се побира, а таймерът тече"), []
		{
			return GetHero()->GetWatch()->IsRaised() && GetHero()->GetWatch()->GetShownMessage().ToString().Contains(TEXT("РАКЕТИТЕ СА НА БОРДА"))
				&& GetHero()->GetWatch()->GetScreenWidget()->DoesMessageFit() && GetCountdown()->IsRunning() && GetPhase() == EGamePhase::Playing;
		});
		TakeShot(TEXT("b14_watch"));
		Tap(EKeys::Tab);
		Add(TEXT("люкът се отваря"), [](double) { return GetBallastHatch()->IsFullyOpen(); }, 9.0);
		Do(TEXT("поглед към екрана"), [] { AimAt(FVector(-1120.0, -476.0, 135.0)); });
		Wait(0.6);
		TakeShot(TEXT("b15_cancelled"));
		Do(TEXT("край на ракетния пулт"), [this] { bMissilePart = false; });
	}

	/** През отворения люк. */
	void ClimbDown()
	{
		WalkTo(TEXT("люка"), [] { return FVector(-1270.0, -395.0, 100.0); }, 10.f);
		Do(TEXT("поглед в люка"), [] { AimAt(FVector(-1362.0, -400.0, -20.0)); });
		Wait(0.6);
		TakeShot(TEXT("b16_hatch"));
		Check(TEXT("Преди люка играта още върви"), [] { return GetPhase() == EGamePhase::Playing; });
		Do(TEXT("тръгва към люка"), [] { AimAt(FVector(-1362.0, -400.0, 165.0)); SendKey(EKeys::W, IE_Pressed); });
		Add(TEXT("стъпил е в люка"), [](double) { return GetLadder(false)->IsClimbing(); }, 8.0);
		Do(TEXT("пусни W"), [] { SendKey(EKeys::W, IE_Released); });
		Wait(1.0);
		TakeShot(TEXT("b17_ladder"));
		Add(TEXT("слиза по стълбата"), [](double) { return !GetLadder(false)->IsClimbing(); }, 8.0);
		Wait(0.5);
		Check(TEXT("Стои на баластната палуба"), [] { return FMath::Abs(GetHero()->GetActorLocation().Z + 212.0) < 8.0 && GetPhase() == EGamePhase::Playing && !GetHero()->GetCharacterMovement()->IsFalling(); });
	}

	void UseBallast(const FString& Name, TFunction<UPrimitiveComponent*()> GetPart)
	{
		Use(Name, [GetPart] { return GetPart()->Bounds.Origin; }, [GetPart](UPrimitiveComponent* Part) { return Part == GetPart(); });
	}

	/** Избира ракета и държи лоста 3 секунди. */
	void ReleaseMissile(int32 Missile)
	{
		WalkTo(TEXT("лоста за ракетите"), [] { return FVector(-592.0, -112.0, 0.0); }, 9.f);
		Wait(0.4);
		UseBallast(FString::Printf(TEXT("бутон на ракета %d"), Missile), [Missile] { return GetBallast()->GetMissileButton(Missile); });
		Do(TEXT("поглед към лоста"), [] { AimAt(GetBallast()->GetReleaseGrip()->Bounds.Origin); });
		Wait(0.25);
		Check(TEXT("Лостът е под мерника"), [] { return GetHero()->GetInteraction()->GetFocusedPart() == GetBallast()->GetReleaseGrip(); });
		Do(TEXT("държи E"), [] { SendKey(EKeys::E, IE_Pressed); });
		Wait(1.8);
		TakeShot(TEXT("c4_lever_hand"));
		Add(TEXT("ракетата е освободена"), [Missile](double) { return GetBallast()->GetRule().Released.Contains(Missile); }, 5.0);
		Check(TEXT("Ръката е стиснала точно лоста"), [] { return GetHero()->GetWatch()->IsHolding(GetBallast()->GetReleasePivot()); });
		Do(TEXT("ръката и пултът"), [this] { CheckLaunchReach(); });
		Do(TEXT("пуска E"), [] { SendKey(EKeys::E, IE_Released); });
	}

	void WaitRelease(float Time)
	{
		Add(FString::Printf(TEXT("чака %.0f сек след освобождаването"), Time), [Time](double) { return GetBallast()->GetReleaseTime() >= Time; }, 30.0);
	}

	/** Гледа екрана и снима. */
	void ShootScreen(const TCHAR* Name)
	{
		Do(TEXT("поглед към екрана"), [] { AimAt(FVector(-489.0, 0.0, -138.0)); });
		Wait(0.35);
		TakeShot(Name);
	}

	/** Изравнява с истинските помпи. Нужното се смята в мига на стъпката. */
	void Balance()
	{
		WalkTo(TEXT("помпите"), [] { return FVector(-592.0, 111.0, 0.0); }, 9.f);
		Wait(0.4);
		for (int32 Axis = 0; Axis < 2; ++Axis)
		{
			for (int32 Step = 0; Step < FBallastRule::LiftPerMissile; ++Step)
			{
				UseBallast(TEXT("помпа"), [Axis] { return GetBallast()->GetPumpGrip(Axis, GetBallast()->GetRule().Lift[Axis] >= GetBallast()->GetRule().Pump[Axis] ? 1 : -1); });
				if (Axis == 0 && Step == 0)
				{
					TakeShot(TEXT("c9_pump_hand"));
				}
			}
		}
		Add(TEXT("наклонът е нула"), [](double) { return GetBallast()->GetRule().IsLevel() && !GetBallast()->IsPumping(); }, 10.0);
	}

	void PlayPuzzle7(const TArray<int32>& Order)
	{
		Do(TEXT("поглед към носа"), [] { AimAt(FVector(-700.0, -200.0, -170.0)); });
		Wait(0.5);
		TakeShot(TEXT("c1_ballast"));
		WalkTo(TEXT("пътеката по левия борд"), [] { return FVector(-1340.0, -342.0, 0.0); }, 10.f);
		WalkTo(TEXT("покрай шахтите"), [] { return FVector(-640.0, -342.0, 0.0); }, 12.f);
		Check(TEXT("Далеч от екрана външната сцена спи"), [] { return !GetSea()->IsAwake() || FVector::Dist(GetHero()->GetActorLocation(), GetBallast()->GetScreen()->GetActorLocation()) < 520.0; });
		WalkTo(TEXT("пулта"), [] { return FVector(-605.0, 0.0, 0.0); }, 8.f);
		Wait(0.8);
		Check(TEXT("До екрана камерата е жива"), [] { return GetBallast()->GetScreen()->IsLive() && GetSea()->IsAwake() && GetBallast()->GetScreen()->GetSignal() > 0.05f; });
		Do(TEXT("начало на баласта"), [this] { bBallastPart = true; });
		ShootScreen(TEXT("c2_console"));
		UseBallast(TEXT("копчето за камерата"), [] { return GetBallast()->GetCameraButton(); });
		Wait(0.6);
		Check(TEXT("Камерата се сменя ръчно"), [] { return GetSea()->GetCamera() == EOuterCamera::Sea; });
		ShootScreen(TEXT("c3_seabed"));
		for (int32 Index = 0; Index < Order.Num(); ++Index)
		{
			const int32 Missile = Order[Index];
			const bool bFirst = Index == 0;
			ReleaseMissile(Missile);
			Check(TEXT("Екранът сам показва палубата"), [] { return GetSea()->GetCamera() == EOuterCamera::Deck; });
			if (bFirst)
			{
				WaitRelease(3.4f);
				ShootScreen(TEXT("c4_hatch"));
				WaitRelease(6.2f);
				ShootScreen(TEXT("c5_launch"));
				WaitRelease(9.6f);
				ShootScreen(TEXT("c6_topple"));
				WaitRelease(12.5f);
				Check(TEXT("Стаята се вижда наклонена, а предметите са тръгнали"), []
				{
					const FVector Up = GetHero()->GetCamera()->GetUpVector();
					return GetGameWorld()->GetSubsystem<UHullSubsystem>()->GetTilt().Size() > 5.0 && FMath::Abs(Up.Y) + FMath::Abs(Up.X) > 0.03
						&& FindActor<ALooseItem>([](ALooseItem& Item) { return Item.GetOffset().Size() > 10.0; }) != nullptr;
				});
				Do(TEXT("поглед назад"), [] { AimAt(FVector(-1300.0, 40.0, -190.0)); });
				Wait(0.4);
				TakeShot(TEXT("c7_tilt"));
				Do(TEXT("поглед към пулта"), [] { AimAt(FVector(-489.0, 60.0, -150.0)); });
				Wait(0.4);
				TakeShot(TEXT("c7_tilt_console"));
				WaitRelease(FReleaseTimeline::SeaCamera + 0.3f);
				Check(TEXT("Екранът сам минава на дъното"), [] { return GetSea()->GetCamera() == EOuterCamera::Sea; });
				WaitRelease(20.6f);
				ShootScreen(TEXT("c8_sinking"));
				WaitRelease(24.2f);
				ShootScreen(TEXT("c9_silt"));
			}
			WaitRelease(FReleaseTimeline::Lift + 0.5f);
			const bool bLast = Index == Order.Num() - 1;
			const bool bPair = Index > 0 && Order[Index - 1] + Missile == 5;
			// Втората и четвъртата от същата страна: помпите не стигат.
			if (Index % 2 == 1 && !bPair)
			{
				Add(TEXT("аварийно изравняване"), [](double) { return GetBallast()->IsEmergency(); }, 10.0);
				ShootScreen(TEXT("c10_emergency"));
				Do(TEXT("часовник за 30-те секунди"), [this] { SavedClock = FPlatformTime::Seconds(); });
				Add(TEXT("изравнява се само"), [](double) { return !GetBallast()->IsEmergency(); }, 33.0);
				Check(TEXT("Били са 30 секунди"), [this] { return FMath::IsNearlyEqual(FPlatformTime::Seconds() - SavedClock, 29.5, 1.5) && GetBallast()->GetRule().IsLevel(); });
			}
			else
			{
				Balance();
			}
			WaitRelease(FReleaseTimeline::End);
			if (!bLast)
			{
				Check(TEXT("Има запис и по средата"), [Index] { return GetSaves()->GetLastSlot().EndsWith(TEXT("_6")) && GetSaves()->GetSecondsSinceSave() < 40.0 && GetSaves()->ListSaves()[0].Part == Index + 1; });
			}
		}
		Add(TEXT("загадка 7 е решена"), [](double) { return GetBallast()->IsSolved(); }, 3.0);
		Wait(1.2);
		Check(TEXT("Часовникът казва същото и се побира, а таймерът тече"), []
		{
			return GetHero()->GetWatch()->IsRaised() && GetHero()->GetWatch()->GetShownMessage().ToString().Contains(TEXT("ОТДАЛЕЧИ СЕ НА ПОНЕ 3 КМ"))
				&& GetHero()->GetWatch()->GetScreenWidget()->DoesMessageFit() && GetCountdown()->IsRunning() && GetPhase() == EGamePhase::Playing;
		});
		TakeShot(TEXT("c11_watch"));
		Check(TEXT("Има запис след загадка 7"), [] { return GetSaves()->GetLastSlot().EndsWith(TEXT("_7")); });
		Check(TEXT("Мостикът е отключен"), [] { return !GetBridgeHatch()->IsLocked(); });
		Tap(EKeys::Tab);
		Wait(1.0);
		ShootScreen(TEXT("c12_done"));
		Do(TEXT("край на баласта"), [this] { bBallastPart = false; });
	}

	/** Обратно нагоре и по обходния проход до люка на мостика. */
	void WalkToTheBridge()
	{
		WalkTo(TEXT("левия борд"), [] { return FVector(-640.0, -342.0, 0.0); }, 12.f);
		WalkTo(TEXT("стълбата"), [] { return FVector(-1355.0, -342.0, 0.0); }, 10.f);
		Check(TEXT("Екранът е заспал"), [] { return !GetSea()->IsAwake() && !GetBallast()->GetScreen()->IsLive(); });
		Use(TEXT("стълбата нагоре"), [] { return GetLadder(false)->GetActorLocation() + FVector(0.0, 0.0, 150.0); }, [](UPrimitiveComponent* Part) { return Part == GetLadder(false)->GetGrip(); });
		Add(TEXT("качва се"), [](double Time) { return Time > 1.0 && !GetLadder(false)->IsClimbing(); }, 12.0);
		Wait(0.5);
		Check(TEXT("Пак е в ракетния отсек"), [] { return FMath::Abs(GetHero()->GetActorLocation().Z - 90.0) < 6.0 && !GetHero()->GetCharacterMovement()->IsFalling(); });
		WalkTo(TEXT("покрай пулта"), [] { return FVector(-1000.0, -365.0, 100.0); }, 12.f);
		WalkTo(TEXT("през решетката"), [] { return FVector(-1000.0, 0.0, 100.0); }, 15.f);
		WalkTo(TEXT("десния борд"), [] { return FVector(-1000.0, 420.0, 100.0); }, 15.f);
		WalkTo(TEXT("вратата към прохода"), [] { return FVector(-610.0, 400.0, 100.0); }, 12.f);
		Use(TEXT("вратата към прохода"), [] { return FVector(-460.0, 430.0, 130.0); }, [](UPrimitiveComponent* Part) { return Part->GetOwner() == GetMissileDoor(); });
		Wait(3.4);
		WalkTo(TEXT("прага"), [] { return FVector(-560.0, 430.0, 100.0); }, 10.f);
		WalkTo(TEXT("завоя"), [] { return FVector(2570.0, 430.0, 100.0); }, 15.f);
		WalkTo(TEXT("тамбура"), [] { return FVector(2570.0, 0.0, 100.0); }, 15.f);
		ClimbToTheBridge();
	}

	void ClimbToTheBridge()
	{
		WalkTo(TEXT("стълбата към мостика"), [] { return FVector(2640.0, -20.0, 100.0); }, 10.f);
		Check(TEXT("Преди мостика играта още върви"), [] { return GetPhase() == EGamePhase::Playing && GetCountdown()->IsRunning(); });
		Do(TEXT("поглед към люка"), [] { AimAt(FVector(2675.0, -50.0, 215.0)); });
		Wait(0.5);
		TakeShot(TEXT("c13_bridge_hatch"));
		Use(TEXT("стълбата към мостика"), [] { return FVector(2675.0, -72.0, 150.0); }, [](UPrimitiveComponent* Part) { return Part == GetLadder(true)->GetGrip(); });
		Wait(2.6);
		TakeShot(TEXT("c14_bridge_open"));
		Add(TEXT("качва се"), [](double) { return !GetLadder(true)->IsClimbing(); }, 12.0);
		Wait(0.6);
		Check(TEXT("Стои на мостика, а играта продължава"), [] { return FMath::Abs(GetHero()->GetActorLocation().Z - 390.0) < 8.0 && !GetHero()->GetCharacterMovement()->IsFalling() && GetBridgeHatch()->IsOpen() && GetPhase() == EGamePhase::Playing && GetCountdown()->IsRunning(); });
		WalkTo(TEXT("покрай пулта"), [] { return FVector(2660.0, 175.0, 0.0); }, 12.f);
		WalkTo(TEXT("зад пулта"), [] { return FVector(2300.0, 175.0, 0.0); }, 12.f);
		Do(TEXT("поглед към мостика"), [] { AimAt(FVector(2600.0, -60.0, 430.0)); });
		Wait(0.8);
		TakeShot(TEXT("d1_bridge"));
		StandAtHelm();
	}

	void StandAtHelm()
	{
		WalkTo(TEXT("мястото до пулта"), [] { return FVector(2320.0, -15.0, 0.0); }, 12.f);
		WalkTo(TEXT("щурвала"), [] { return FVector(2456.0, -15.0, 0.0); }, 6.f);
		Wait(0.6);
		Check(TEXT("До пулта камерите са живи"), [] { return GetHelm()->GetScreen()->IsLive() && GetSea()->IsAwake() && GetSea()->GetCamera() >= EOuterCamera::Bow; });
	}

	/** Едно натискане на E върху част от пулта. */
	void UseHelm(const FString& Name, EHelmGrip Grip)
	{
		Use(Name, [Grip] { return GetHelm()->GetGrip(Grip)->Bounds.Origin; }, [Grip](UPrimitiveComponent* Part) { return Part == GetHelm()->GetGrip(Grip); });
		if (Grip != EHelmGrip::Camera)
		{
			Add(TEXT("ръката стиска"), [](double) { return !GetHelm()->IsReaching(); }, 3.0);
			// След заключване ръката пуска лоста и вдига часовника.
			Check(TEXT("Ръката държи точно тази дръжка"), [Grip] { return GetHelm()->IsSolved() || GetHero()->GetWatch()->IsHolding(GetHelm()->GetHandle(Grip)); });
			Do(TEXT("ръката и пултът"), [this] { if (!GetHelm()->IsSolved()) { CheckLaunchReach(); } });
		}
	}

	void ShootHelm(const TCHAR* Name)
	{
		// Между екрана с камерите и сонара.
		Do(TEXT("поглед към екраните"), [] { AimAt((GetHelm()->GetScreen()->GetActorLocation() + GetHelm()->GetSonarGlass()->GetComponentLocation()) / 2.0 + FVector(0.0, 0.0, 4.0)); });
		Wait(0.35);
		TakeShot(Name);
	}

	/** Кара с истински E: гледа щурвала или лоста и натиска, когато трябва. Свършва, когато Done е вярно. */
	void SailAlong(const FString& Name, EBoatSpeed Speed, bool bDead, TFunction<bool()> Done, double Timeout)
	{
		Add(TEXT("пътуване: ") + Name, [this, Speed, bDead, Done](double Time)
		{
			if (Time < 0.05)
			{
				LastPress = 0.0;
			}
			SendKey(EKeys::E, IE_Released);
			if (Done())
			{
				return true;
			}
			const FVoyage& Voyage = GetHelm()->GetVoyage();
			if (!Voyage.CanSteer())
			{
				return false;
			}
			const int32 Wheel = FTestPilot::ChooseWheel(Voyage, bDead ? FSeaMap::Get().Dead : FSeaMap::Get().Open);
			const EHelmGrip Grip = Voyage.Lever < Speed ? EHelmGrip::SpeedUp : Voyage.Lever > Speed ? EHelmGrip::SpeedDown : Wheel < Voyage.Wheel ? EHelmGrip::WheelLeft : EHelmGrip::WheelRight;
			const bool bNeeded = Voyage.Lever != Speed || Wheel != Voyage.Wheel;
			AimAt(GetHelm()->GetGrip(Grip)->Bounds.Origin);
			if (bNeeded && !GetHelm()->IsReaching() && Time - LastPress > 0.3 && GetHero()->GetInteraction()->GetFocusedPart() == GetHelm()->GetGrip(Grip))
			{
				LastPress = Time;
				SendKey(EKeys::E, IE_Pressed);
			}
			return false;
		}, Timeout);
	}

	static bool HasReached(double Along) { return FSeaMap::Get().Open.Project(GetHelm()->GetVoyage().Boat.Place) >= Along; }

	/** Целият път до 3 км с тази скорост, после заключване на безопасно разстояние. */
	void PlayPuzzle8(EBoatSpeed Speed, double Low, double High, bool bRecord = false)
	{
		Check(TEXT("Люкът към капсулата още е заключен"), [] { return GetCapsuleHatch()->IsLocked() && !GetHelm()->IsSolved() && GetHelm()->GetDistanceKm() < 0.05; });
		Do(TEXT("начало на пътя"), [this] { bBridgePart = true; SavedTime = GetCountdown()->GetRemainingSeconds(); });
		ShootHelm(TEXT("d2_start"));
		UseHelm(TEXT("копчето за камерата"), EHelmGrip::Camera);
		SailAlong(TEXT("първите метри"), Speed, false, [] { return HasReached(110.0); }, 90.0);
		ShootHelm(TEXT("d3_missiles_behind"));
		UseHelm(TEXT("копчето за камерата"), EHelmGrip::Camera);
		SailAlong(TEXT("откритото"), Speed, false, [] { return HasReached(500.0); }, 180.0);
		ShootHelm(TEXT("d4_tower"));
		UseHelm(TEXT("копчето за камерата"), EHelmGrip::Camera);
		SailAlong(TEXT("първият завой"), Speed, false, [] { return HasReached(960.0); }, 180.0);
		ShootHelm(TEXT("d5_first_bend"));
		if (bRecord)
		{
			StopRecording(TEXT("Voyage"));
		}
		SailAlong(TEXT("трите завоя"), Speed, false, [] { return HasReached(1900.0); }, 300.0);
		ShootHelm(TEXT("d6_fork"));
		SailAlong(TEXT("десният канал"), Speed, false, [] { return HasReached(2420.0); }, 240.0);
		ShootHelm(TEXT("d7_narrow"));
		SailAlong(TEXT("до 3 км"), Speed, false, [] { return GetHelm()->GetDistanceKm() >= 3.0; }, 240.0);
		Check(TEXT("Времето до 3 км е според скоростта и няма удар"), [this, Low, High]
		{
			const double Spent = SavedTime - GetCountdown()->GetRemainingSeconds();
			UE_LOG(LogNerey, Display, TEXT("Voyage time: %.0f seconds, hits %d"), Spent, GetHelm()->GetVoyage().GetHits());
			return Spent > Low && Spent < High && GetHelm()->GetVoyage().GetHits() == 0;
		});
		ShootHelm(TEXT("d8_safe"));
		UseHelm(TEXT("лостът за заключване"), EHelmGrip::Lock);
		Wait(0.8);
		Check(TEXT("Над 3 км се заключва веднага"), [] { return GetHelm()->IsSolved() && GetHelm()->IsSafe() && GetHelm()->GetStatusText().ToString().Contains(TEXT("БЕЗОПАСНО РАЗСТОЯНИЕ")); });
		FinishPuzzle8();
	}

	/** Часовникът, записът, люкът и екранът за край. */
	void FinishPuzzle8()
	{
		Wait(0.8);
		Check(TEXT("Часовникът праща към капсулата, а таймерът тече"), []
		{
			return GetHero()->GetWatch()->IsRaised() && GetHero()->GetWatch()->GetShownMessage().ToString().Contains(TEXT("НАМЕРИ СПАСИТЕЛНАТА КАПСУЛА")) && GetHero()->GetWatch()->GetScreenWidget()->DoesMessageFit()
				&& GetCountdown()->IsRunning() && GetPhase() == EGamePhase::Playing;
		});
		TakeShot(TEXT("d9_watch"));
		Check(TEXT("Има запис след загадка 8"), [] { return GetSaves()->GetLastSlot().EndsWith(TEXT("_8")) && GetSaves()->GetSecondsSinceSave() < 20.0; });
		Check(TEXT("Люкът към капсулата е отключен"), [] { return !GetCapsuleHatch()->IsLocked(); });
		Do(TEXT("край на мостика"), [this] { bBridgePart = false; });
		Tap(EKeys::Tab);
		Wait(1.0);
		ShootHelm(TEXT("d10_locked"));
	}

	/** По стълбата от мостика до площадката с люковете. */
	void ClimbToTheTower()
	{
		WalkTo(TEXT("средата на мостика"), [] { return FVector(2330.0, -5.0, 0.0); }, 10.f);
		WalkTo(TEXT("стълбата към капсулата"), [] { return FVector(2456.0, 45.0, 0.0); }, 10.f);
		Wait(0.4);
		Do(TEXT("поглед към люка"), [] { AimAt(FVector(2405.0, 45.0, 530.0)); });
		Wait(0.5);
		TakeShot(TEXT("d11_capsule_hatch"));
		Use(TEXT("стълбата към капсулата"), [] { return GetCapsuleLadder()->GetActorLocation() + FVector(0.0, 0.0, 150.0); }, [](UPrimitiveComponent* Part) { return Part == GetCapsuleLadder()->GetGrip(); });
		Wait(2.6);
		TakeShot(TEXT("d12_capsule_open"));
		Add(TEXT("качва се в кулата"), [](double) { return !GetCapsuleLadder()->IsClimbing(); }, 12.0);
		Wait(0.6);
		Check(TEXT("Стои на площадката в кулата, а играта продължава"), [] { return FMath::Abs(GetHero()->GetActorLocation().Z - 622.0) < 8.0 && !GetHero()->GetCharacterMovement()->IsFalling() && GetCapsuleHatch()->IsOpen() && GetPhase() == EGamePhase::Playing && GetCountdown()->IsRunning(); });
	}

	/** Първият лист е на масата с картите: взима се, преди да се качи горе. */
	void TakeFirstSheet()
	{
		WalkTo(TEXT("масата с картите"), [] { return FVector(2215.0, -8.0, 0.0); }, 8.f);
		PickUp(TEXT("DA_Plan_1"), TEXT("f1_first_sheet"), 100.f);
		Wait(1.2);
		TakeShot(TEXT("f2_sheet_in_hand"));
		Check(TEXT("Листът се държи в ръката"), [] { return GetHero()->GetHeldItem()->IsHolding(); });
		Tap(EKeys::R);
	}

	/** Загадка 9 от площадката до седалката, с истински клавиши: грешен люк, грешен брой, после вярното. */
	void PlayPuzzle9()
	{
		Do(TEXT("поглед по площадката"), [] { AimAt(FVector(2480.0, -40.0, 640.0)); });
		Wait(0.6);
		TakeShot(TEXT("f3_landing"));
		Do(TEXT("поглед по левия борд"), [] { AimAt(FVector(2350.0, -110.0, 630.0)); });
		Wait(0.4);
		TakeShot(TEXT("f4_port_hatches"));
		Use(TEXT("люк 2"), [] { return GetTowerHatch(2)->GetWheelPart()->Bounds.Origin; }, [](UPrimitiveComponent* Part) { return Part == GetTowerHatch(2)->GetWheelPart(); });
		Wait(0.15);
		TakeShot(TEXT("f5a_hand_on_wheel"));
		Add(TEXT("колелото опира"), [](double) { return GetTowerHatch(2)->IsShowingBlocked(); }, 2.0);
		Wait(0.2);
		TakeShot(TEXT("f5_blocked"));
		Check(TEXT("Люк 2 е блокиран, без наказание"), [] { return GetTowerHatch(2)->IsShowingBlocked() && GetPhase() == EGamePhase::Playing; });
		WalkTo(TEXT("рафта"), [] { return FVector(2290.0, 40.0, 0.0); }, 10.f);
		PickUp(TEXT("DA_Plan_2"), TEXT("f6_second_sheet"), 85.f);
		Wait(0.8);
		Tap(EKeys::R);
		WalkTo(TEXT("таблото"), [] { return FVector(2300.0, -45.0, 0.0); }, 8.f);
		Use(TEXT("таблото"), [] { return GetPlan()->GetBoardPart()->Bounds.Origin; }, [](UPrimitiveComponent* Part) { return Part == GetPlan()->GetBoardPart(); });
		Wait(0.6);
		TakeShot(TEXT("f7_plan_wrong"));
		Check(TEXT("Двата листа са на таблото и не съвпадат"), [] { return GetPlan()->HasBoth() && !GetPlan()->IsMatched() && !HasItem(TEXT("DA_Plan_1")) && !HasItem(TEXT("DA_Plan_2")); });
		Use(TEXT("обръщане"), [] { return GetPlan()->GetFlipPart()->Bounds.Origin; }, [](UPrimitiveComponent* Part) { return Part == GetPlan()->GetFlipPart(); });
		for (int32 Index = 0; Index < 2; ++Index)
		{
			Use(TEXT("завъртане"), [] { return GetPlan()->GetTurnPart()->Bounds.Origin; }, [](UPrimitiveComponent* Part) { return Part == GetPlan()->GetTurnPart(); });
			Wait(0.4);
		}
		Check(TEXT("Линиите се свързаха"), [] { return GetPlan()->IsMatched(); });
		Do(TEXT("поглед към плана"), [] { AimAt(GetPlan()->GetActorLocation()); });
		Wait(0.5);
		TakeShot(TEXT("f8_plan_matched"));

		WalkTo(TEXT("люк 4"), [] { return FVector(2415.0, -42.0, 0.0); }, 8.f);
		Use(TEXT("люк 4"), [] { return GetTowerHatch(4)->GetWheelPart()->Bounds.Origin; }, [](UPrimitiveComponent* Part) { return Part == GetTowerHatch(4)->GetWheelPart(); });
		Add(TEXT("вентилът се вижда"), [](double) { return GetTowerHatch(4)->GetState() == ATowerHatch::EState::Valve; }, 5.0);
		Do(TEXT("поглед към вентила"), [] { AimAt(GetTowerHatch(4)->GetValvePart()->Bounds.Origin); });
		Wait(0.4);
		TakeShot(TEXT("f9_valve"));
		Do(TEXT("държи E"), [this] { SendKey(EKeys::E, IE_Pressed); SavedTime = GetCountdown()->GetRemainingSeconds(); });
		Wait(1.7);
		TakeShot(TEXT("f9a_hand_on_valve"));
		Add(TEXT("налягането се изравнява"), [](double) { return GetTowerHatch(4)->GetState() == ATowerHatch::EState::Inner; }, 8.0);
		Do(TEXT("пуска E"), [] { SendKey(EKeys::E, IE_Released); });
		Check(TEXT("Държи се 5 секунди"), [this] { const double Spent = SavedTime - GetCountdown()->GetRemainingSeconds(); return Spent > 4.7 && Spent < 5.8; });
		Add(TEXT("капсулата е отворена"), [](double) { return GetTowerHatch(4)->IsOpen(); }, 5.0);
		TakeShot(TEXT("f10_open"));
		Use(TEXT("отвора"), [] { return GetTowerHatch(4)->GetPassagePart()->Bounds.Origin; }, [](UPrimitiveComponent* Part) { return Part == GetTowerHatch(4)->GetPassagePart(); });
		Add(TEXT("влиза"), [](double) { return !GetTowerHatch(4)->IsPassing(); }, 8.0);
		Wait(0.6);
		Check(TEXT("Стои в капсулата"), [] { return GetHero()->GetActorLocation().X > 2500.0 && FMath::Abs(GetHero()->GetActorLocation().Z - 625.0) < 8.0 && !GetHero()->GetCharacterMovement()->IsFalling(); });
		Do(TEXT("поглед към илюминатора"), [] { AimAt(GetCapsule()->GetWindow()->GetComponentLocation()); });
		Wait(0.5);
		TakeShot(TEXT("f11_capsule"));
		const auto PressEnter = [this]
		{
			Use(TEXT("копчето ОК"), [] { return GetCapsule()->GetButtonPart(ACodePad::EnterButton)->GetComponentLocation(); }, [](UPrimitiveComponent* Part) { return Part == GetCapsule()->GetButtonPart(ACodePad::EnterButton); });
		};
		EnterCode(TEXT("84"), [] { return GetCapsule(); });
		TakeShot(TEXT("f12a_finger"));
		PressEnter();
		Add(TEXT("отговорът"), [](double) { return GetCapsule()->IsShowingError(); }, 4.0);
		Wait(0.2);
		TakeShot(TEXT("f12_wrong_number"));
		Check(TEXT("84: теглото не съвпада"), [] { return GetCapsule()->IsShowingError() && GetCapsule()->GetShownText().ToString().Contains(TEXT("НЕ СЪВПАДА")); });
		Wait(2.8);
		EnterCode(TEXT("1"), [] { return GetCapsule(); });
		PressEnter();
		Add(TEXT("отговорът"), [](double) { return GetCapsule()->IsAnswered(); }, 4.0);
		Wait(0.2);
		TakeShot(TEXT("f13_accepted"));
		Check(TEXT("1: прието"), [] { return GetCapsule()->IsAnswered() && GetCapsule()->GetShownText().ToString() == TEXT("ПРИЕТО. 1"); });
		Wait(2.0);
		Use(TEXT("седалката"), [] { return GetCapsule()->GetSeatPart()->Bounds.Origin + FVector(0.0, 0.0, 20.0); }, [](UPrimitiveComponent* Part) { return Part == GetCapsule()->GetSeatPart(); });
		Do(TEXT("поглед към коланите"), [] { GetPlayer()->SetControlRotation(FRotator(-48.0, 0.0, 0.0)); });
		Add(TEXT("ръцете хващат коланите"), [](double) { return GetCapsule()->GetStage() == AEscapeCapsule::EStage::Belting; }, 6.0);
		Wait(0.55);
		TakeShot(TEXT("f13a_belts_free"));
		Wait(1.75);
		TakeShot(TEXT("f13b_belts_closed"));
		Add(TEXT("сяда и коланите се закопчават"), [](double) { return GetCapsule()->GetStage() == AEscapeCapsule::EStage::Ready; }, 6.0);
		Check(TEXT("До ръчката времето още тече"), [] { return GetCountdown()->IsRunning() && GetPhase() == EGamePhase::Playing; });
	}

	void PullRelease()
	{
		Do(TEXT("поглед към ръчката"), [] { AimAt(GetCapsule()->GetLeverPart()->Bounds.Origin); });
		Wait(0.4);
		TakeShot(TEXT("f14_lever"));
		Use(TEXT("ръчката"), [] { return GetCapsule()->GetLeverPart()->Bounds.Origin; }, [](UPrimitiveComponent* Part) { return Part == GetCapsule()->GetLeverPart(); });
		Wait(0.3);
		TakeShot(TEXT("f15_hand_on_lever"));
		Add(TEXT("ръчката е дръпната"), [](double) { return GetCapsule()->IsLaunched(); }, 4.0);
		Check(TEXT("Таймерът е спрял и бягството е записано"), [] { return !GetCountdown()->IsRunning() && GetPhase() == EGamePhase::Escaped && GetSaves()->GetLastSlot().EndsWith(TEXT("_9")); });
		Do(TEXT("поглед през илюминатора"), [] { AimAt(GetCapsule()->GetWindow()->GetComponentLocation() + FVector(0.0, 0.0, 10.0)); });
	}

	/** Чака тази секунда от изстрелването и снима. */
	void ShootLaunch(float Moment, const TCHAR* Name)
	{
		Add(FString::Printf(TEXT("изстрелване %.1f"), Moment), [Moment](double) { return GetCapsule()->GetTime() >= Moment; }, 40.0);
		TakeShot(Name);
	}

	/** Цялото изстрелване до думите за края. */
	void WatchLaunch()
	{
		using T = FEscapeTimeline;
		Do(TEXT("поглед към ръцете"), [this] { SavedLook = GetPlayer()->GetControlRotation(); GetPlayer()->SetControlRotation(FRotator(-44.0, 0.0, 0.0)); });
		ShootLaunch(2.7f, TEXT("g00_hands"));
		Do(TEXT("поглед през илюминатора"), [this] { GetPlayer()->SetControlRotation(SavedLook); });
		ShootLaunch(4.f, TEXT("g01_clamps"));
		ShootLaunch(T::Boost + 1.5f, TEXT("g02_bubbles"));
		ShootLaunch(T::Clear + 0.8f, TEXT("g03_tower"));
		ShootLaunch(T::Clear + 6.f, TEXT("g04_hull"));
		ShootLaunch(T::Clear + 13.f, TEXT("g05_hull_far"));
		ShootLaunch(T::Dark - 2.f, TEXT("g06_last_lights"));
		ShootLaunch(T::Dark + 4.f, TEXT("g07_dark"));
		ShootLaunch(T::Blink + 1.5f, TEXT("g08_eyes_closed"));
		ShootLaunch(T::LastCount + 1.2f, TEXT("g09_watch"));
		Check(TEXT("Часовникът отброява последните секунди"), [] { const FString Text = GetHero()->GetWatch()->GetShownTime().ToString(); return GetHero()->GetWatch()->IsRaised() && (Text == TEXT("00:04") || Text == TEXT("00:03")); });
		ShootLaunch(T::Flash + 0.25f, TEXT("g10_flash"));
		ShootLaunch(T::Shock + 0.6f, TEXT("g11_shock"));
		ShootLaunch(T::SecondFlash + 0.6f, TEXT("g12_second"));
		ShootLaunch(T::Breach - 4.f, TEXT("g13_blue"));
		ShootLaunch(T::Breach + 1.6f, TEXT("g14_breach"));
		ShootLaunch(T::Speech + 1.f, TEXT("g15_dawn"));
		Check(TEXT("При добрия край радиото отговаря"), [] { return GetCapsule()->IsBitter() || GetHero()->GetSubtitle().ToString().Contains(TEXT("СИГНАЛЪТ Е ПРИЕТ. ПОМОЩТА ИДВА")); });
	}

	/** Думите, резултатът и авторите. Накрая е главното меню. */
	void CheckEnding(const TCHAR* Name, const TArray<FString>& Lines, const TCHAR* Shot)
	{
		Add(TEXT("краят започва"), [](double) { return GetPlayer()->GetEnding() != nullptr; }, 20.0);
		for (const FString& Line : Lines)
		{
			Add(TEXT("думите: ") + Line, [Line](double) { return GetPlayer()->GetEnding() && GetPlayer()->GetEnding()->GetLine().ToString().Contains(Line); }, 14.0);
			Wait(1.4);
			Do(TEXT("снимка"), [Shot = FString(Shot), Line, First = Lines[0]] { ::Shot(*(Shot + (Line == First ? TEXT("_words") : TEXT("_more")))); });
			Wait(0.2);
		}
		Tap(EKeys::SpaceBar);
		Wait(1.2);
		Do(TEXT("снимка"), [Shot = FString(Shot)] { ::Shot(*(Shot + TEXT("_result"))); });
		Wait(0.2);
		Check(FString(TEXT("Резултат: ")) + Name, []
		{
			return GetPlayer()->GetEnding() && GetPlayer()->GetEnding()->GetPart() == UEndingWidget::EPart::Result
				&& GetPlayer()->GetEnding()->GetResult().ToString().Contains(TEXT("Оставащо време: ")) && GetPlayer()->GetEnding()->GetResult().ToString().Contains(TEXT("Ползвани подсказки: "));
		});
		Tap(EKeys::Enter);
		Wait(9.0);
		Do(TEXT("снимка"), [Shot = FString(Shot)] { ::Shot(*(Shot + TEXT("_credits"))); });
		Wait(0.2);
		Check(TEXT("Вървят авторите"), [] { return GetPlayer()->GetEnding() && GetPlayer()->GetEnding()->GetPart() == UEndingWidget::EPart::Credits; });
		Tap(EKeys::Escape);
		Add(TEXT("обратно в главното меню"), [](double) { return IsPage(EMenuPage::Main) && GetPhase() == EGamePhase::WakingUp; }, 30.0);
		Wait(0.5);
	}

	/** Бързият достъп от главното меню на тестовия билд. */
	void Jump(const TCHAR* Place)
	{
		Add(TEXT("менюто"), [](double) { return IsPage(EMenuPage::Warning) || IsPage(EMenuPage::Main); }, 60.0);
		// Предупреждението е прието: иначе след края менюто с право започва от него.
		Do(TEXT("разбрах"), [] { if (IsPage(EMenuPage::Warning)) { GetPlayer()->GetMenu()->FindButton(TEXT("WarningButton"))->OnClicked.Broadcast(); } });
		Wait(0.8);
		TakeShot(TEXT("i1_test_menu"));
		Do(FString(TEXT("направо: ")) + Place, [Name = FString(Place)] { UGameplayStatics::OpenLevel(GetGameWorld(), FName(*UGameplayStatics::GetCurrentLevelName(GetGameWorld())), true, TEXT("Jump=") + Name); });
		Wait(1.0);
		Add(TEXT("на мястото"), [](double) { return GetHero() && GetHero()->IsAwake() && GetPhase() == EGamePhase::Playing; }, 30.0);
		Do(TEXT("ниво на графиката"), [] { ApplyGraphicsParam(*GetPlayer()); });
		Wait(1.0);
	}

	void RememberSeen(bool bSeen)
	{
		Do(TEXT("гледано ли е изстрелването"), [this, bSeen] { if (!bKnowsSeen) { bKnowsSeen = true; bOldSeen = UNereyUserSettings::Get().bEscapeSeen; } UNereyUserSettings::Get().bEscapeSeen = bSeen; });
	}

	void ForgetSeen()
	{
		Do(TEXT("връща настройката"), [this] { UNereyUserSettings::Get().bEscapeSeen = bOldSeen; UNereyUserSettings::Get().SaveSettings(); });
	}

	/** Загадка 9 цялата и добрият край без прескачане, около 3 минути и половина. */
	void BuildCapsuleSteps()
	{
		Jump(TEXT("Puzzle9"));
		RememberSeen(false);
		TakeFirstSheet();
		ClimbToTheTower();
		PlayPuzzle9();
		Do(TEXT("начало на звукозаписа"), [] { UAudioMixerBlueprintLibrary::StartRecordingOutput(GetGameWorld(), 110.f); });
		PullRelease();
		Wait(1.0);
		Tap(EKeys::SpaceBar);
		Check(TEXT("Първия път не се прескача"), [] { return GetCapsule()->GetTime() < 6.f; });
		WatchLaunch();
		CheckEnding(TEXT("добър"), { TEXT("Войната не започна"), TEXT("Доказателствата са у теб") }, TEXT("h1_good"));
		StopRecording(TEXT("Escape"));
		// Файлът се пише на друга нишка: да не го прекъсне затварянето на играта.
		Wait(5.0);
		ForgetSeen();
	}

	/** Само гледката от седалката, на избрани секунди. Под минута и половина. */
	void BuildCapsuleViewSteps()
	{
		RememberSeen(true);
		// С -NereyCalm: същите снимки с „Намалено мигане и тресене“.
		const bool bCalmViews = FParse::Param(FCommandLine::Get(), TEXT("NereyCalm"));
		Do(TEXT("намалено мигане"), [this, bCalmViews] { bOldCalm = UNereyUserSettings::Get().bCalm; UNereyUserSettings::Get().bCalm = bCalmViews; });
		for (const bool bBitter : { false, true })
		{
			Jump(bBitter ? TEXT("Bitter") : TEXT("Good"));
			Do(TEXT("ръчката"), [] { GetCapsule()->PullLever(); });
			Add(TEXT("откачена е"), [](double) { return GetCapsule()->IsLaunched(); }, 4.0);
			Do(TEXT("поглед"), [] { AimAt(GetCapsule()->GetWindow()->GetComponentLocation() + FVector(0.0, 0.0, 10.0)); });
			using T = FEscapeTimeline;
			const TArray<float> Moments = bBitter ? TArray<float>{ T::SecondFlash + 0.5f, T::Voice + 2.f } : TArray<float>{ 3.f, T::Boost + 1.5f, T::Clear + 1.f, T::Clear + 5.f, T::Clear + 9.f, T::Clear + 14.f, T::Dark - 3.f, T::Flash + 0.2f, T::Shock + 0.5f, T::Breach - 3.f, T::Breach + 1.2f, T::Voice + 1.f };
			for (const float Moment : Moments)
			{
				Do(TEXT("време"), [Moment] { GetCapsule()->SetTime(Moment - 0.7f); });
				Add(TEXT("гледка"), [Moment](double) { return GetCapsule()->GetTime() >= Moment; }, 5.0);
				Do(TEXT("снимка"), [bBitter, Moment] { ::Shot(*FString::Printf(TEXT("w_%s_%02d"), bBitter ? TEXT("bitter") : TEXT("good"), FMath::RoundToInt32(Moment))); });
				Wait(0.2);
			}
			Do(TEXT("към менюто"), [] { GetPlayer()->ReturnToMenu(); });
			Wait(1.5);
		}
		Do(TEXT("връща мигането"), [this] { UNereyUserSettings::Get().bCalm = bOldCalm; });
		ForgetSeen();
	}

	/** Горчивият край с прескачане, двата лоши, загубата до ръчката и записът след загадка 9. */
	void BuildEndingSteps()
	{
		Jump(TEXT("Bitter"));
		RememberSeen(true);
		PullRelease();
		Do(TEXT("записът след загадка 9"), [this] { SecondSlot = GetSaves()->GetLastSlot(); });
		Wait(1.0);
		Tap(EKeys::Escape);
		Wait(0.3);
		Do(TEXT("времето на пауза"), [this] { SavedClock = GetCapsule()->GetTime(); });
		Wait(0.8);
		Check(TEXT("Паузата спира и изстрелването"), [this] { return GetPlayer()->GetScreen() && GetCapsule()->GetTime() == static_cast<float>(SavedClock); });
		Do(TEXT("продължи"), [] { GetPlayer()->ResumeGame(); });
		Wait(0.5);
		Tap(EKeys::SpaceBar);
		Wait(0.3);
		Check(TEXT("Гледано веднъж, прескача се до повърхността"), [] { return GetCapsule()->GetTime() > FEscapeTimeline::Breach - 1.f; });
		ShootLaunch(FEscapeTimeline::Voice + 2.f, TEXT("g16_bitter_dawn"));
		CheckEnding(TEXT("горчив"), { TEXT("Океанът няма да забрави") }, TEXT("h2_bitter"));

		Jump(TEXT("BadEarly"));
		Add(TEXT("00:00"), [](double) { return GetPhase() == EGamePhase::Lost; }, 12.0);
		Wait(1.0);
		TakeShot(TEXT("h3_shaking"));
		Wait(2.2);
		TakeShot(TEXT("h3_white"));
		CheckEnding(TEXT("лош, ракетите летят"), { TEXT("Войната започна") }, TEXT("h3_bad"));

		// Загубата идва и на седалката, секунда преди ръчката. Ракетите са спрени.
		Jump(TEXT("Good"));
		Do(TEXT("времето изтича"), [] { GetCountdown()->AdvanceBy(GetCountdown()->GetRemainingSeconds() - 0.5); });
		Add(TEXT("00:00 преди ръчката"), [](double) { return GetPhase() == EGamePhase::Lost; }, 5.0);
		Check(TEXT("Ръчката вече не помага"), [] { return !GetCapsule()->PullLever() && !GetCapsule()->IsLaunched(); });
		CheckEnding(TEXT("лош, ракетите са спрени"), { TEXT("Ти остана с екипажа") }, TEXT("h4_bad_late"));

		Do(TEXT("записите"), [] { GetPlayer()->GetMenu()->FindButton(TEXT("ContinueButton"))->OnClicked.Broadcast(); });
		Wait(0.4);
		Do(TEXT("избира записа след загадка 9"), [this]
		{
			for (UWidget* Row : GetPlayer()->GetMenu()->GetSavesList()->GetAllChildren())
			{
				if (USaveRowWidget* Entry = Cast<USaveRowWidget>(Row); Entry && Entry->GetSlotName() == SecondSlot) { Entry->GetButton()->OnClicked.Broadcast(); return; }
			}
			Test->AddError(TEXT("Записът след загадка 9 го няма"));
		});
		Wait(1.0);
		Add(TEXT("изстрелването тръгва от записа"), [](double) { return GetHero() && GetCapsule() && GetCapsule()->IsLaunched() && GetCapsule()->GetTime() > 1.f; }, 30.0);
		Check(TEXT("От записа краят е същият"), [] { return GetPhase() == EGamePhase::Escaped && GetCapsule()->IsBitter() && !GetCountdown()->IsRunning(); });
		ForgetSeen();
	}

	/** До тамбура, със седем решени загадки. */
	void SkipToTheBridge()
	{
		SkipTo(FVector(2570.0, 0.0, 92.0), 7);
		Do(TEXT("ракетите са на дъното"), []
		{
			GetReactor()->RestoreSolved();
			GetLaunch()->RestoreSolved();
			GetBallast()->RestoreSolved();
			for (ANereyLamp* Lamp : TActorRange<ANereyLamp>(GetGameWorld())) { if (Lamp->IsEmergency()) { Lamp->OnPuzzleRestored(); } }
		});
		Wait(0.5);
		ClimbToTheBridge();
	}

	/** Загадка 8 накратко: камерите, удар, задънен канал, подсказките, заключване под 3 км. Местата по пътя се прескачат. */
	void BuildBridgeSteps()
	{
		SkipToTheBridge();
		Do(TEXT("начало на измерването"), [this] { bBridgePart = true; });
		UseHelm(TEXT("лост: бавен"), EHelmGrip::SpeedUp);
		UseHelm(TEXT("лост: среден"), EHelmGrip::SpeedUp);
		UseHelm(TEXT("щурвал: дясно"), EHelmGrip::WheelRight);
		UseHelm(TEXT("щурвал: направо"), EHelmGrip::WheelLeft);
		Check(TEXT("Лостът и щурвалът слушат"), [] { return GetHelm()->GetVoyage().Lever == EBoatSpeed::Medium && GetHelm()->GetVoyage().Wheel == 0 && GetHelm()->GetVoyage().Boat.Speed > 0.2; });

		// Пълен ход към стената на първия завой.
		Do(TEXT("пред първия завой"), [] { GetHelm()->PlaceBoat({ 560.0, 0.0 }, 0.0); });
		UseHelm(TEXT("лост: бавен"), EHelmGrip::SpeedUp);
		UseHelm(TEXT("лост: среден"), EHelmGrip::SpeedUp);
		UseHelm(TEXT("лост: пълен"), EHelmGrip::SpeedUp);
		Do(TEXT("поглед към екрана"), [] { AimAt(GetHelm()->GetScreen()->GetActorLocation()); });
		Add(TEXT("скалата е пред носа"), [](double) { return FSeaMap::Get().FindHit(GetHelm()->GetVoyage().Boat.Place, GetHelm()->GetVoyage().Boat.Yaw, 14.0) != nullptr; }, 60.0);
		TakeShot(TEXT("e1_before_hit"));
		Check(TEXT("На пълен ход сонарът е шумен"), [] { return GetHelm()->GetVoyage().GetSonarNoise() > 0.3; });
		Add(TEXT("удар"), [](double) { return GetHelm()->GetVoyage().GetHits() == 1; }, 20.0);
		Check(TEXT("Екранът се тресе"), [] { return GetHero()->IsShaking() && GetHelm()->GetStatusText().ToString().Contains(TEXT("УДАР В СКАЛА")); });
		Wait(0.9);
		TakeShot(TEXT("e2_hit"));
		Do(TEXT("часовник"), [this] { SavedClock = FPlatformTime::Seconds(); });
		Add(TEXT("връща се в канала"), [](double) { return GetHelm()->GetVoyage().CanSteer(); }, 12.0);
		Check(TEXT("Свободна е и е спряла"), [] { return !GetHelm()->GetVoyage().IsMoving() && !FSeaMap::Get().FindHit(GetHelm()->GetVoyage().Boat.Place, GetHelm()->GetVoyage().Boat.Yaw, 8.0); });

		// Завой: наклон и камерата отстрани.
		SailAlong(TEXT("през завоя"), EBoatSpeed::Medium, false, [] { return FMath::Abs(GetHelm()->GetVoyage().Boat.GetTurnShare()) > 0.45; }, 60.0);
		Check(TEXT("В завоя корпусът се накланя"), [] { return GetGameWorld()->GetSubsystem<UHullSubsystem>()->GetTarget().Size() > 1.0; });
		ShootHelm(TEXT("e3_turn"));

		// Разклонението и подсказките.
		Do(TEXT("пред разклонението"), []
		{
			const FSeaMap& Map = FSeaMap::Get();
			GetHelm()->PlaceBoat(Map.Open.GetPoint(Map.Fork - 150.0), Map.Open.GetYaw(Map.Fork - 150.0));
		});
		Wait(6.0);
		// Новото място е напредък, затова времето минава след него.
		Do(TEXT("7 минути без напредък"), [] { GetCountdown()->AdvanceBy(425.0); });
		Wait(0.2);
		ShootHelm(TEXT("e4_fork_sonar"));
		for (int32 Index = 0; Index < 3; ++Index)
		{
			Tap(EKeys::H);
			Wait(1.4);
		}
		Check(TEXT("Третата подсказка се побира на часовника и показва линията"), [] { return GetHelm()->IsPathShown() && GetHero()->GetWatch()->GetScreenWidget()->DoesMessageFit(); });
		TakeShot(TEXT("e5_hint"));
		Tap(EKeys::Tab);
		Wait(4.5);
		ShootHelm(TEXT("e6_path"));

		// Левият канал е задънен.
		Do(TEXT("в левия канал"), []
		{
			const FSeaMap& Map = FSeaMap::Get();
			GetHelm()->PlaceBoat(Map.Dead.GetPoint(Map.Fork + 160.0), Map.Dead.GetYaw(Map.Fork + 160.0));
		});
		SailAlong(TEXT("задъненият канал"), EBoatSpeed::Medium, true, [] { return GetHelm()->GetVoyage().GetReturns() == 1; }, 60.0);
		ShootHelm(TEXT("e7_dead_end"));
		Add(TEXT("връща се до разклонението"), [](double) { return GetHelm()->GetVoyage().CanSteer(); }, 50.0);
		Check(TEXT("Пак е пред разклонението, без удар"), [] { return FMath::Abs(FSeaMap::Get().Open.Project(GetHelm()->GetVoyage().Boat.Place) - FSeaMap::Get().Fork + 60.0) < 5.0 && GetHelm()->GetVoyage().GetHits() == 1; });

		// Под 3 км.
		UseHelm(TEXT("лостът за заключване"), EHelmGrip::Lock);
		Check(TEXT("Под 3 км първо пита"), [] { return GetHelm()->IsConfirming() && !GetHelm()->IsSolved() && GetHelm()->GetStatusText().ToString() == TEXT("ОПАСНО БЛИЗО ДО РАКЕТИТЕ. ПОТВЪРДИ?"); });
		ShootHelm(TEXT("e8_confirm"));
		UseHelm(TEXT("потвърждение"), EHelmGrip::Lock);
		Wait(0.8);
		Check(TEXT("Заключено е и води към горчивия край"), [] { return GetHelm()->IsSolved() && !GetHelm()->IsSafe(); });
		FinishPuzzle8();
	}

	/** Само видът: пултът и трите камери на избрани места по пътя. Под минута. */
	void BuildBridgeViewSteps()
	{
		SkipTo(FVector(2456.0, -15.0, 392.0), 7);
		Do(TEXT("ракетите са на дъното"), [] { GetReactor()->RestoreSolved(); GetLaunch()->RestoreSolved(); GetBallast()->RestoreSolved(); });
		Do(TEXT("начало на измерването"), [this] { bBridgePart = true; });
		const struct { const TCHAR* Name; double X, Y, Yaw; int32 Camera; } Views[] = {
			{ TEXT("v01_bow_start"), 0.0, 0.0, 0.0, 0 }, { TEXT("v02_bow_wall"), 1000.0, 40.0, 0.0, 0 }, { TEXT("v03_bow_bend"), 1075.0, 105.0, 24.0, 0 }, { TEXT("v04_bow_narrow"), 2400.0, 34.0, 5.0, 0 }, { TEXT("v05_bow_close"), 1010.0, 82.0, 2.0, 0 },
			{ TEXT("v06_stern_missiles"), 54.0, 0.0, 0.0, 1 }, { TEXT("v07_stern_later"), 66.0, 0.0, 0.0, 1 }, { TEXT("v08_stern_channel"), 2400.0, 34.0, 5.0, 1 },
			{ TEXT("v09_tower_open"), 400.0, 0.0, 0.0, 2 }, { TEXT("v10_tower_narrow"), 2400.0, 20.0, 5.0, 2 } };
		for (const auto& View : Views)
		{
			Do(View.Name, [View]
			{
				GetHelm()->PlaceBoat({ View.X, View.Y }, View.Yaw);
				GetSea()->SetCamera(View.Camera == 0 ? EOuterCamera::Bow : View.Camera == 1 ? EOuterCamera::Stern : EOuterCamera::Tower);
				AimAt(GetHelm()->GetScreen()->GetActorLocation());
			});
			Wait(1.0);
			TakeShot(View.Name);
		}
		Wait(4.0);
		ShootHelm(TEXT("v11_console"));
		Tap(EKeys::Tab);
		Tap(EKeys::Tab);
		Do(TEXT("поглед надолу"), [] { AimAt(GetHelm()->GetGrip(EHelmGrip::SpeedUp)->Bounds.Origin); });
		Wait(0.4);
		TakeShot(TEXT("v12_desk"));
		UseHelm(TEXT("щурвал: дясно"), EHelmGrip::WheelRight);
		TakeShot(TEXT("v13_hand_wheel"));
		UseHelm(TEXT("щурвал: силно дясно"), EHelmGrip::WheelRight);
		Wait(0.35);
		TakeShot(TEXT("v14_hand_wheel_far"));
		UseHelm(TEXT("щурвал: дясно"), EHelmGrip::WheelLeft);
		Wait(0.35);
		TakeShot(TEXT("v15_hand_wheel_left"));
		UseHelm(TEXT("лост: бавен"), EHelmGrip::SpeedUp);
		Wait(0.2);
		TakeShot(TEXT("v16_hand_speed"));
		// Следата зад винта се вижда само на ход.
		UseHelm(TEXT("лост: среден"), EHelmGrip::SpeedUp);
		UseHelm(TEXT("лост: пълен"), EHelmGrip::SpeedUp);
		Do(TEXT("КАМ 2"), [] { GetSea()->SetCamera(EOuterCamera::Stern); AimAt(GetHelm()->GetScreen()->GetActorLocation()); });
		Add(TEXT("набира ход"), [](double) { return GetHelm()->GetVoyage().Boat.Speed > 9.0; }, 40.0);
		TakeShot(TEXT("v23_wake"));
		const struct { const TCHAR* Name; FVector From, To; } Rooms[] = {
			{ TEXT("v17_room"), FVector(2190.0, 172.0, 392.0), FVector(2600.0, -70.0, 420.0) }, { TEXT("v18_aft"), FVector(2500.0, 150.0, 392.0), FVector(2180.0, -40.0, 410.0) },
			{ TEXT("v19_chair"), FVector(2380.0, -40.0, 392.0), FVector(2200.0, -30.0, 410.0) }, { TEXT("v20_port"), FVector(2400.0, 60.0, 392.0), FVector(2330.0, -230.0, 430.0) },
			{ TEXT("v21_mug"), FVector(2480.0, -130.0, 392.0), FVector(2556.0, -150.0, 384.0) }, { TEXT("v22_hatch"), FVector(2660.0, 170.0, 392.0), FVector(2690.0, -100.0, 420.0) } };
		for (const auto& Room : Rooms)
		{
			Do(Room.Name, [Room] { GetHero()->SetActorLocation(Room.From, false, nullptr, ETeleportType::TeleportPhysics); });
			Wait(0.5);
			Do(Room.Name, [Room] { AimAt(Room.To); });
			Wait(1.6);
			TakeShot(Room.Name);
		}
	}

	/** Целият път на среден ход, с истински клавиши: около 6 минути. */
	void BuildVoyageSteps()
	{
		Add(TEXT("зареждане за записа"), [](double) { return GetHero() != nullptr; }, 60.0);
		Do(TEXT("начало на звукозаписа"), [] { UAudioMixerBlueprintLibrary::StartRecordingOutput(GetGameWorld(), 200.f); });
		SkipToTheBridge();
		PlayPuzzle8(EBoatSpeed::Medium, 290.0, 370.0, true);
	}

	void WalkToTheEnd()
	{
		WalkToMissileRoom();
		EnterReactor();
		PlayPuzzle5(false);
		WalkToTheConsole();
		PlayPuzzle6();
		ClimbDown();
		PlayPuzzle7({ 1, 4, 2, 3 });
		WalkToTheBridge();
		PlayPuzzle8(EBoatSpeed::Full, 195.0, 270.0);
		TakeFirstSheet();
		ClimbToTheTower();
		PlayPuzzle9();
	}

	/** Прескача предишните загадки: токът е върнат, а играчът е на друго място. Solved: колко загадки са зад него. */
	void SkipTo(const FVector& Place, int32 Solved)
	{
		Add(TEXT("зареждане"), [](double) { return GetHero() != nullptr; }, 60.0);
		WaitUntilAwake();
		Tap(EKeys::Tab);
		Do(TEXT("направо на мястото, с ток"), [this, Place, Solved]
		{
			for (ANereyLamp* Lamp : TActorRange<ANereyLamp>(GetGameWorld()))
			{
				// Реакторът и ракетният отсек чакат загадка 5.
				if (!Lamp->IsEmergency() && (Lamp->GetActorLocation().X > -434.0 || Lamp->GetActorLocation().Z < -100.0))
				{
					Lamp->OnPuzzleResult(EPuzzleResult::Solved);
				}
			}
			GetHero()->SetActorLocation(Place, false, nullptr, ETeleportType::TeleportPhysics);
			for (int32 Number = 1; Number <= Solved; ++Number)
			{
				GetGameWorld()->GetSubsystem<UStorySubsystem>()->CompletePuzzle(Number);
			}
			if (Solved >= 3)
			{
				// Каютата е прескочена: ключ 1 е от сейфа и трябва за загадка 6.
				GetHero()->ReceiveItem(LoadObject<UItemDefinition>(nullptr, TEXT("/Game/Nerey/Items/DA_Key_1.DA_Key_1")));
			}
			if (Solved >= 4)
			{
				// Радиорубката е прескочена: картата е у играча, а думата е позната.
				GetHero()->ReceiveItem(LoadObject<UItemDefinition>(nullptr, TEXT("/Game/Nerey/Items/DA_ReactorCard.DA_ReactorCard")));
				PhoneWord = GetLock()->GetWord();
				GetHero()->RememberCode(TEXT("725"));
			}
		});
		Wait(1.5);
		Do(TEXT("ниво на графиката"), [] { ApplyGraphicsParam(*GetPlayer()); });
		Wait(1.0);
		Do(TEXT("начало на измерването"), [this] { bMeasure = true; });
	}

	void BuildSteamSteps()
	{
		SkipTo(FVector(1090.0, 0.0, 92.0), 2);
		// Другият верен ред. Цялата игра я решава с А-Б-А-Б.
		PlayPuzzle3(TEXT("АББА"));
		Do(TEXT("край на измерването"), [this] { bMeasure = false; });
	}

	void BuildRadioSteps()
	{
		Add(TEXT("зареждане за записа"), [](double) { return GetHero() != nullptr; }, 60.0);
		Do(TEXT("начало на звукозаписа"), [] { UAudioMixerBlueprintLibrary::StartRecordingOutput(GetGameWorld(), 190.f); });
		SkipTo(FVector(2180.0, 0.0, 92.0), 3);
		PlayPuzzle4();
		Do(TEXT("край на измерването"), [this] { bMeasure = false; });
		StopRecording(TEXT("Radio"));
		WalkToTheEnd();
	}

	void BuildBypassSteps()
	{
		SkipTo(FVector(2560.0, -60.0, 92.0), 4);
		WalkToTheEnd();
	}

	void BuildReactorSteps()
	{
		Add(TEXT("зареждане за записа"), [](double) { return GetHero() != nullptr; }, 60.0);
		Do(TEXT("начало на звукозаписа"), [] { UAudioMixerBlueprintLibrary::StartRecordingOutput(GetGameWorld(), 130.f); });
		SkipTo(FVector(-1300.0, 0.0, 92.0), 4);
		EnterReactor();
		PlayPuzzle5(true);
		StopRecording(TEXT("Reactor"));
		WalkToTheConsole();
	}

	void BuildMissileSteps()
	{
		Add(TEXT("зареждане за записа"), [](double) { return GetHero() != nullptr; }, 60.0);
		Do(TEXT("начало на звукозаписа"), [] { UAudioMixerBlueprintLibrary::StartRecordingOutput(GetGameWorld(), 200.f); });
		SkipTo(FVector(-1000.0, 0.0, 92.0), 5);
		Do(TEXT("токът от реактора"), [] { GetReactor()->RestoreSolved(); GetGrilleDoor()->Interact(*GetHero(), nullptr); });
		Wait(1.0);
		PlayPuzzle6();
		StopRecording(TEXT("Missile"));
		ClimbDown();
	}

	/** Само загадка 7, с грешен ред: така се вижда и аварийното изравняване. */
	void BuildBallastSteps()
	{
		Add(TEXT("зареждане за записа"), [](double) { return GetHero() != nullptr; }, 60.0);
		Do(TEXT("начало на звукозаписа"), [] { UAudioMixerBlueprintLibrary::StartRecordingOutput(GetGameWorld(), 220.f); });
		SkipTo(FVector(-1100.0, -365.0, 92.0), 6);
		Do(TEXT("токът и люкът"), [] { GetReactor()->RestoreSolved(); GetLaunch()->RestoreSolved(); GetGrilleDoor()->Interact(*GetHero(), nullptr);
			// Червените лампи в електроотсека угасват със загадка 1: те са зад преградата на баласта.
			for (ANereyLamp* Lamp : TActorRange<ANereyLamp>(GetGameWorld())) { if (Lamp->IsEmergency()) { Lamp->OnPuzzleRestored(); } }
		});
		Wait(1.0);
		ClimbDown();
		PlayPuzzle7({ 1, 2, 4, 3 });
		StopRecording(TEXT("Ballast"));
		WalkToTheBridge();
	}

	/** Само външните камери: едно падане от началото до края, гледано право в екрана. За бърза проверка на вида им. */
	void BuildCamerasSteps()
	{
		SkipTo(FVector(-1000.0, 0.0, 92.0), 6);
		Do(TEXT("до екрана, с ток"), []
		{
			GetReactor()->RestoreSolved();
			GetLaunch()->RestoreSolved();
			for (ANereyLamp* Lamp : TActorRange<ANereyLamp>(GetGameWorld())) { if (Lamp->IsEmergency()) { Lamp->OnPuzzleRestored(); } }
			GetHero()->SetActorLocation(FVector(-585.0, 0.0, -208.0), false, nullptr, ETeleportType::TeleportPhysics);
		});
		Wait(2.5);
		Do(TEXT("начало на измерването"), [this] { bBallastPart = true; });
		ShootScreen(TEXT("k1_deck"));
		Do(TEXT("камера към дъното"), [] { GetSea()->SetCamera(EOuterCamera::Sea); });
		Wait(0.5);
		ShootScreen(TEXT("k2_seabed"));
		Do(TEXT("ракета 1"), [this] { GetBallast()->SelectMissile(1); Test->TestTrue(TEXT("Ракетата е освободена"), GetBallast()->ReleaseSelected()); });
		for (const TPair<float, const TCHAR*>& Moment : { TPair<float, const TCHAR*>(3.0f, TEXT("k3_hatch")), { 5.8f, TEXT("k4_launch") }, { 9.0f, TEXT("k5_topple") }, { 19.6f, TEXT("k6_sinking") }, { 23.4f, TEXT("k7_impact") }, { 26.0f, TEXT("k8_silt") } })
		{
			WaitRelease(Moment.Key);
			ShootScreen(Moment.Value);
		}
		Do(TEXT("край на измерването"), [this] { bBallastPart = false; });
	}

	/** Цялото интро без прескачане, екраните за трите края и важните предмети. */
	void BuildIntroSteps()
	{
		PassMenu();
		Do(TEXT("начало на звукозаписа"), [this] { UAudioMixerBlueprintLibrary::StartRecordingOutput(GetGameWorld(), 60.f); SavedClock = FPlatformTime::Seconds(); });
		Check(TEXT("Интрото е до 60 секунди"), [] { return UIntroWidget::GetDuration() <= 60.f; });
		const TCHAR* Words[] = { TEXT("84 души"), TEXT("Ден 71"), TEXT("Виктор Данев"), TEXT("ЦЕРБЕР"), TEXT("дихателен апарат"), TEXT("пожар"), TEXT("газ"), TEXT("утихна") };
		int32 Number = 1;
		for (const TCHAR* Word : Words)
		{
			Add(FString(TEXT("текст: ")) + Word, [Word](double) { return GetPlayer()->GetIntro() && GetPlayer()->GetIntro()->GetLine().ToString().Contains(Word); }, 12.0);
			Check(TEXT("Интрото не издава дефекта"), [] { return !GetPlayer()->GetIntro()->GetLine().ToString().Contains(TEXT("дефект")); });
			Wait(1.4);
			const FString Name = FString::Printf(TEXT("00_intro_%d"), Number++);
			Do(TEXT("снимка"), [Name] { Shot(*Name); });
		}
		Add(TEXT("интрото свършва само"), [](double) { return !GetPlayer()->GetIntro(); }, 10.0);
		Check(TEXT("Траяло е под 60 секунди"), [this] { return FPlatformTime::Seconds() - SavedClock < 60.0; });
		StopRecording(TEXT("Intro"));
		Check(TEXT("После започва събуждането, а таймерът още стои"), [] { return !GetGameWorld()->IsPaused() && !GetHero()->IsAwake() && !GetCountdown()->IsRunning(); });
		WaitUntilAwake();
		Check(TEXT("Героят се събужда на пода, на мястото си"), [] { return FVector::Dist2D(GetHero()->GetActorLocation(), Electrical(150.0, -20.0, 90.0)) < 5.0 && FMath::Abs(GetHero()->GetActorLocation().Z + 210.0) < 5.0; });
		Check(TEXT("Интрото не е отнело от времето"), [] { return GetCountdown()->GetRemainingSeconds() > 3598.0; });
		Tap(EKeys::Tab);
		Wait(1.0);
		Do(TEXT("поглед към дихателния апарат"), [] { AimAt(Electrical(232.0, -68.0, 10.0)); });
		Wait(0.5);
		TakeShot(TEXT("04b_breather"));
		Check(TEXT("Важните предмети са в нивото точно по веднъж"), []
		{
			for (const TCHAR* Name : { TEXT("DA_Fuse_20"), TEXT("DA_Fuse_35"), TEXT("DA_Fuse_45"), TEXT("DA_Key_1"), TEXT("DA_AccessCard"), TEXT("DA_Logbook"), TEXT("DA_Tape"), TEXT("DA_Tape_2"), TEXT("DA_ReactorCard"), TEXT("DA_Phone"), TEXT("DA_Flashlight"),
				TEXT("DA_Locker_Tag"), TEXT("DA_Key_2"), TEXT("DA_Bunk_Spring"), TEXT("DA_Strap"), TEXT("DA_Long_Screwdriver") })
			{
				int32 Count = 0;
				for (AItemPickup* Pickup : TActorRange<AItemPickup>(GetGameWorld()))
				{
					Count += GetNameSafe(Pickup->GetItem()) == Name ? 1 : 0;
				}
				if (Count != 1)
				{
					UE_LOG(LogNerey, Error, TEXT("%s: %d"), Name, Count);
					return false;
				}
			}
			return true;
		});
	}

	static USaveSubsystem* GetSaves() { return GetGameWorld()->GetSubsystem<USaveSubsystem>(); }

	/** Натиска бутон от менюто, както мишката. */
	void Click(const TCHAR* Name)
	{
		Do(FString(TEXT("бутон ")) + Name, [this, Name = FName(Name)]
		{
			UButton* Button = GetPlayer()->GetMenu() ? GetPlayer()->GetMenu()->FindButton(Name) : nullptr;
			if (Test->TestTrue(FString::Printf(TEXT("Бутонът %s е на екрана и работи"), *Name.ToString()), Button && Button->GetIsEnabled()))
			{
				Button->OnClicked.Broadcast();
			}
		});
		Wait(0.3);
	}

	static bool IsPage(EMenuPage Page) { return GetPlayer() && GetPlayer()->GetMenu() && GetPlayer()->GetMenu()->GetPage() == Page; }

	/** От пускането на играта до интрото. */
	void PassMenu(const TCHAR* WarningShot = nullptr, const TCHAR* MenuShot = nullptr)
	{
		Add(TEXT("менюто"), [](double) { return IsPage(EMenuPage::Warning) || IsPage(EMenuPage::Main); }, 60.0);
		if (WarningShot)
		{
			Wait(1.0);
			// Само при първия тест в едно пускане: после предупреждението с право не се повтаря.
			Check(TEXT("Първо е предупреждението за мигащи светлини, а светът чака"), [] { return (IsPage(EMenuPage::Warning)) && GetGameWorld()->IsPaused(); });
			TakeShot(WarningShot);
		}
		Do(TEXT("разбрах"), []
		{
			if (IsPage(EMenuPage::Warning))
			{
				GetPlayer()->GetMenu()->FindButton(TEXT("WarningButton"))->OnClicked.Broadcast();
			}
		});
		if (MenuShot)
		{
			Wait(2.5);
			TakeShot(MenuShot);
		}
		Click(TEXT("NewGameButton"));
		Check(TEXT("Нова игра започва с интрото"), [] { return GetPlayer()->GetIntro() && !GetPlayer()->GetMenu(); });
	}

	void Escape()
	{
		// Менютата държат фокуса, затова Esc минава през Slate като от истинска клавиатура.
		Do(TEXT("Esc в менюто"), [] { FSlateApplication::Get().ProcessKeyDownEvent(FKeyEvent(EKeys::Escape, FModifierKeysState(), 0, false, 0, 0)); });
		Wait(0.3);
	}

	/** Записът, направен от тази игра след толкова загадки. */
	void LoadFromList(const TFunction<FString()> GetSlot)
	{
		Do(TEXT("избира запис от списъка"), [this, GetSlot]
		{
			const FString Slot = GetSlot();
			for (UWidget* Row : GetPlayer()->GetMenu()->GetSavesList()->GetAllChildren())
			{
				if (USaveRowWidget* Entry = Cast<USaveRowWidget>(Row); Entry && Entry->GetSlotName() == Slot)
				{
					Entry->GetButton()->OnClicked.Broadcast();
					return;
				}
			}
			Test->AddError(TEXT("Записът го няма в списъка: ") + Slot);
		});
		Wait(1.0);
		Add(TEXT("зареждане на записа"), [](double) { return GetHero() && GetHero()->IsAwake() && GetPhase() == EGamePhase::Playing; }, 30.0);
	}

	/** Менюто, настройките, подсказките, алармата, записът и връщането към по-стар запис. */
	void BuildSystemsSteps()
	{
		Add(TEXT("менюто"), [](double) { return IsPage(EMenuPage::Warning) || IsPage(EMenuPage::Main); }, 60.0);
		Do(TEXT("чисти следите от предишен тест"), []
		{
			for (const FSaveEntry& Entry : GetSaves()->ListSaves())
			{
				// Само записите с Test_ отпред: другите не са в този списък.
				check(Entry.Slot.StartsWith(TEXT("Test_")));
				UGameplayStatics::DeleteGameInSlot(Entry.Slot, 0);
			}
			IFileManager::Get().Delete(*USaveSubsystem::GetTimesPath());
		});
		Do(TEXT("разбрах"), [] { GetPlayer()->OpenMenu(EMenuPage::Main); });
		Wait(2.0);
		Check(TEXT("Без записи „Продължи“ е изключен"), [] { return !GetPlayer()->GetMenu()->FindButton(TEXT("ContinueButton"))->GetIsEnabled(); });
		TakeShot(TEXT("s01_menu"));
		Click(TEXT("CreditsButton"));
		TakeShot(TEXT("s02_credits"));
		Escape();
		Check(TEXT("Esc се връща в менюто"), [] { return IsPage(EMenuPage::Main); });

		// Настройките се връщат в края: файлът с тях е общ с играта на автора.
		Click(TEXT("SettingsButton"));
		TakeShot(TEXT("s03_settings"));
		Do(TEXT("помни настройките"), [this] { const UNereyUserSettings& S = UNereyUserSettings::Get(); OldLevel = S.GetGraphicsLevel(); OldVolume = S.Volume; OldMouse = S.MouseSpeed; bOldSubtitles = S.bSubtitles; bOldCalm = S.bCalm; });
		Click(TEXT("GraphicsButton"));
		Check(TEXT("Графиката се сменя веднага"), [this]
		{
			const UNereyUserSettings& S = UNereyUserSettings::Get();
			return S.GetGraphicsLevel() != OldLevel && Scalability::GetQualityLevels().EffectsQuality == S.GetVisualEffectQuality();
		});
		Click(TEXT("SubtitlesButton"));
		Click(TEXT("CalmButton"));
		Check(TEXT("Субтитрите и мигането се сменят"), [this] { return UNereyUserSettings::Get().bSubtitles != bOldSubtitles && UNereyUserSettings::Get().bCalm != bOldCalm; });
		Escape();
		Check(TEXT("Настройките са във файла"), [] 
		{
			// Направо от диска, както при следващо пускане.
			FString Text;
			const FString Path = FPaths::ConvertRelativePathToFull(FPaths::GeneratedConfigDir() / FPlatformProperties::PlatformName() / TEXT("GameUserSettings.ini"));
			FFileHelper::LoadFileToString(Text, *Path);
			const bool bSaved = Text.Contains(UNereyUserSettings::Get().bCalm ? TEXT("bCalm=True") : TEXT("bCalm=False")) || UNereyUserSettings::Get().bCalm == GetDefault<UNereyUserSettings>()->bCalm;
			const bool bCalm = UNereyUserSettings::Get().bCalm;
			UNereyUserSettings::Get().bCalm = !bCalm;
			UNereyUserSettings::Get().LoadSettings(true);
			UE_LOG(LogNerey, Display, TEXT("Settings file %s: %d, reloaded %d"), *Path, bSaved, UNereyUserSettings::Get().bCalm);
			return bSaved && UNereyUserSettings::Get().bCalm == bCalm;
		});
		RestoreSettings();

		Click(TEXT("NewGameButton"));
		WaitUntilAwake();
		Tap(EKeys::Tab);
		Wait(0.8);

		// Подсказки.
		Tap(EKeys::H);
		Wait(0.8);
		Check(TEXT("H вдига часовника и казва кога ще има подсказка"), [] { return GetHero()->GetWatch()->IsShowingHint() && GetHero()->GetWatch()->GetShownMessage().ToString().Contains(TEXT("ПОДСКАЗКА СЛЕД")); });
		Tap(EKeys::Tab);
		Do(TEXT("минават 3 минути"), [] { GetCountdown()->AdvanceBy(181.0); });
		Wait(0.3);
		Add(TEXT("Казва, че има подсказка, щом другият надпис изчезне"), [](double) { return GetHero()->GetHint().ToString().Contains(TEXT("H: подсказка")); }, 10.0);
		Tap(EKeys::H);
		Wait(1.0);
		Check(TEXT("Леката подсказка"), [] { return GetHero()->GetWatch()->GetShownMessage().ToString().Contains(TEXT("Огледай целия отсек")); });
		TakeShot(TEXT("s04_hint_light"));
		Do(TEXT("минават още 4 минути"), [] { GetCountdown()->AdvanceBy(240.0); });
		Tap(EKeys::H);
		Wait(0.3);
		TakeShot(TEXT("s05_hint_clear"));
		Tap(EKeys::H);
		Wait(0.3);
		Check(TEXT("Третата подсказка е решението"), [] { return GetHero()->GetWatch()->GetShownMessage().ToString().Contains(TEXT("35 A е в металния шкаф")); });
		TakeShot(TEXT("s06_hint_solution"));
		Tap(EKeys::Tab);
		Wait(2.0);
		Check(TEXT("Алармата е отстъпила"), [] { return FindActor<AAlarmSpeaker>([](AAlarmSpeaker& A) { return A.GetVolume() < 0.1f; }) != nullptr; });

		// Загадка 1 направо, после запис.
		Do(TEXT("бушони и лост"), [this]
		{
			int32 Slot = 0;
			for (const int32 Amps : { 20, 35, 45 })
			{
				const FString Path = FString::Printf(TEXT("/Game/Nerey/Items/DA_Fuse_%d.DA_Fuse_%d"), Amps, Amps);
				AItemPickup* Pickup = FindActor<AItemPickup>([&](AItemPickup& P) { return P.GetItem() && P.GetItem()->GetPathName() == Path; });
				GetPanel()->InsertFuse(Slot++, Pickup->GetItem());
				Pickup->Destroy();
			}
			AItemPickup* Torch = FindActor<AItemPickup>([](AItemPickup& P) { return GetNameSafe(P.GetItem()) == TEXT("DA_Flashlight"); });
			Torch->Interact(*GetHero(), nullptr);
			AItemPickup* Spare = FindActor<AItemPickup>([](AItemPickup& P) { return GetNameSafe(P.GetItem()) == TEXT("DA_Fuse_60"); });
			Spare->Interact(*GetHero(), nullptr);
			GetHero()->SetActorLocation(Electrical(430.0, 120.0, 92.0), false, nullptr, ETeleportType::TeleportPhysics);
			GetPanel()->PullLever();
		});
		Tap(EKeys::F);
		Add(TEXT("решена"), [](double) { return GetPanel()->IsSolved(); }, 4.0);
		Check(TEXT("Записът е направен веднага"), [this] { FirstSlot = GetSaves()->GetLastSlot(); return FirstSlot.StartsWith(TEXT("Test_")) && FirstSlot.EndsWith(TEXT("_1")) && GetSaves()->GetSecondsSinceSave() < 2.0; });
		Do(TEXT("време и място на записа"), [this] { SavedTime = GetCountdown()->GetRemainingSeconds(); SavedPlace = GetHero()->GetActorLocation(); });
		Wait(0.8);
		TakeShot(TEXT("s07_saved"));
		Check(TEXT("Файлът с времената има първата загадка"), []
		{
			FString Text;
			TArray<FString> Lines;
			FFileHelper::LoadFileToString(Text, *USaveSubsystem::GetTimesPath());
			Text.ParseIntoArrayLines(Lines);
			UE_LOG(LogNerey, Display, TEXT("Puzzle times: %s"), Lines.Num() == 2 ? *Lines[1] : TEXT("?"));
			return Lines.Num() == 2 && Lines[1].Contains(TEXT(";1;Електроотсек;07:")) && Lines[1].Contains(TEXT(";3;"));
		});

		// Загадка 2 и втори запис.
		Wait(1.1);
		Do(TEXT("код 1409"), [] { GetHero()->SetActorLocation(FVector(872.0, 215.0, 92.0), false, nullptr, ETeleportType::TeleportPhysics); for (const int32 Digit : { 1, 4, 0, 9 }) { GetSafe()->PressButton(Digit); } });
		Add(TEXT("сейфът е отворен"), [](double) { return GetSafe()->IsSolved(); }, 4.0);
		Do(TEXT("втори запис"), [this] { SecondSlot = GetSaves()->GetLastSlot(); });
		Check(TEXT("Двата записа се пазят"), [this] { return SecondSlot != FirstSlot && GetSaves()->ListSaves().Num() == 2; });

		// Назад към първия запис, от паузата.
		Tap(EKeys::Escape);
		Wait(0.3);
		Do(TEXT("настройки от паузата"), [] { GetPlayer()->GetScreen()->GetSettingsButton()->OnClicked.Broadcast(); });
		Wait(0.3);
		Check(TEXT("Настройките са върху паузата"), [] { return IsPage(EMenuPage::Settings) && GetGameWorld()->IsPaused(); });
		TakeShot(TEXT("s08_pause_settings"));
		Escape();
		Check(TEXT("Esc се връща в паузата, а не в играта"), [] { return !GetPlayer()->GetMenu() && GetPlayer()->GetScreen() && GetGameWorld()->IsPaused(); });
		TakeShot(TEXT("s09_pause"));
		Do(TEXT("записи от паузата"), [] { GetPlayer()->GetScreen()->GetSavesButton()->OnClicked.Broadcast(); });
		Wait(0.3);
		TakeShot(TEXT("s10_saves"));
		LoadFromList([this] { return FirstSlot; });
		Check(TEXT("Времето е от записа"), [this] { return FMath::Abs(GetCountdown()->GetRemainingSeconds() - SavedTime) < 2.5 && GetCountdown()->IsRunning(); });
		Check(TEXT("Героят е на мястото си, буден и с предметите си"), [this] { return FVector::Dist(GetHero()->GetActorLocation(), SavedPlace) < 5.0 && HasItem(TEXT("DA_Fuse_60")) && GetHero()->HasFlashlight(); });
		Check(TEXT("Токът е върнат, вратата е отворена"), []
		{
			return GetPanel()->IsSolved() && FindActor<ANereyAtmosphere>([](ANereyAtmosphere& A) { return A.HasPower(); })
				&& !FindActor<ASparkSource>([](ASparkSource& A) { return A.IsActive(); })
				&& FindActor<AHingedDoor>([](AHingedDoor& D) { return D.GetActorLocation().Z < -150.0 && FMath::Abs(D.GetActorLocation().X - 280.0) < 30.0 && D.IsFullyOpen(); });
		});
		Check(TEXT("Взетото го няма, а сейфът пак е заключен"), []
		{
			return !FindActor<AItemPickup>([](AItemPickup& P) { return GetNameSafe(P.GetItem()) == TEXT("DA_Fuse_20") || GetNameSafe(P.GetItem()) == TEXT("DA_Fuse_60") || GetNameSafe(P.GetItem()) == TEXT("DA_Flashlight"); })
				&& FindActor<AItemPickup>([](AItemPickup& P) { return GetNameSafe(P.GetItem()) == TEXT("DA_AccessCard"); }) && !GetSafe()->IsSolved();
		});
		Check(TEXT("Историята е на загадка 1, без нов запис"), [] { return GetGameWorld()->GetSubsystem<UStorySubsystem>()->GetProgress() == 1 && GetSaves()->ListSaves().Num() == 2; });
		Do(TEXT("поглед към вратата"), [] { AimAt(Electrical(700.0, 0.0, 120.0)); });
		Wait(1.0);
		TakeShot(TEXT("s11_restored"));
		WalkTo(TEXT("стълбището"), [] { return Electrical(640.0, 0.0, 100.0); }, 30.f);
		Check(TEXT("От записа се играе нататък"), [] { return FVector::Dist2D(GetHero()->GetActorLocation(), Electrical(640.0, 0.0, 100.0)) < 35.0; });

		// Записът от всяка следваща загадка: 3 и 4 направо от състоянието им.
		Do(TEXT("загадки 2, 3 и 4 наведнъж"), []
		{
			for (const int32 Digit : { 1, 4, 0, 9 }) { GetSafe()->PressButton(Digit); }
		});
		Add(TEXT("загадка 2"), [](double) { return GetSafe()->IsSolved(); }, 4.0);
		for (const int32 Valve : { 0, 1, 0, 1 })
		{
			Add(TEXT("вентил"), [Valve](double) { return GetValves()->TurnValve(Valve); }, 4.0);
		}
		Add(TEXT("загадка 3"), [](double) { return GetValves()->IsSolved(); }, 4.0);
		Do(TEXT("при терминала"), [] { GetHero()->SetActorLocation(FVector(2340.0, -15.0, 92.0), false, nullptr, ETeleportType::TeleportPhysics); });
		Wait(0.5);
		EnterCode(TEXT("725"), [] { return GetTerminal(); });
		Add(TEXT("загадка 4"), [](double) { return GetTerminal()->IsSolved(); }, 4.0);
		Do(TEXT("последният запис"), [this] { SecondSlot = GetSaves()->GetLastSlot(); });
		Check(TEXT("Нито един запис не е презаписан"), [] { return GetSaves()->ListSaves().Num() == 5; });
		Do(TEXT("загуба"), [] { GetCountdown()->AdvanceBy(5000.0); });
		Wait(0.5);
		TakeShot(TEXT("s12_lost"));
		// Проблясъкът, думите, резултатът и авторите: всяка част се прескача.
		for (int32 Part = 0; Part < 4; ++Part)
		{
			Tap(EKeys::SpaceBar);
			Wait(0.2);
		}
		Wait(1.0);
		Add(TEXT("главното меню"), [](double) { return IsPage(EMenuPage::Main); }, 20.0);
		Check(TEXT("Предупреждението не се повтаря"), [] { return IsPage(EMenuPage::Main); });
		Click(TEXT("ContinueButton"));
		TakeShot(TEXT("s13_continue"));
		LoadFromList([this] { return SecondSlot; });
		Check(TEXT("След загуба се продължава от запис: терминалът, парата и часовникът са както преди"), []
		{
			return GetTerminal()->IsSolved() && GetTerminal()->GetShownText().ToString().Contains(TEXT("САМОУНИЩОЖЕНИЕТО")) && !GetLeak()->IsActive()
				&& GetHero()->GetWatch()->GetShownMessage().ToString().Contains(TEXT("725")) && GetGameWorld()->GetSubsystem<UStorySubsystem>()->GetProgress() == 4;
		});
		Add(TEXT("вратата към прохода е отворена"), [](double) { return GetBypassDoor()->IsFullyOpen(); }, 5.0);
		Do(TEXT("поглед към терминала"), [] { AimAt(FVector(2340.0, -105.0, 142.0)); });
		Wait(0.7);
		TakeShot(TEXT("s14_restored_radio"));
		WalkTo(TEXT("средата на радиорубката"), [] { return FVector(2340.0, 0.0, 100.0); }, 10.f);
		WalkTo(TEXT("тамбура"), [] { return FVector(2570.0, 0.0, 100.0); }, 15.f);
		Check(TEXT("Пътят след записа е свободен"), [] { return GetHero()->GetActorLocation().X > 2540.0; });

		// Загадка 5 и записът след нея.
		Do(TEXT("карта и дума за вратата"), []
		{
			GetHero()->ReceiveItem(LoadObject<UItemDefinition>(nullptr, TEXT("/Game/Nerey/Items/DA_ReactorCard.DA_ReactorCard")));
			GetLock()->Interact(*GetHero(), GetLock()->GetReaderPart());
			for (const TCHAR Letter : GetLock()->GetWord()) { GetLock()->PressKey(Letter - TEXT('A')); }
		});
		Add(TEXT("вратата на реактора се отваря"), [](double) { return GetReactorDoor()->IsFullyOpen(); }, 8.0);
		Do(TEXT("при реактора"), [] { GetHero()->SetActorLocation(FVector(-1950.0, 0.0, 92.0), false, nullptr, ETeleportType::TeleportPhysics); });
		Wait(0.5);
		Do(TEXT("лостовете на А4 Б4 В3"), []
		{
			for (int32 Step = 0; Step < 3; ++Step)
			{
				GetReactor()->MoveLever(1, true);
				GetReactor()->MoveLever(0, true);
				GetReactor()->MoveLever(2, true);
			}
		});
		Add(TEXT("клапанът отказва"), [](double) { return GetReactor()->GetHold().bFault; }, 25.0);
		Do(TEXT("В на 5"), [] { GetReactor()->MoveLever(2, true); GetReactor()->MoveLever(2, true); });
		Add(TEXT("загадка 5"), [](double) { return GetReactor()->IsSolved(); }, 25.0);
		Do(TEXT("записът след реактора"), [this] { SecondSlot = GetSaves()->GetLastSlot(); SavedPlace = GetHero()->GetActorLocation(); });
		Check(TEXT("Има запис след загадка 5"), [this] { return SecondSlot.EndsWith(TEXT("_5")); });
		Tap(EKeys::Escape);
		Wait(0.3);
		Do(TEXT("записи от паузата"), [] { GetPlayer()->GetScreen()->GetSavesButton()->OnClicked.Broadcast(); });
		Wait(0.3);
		LoadFromList([this] { return SecondSlot; });
		Check(TEXT("От записа реакторът работи и героят е пред пулта"), [this]
		{
			return GetReactor()->IsSolved() && GetReactor()->IsGreen() && GetReactor()->GetLever(2) == 5 && FVector::Dist(GetHero()->GetActorLocation(), SavedPlace) < 5.0
				&& GetGameWorld()->GetSubsystem<UStorySubsystem>()->GetProgress() == 5;
		});
		Check(TEXT("Ключалката и вратата на реактора са отворени и от запис"), [] { return GetLock()->IsSolved() && !GetReactorDoor()->IsLocked() && GetReactorDoor()->IsFullyOpen(); });
		CheckReactorPower();
		Do(TEXT("поглед към уредите"), [] { AimAt(FVector(-2085.0, 0.0, 118.0)); });
		Wait(0.7);
		TakeShot(TEXT("s15_restored_reactor"));

		// Загадка 6 и записът след нея. Ключовете и пружината се дават направо.
		Do(TEXT("при ключ 1"), []
		{
			GetHero()->SetActorLocation(FVector(-1270.0, -372.0, 92.0), false, nullptr, ETeleportType::TeleportPhysics);
			for (const TCHAR* Name : { TEXT("DA_Key_1"), TEXT("DA_Key_2"), TEXT("DA_Bunk_Spring") })
			{
				if (!HasItem(Name)) { GetHero()->ReceiveItem(LoadObject<UItemDefinition>(nullptr, *FString::Printf(TEXT("/Game/Nerey/Items/%s.%s"), Name, Name))); }
			}
		});
		Wait(0.4);
		UseLock(0);
		Choose(TEXT("DA_Bunk_Spring"));
		UseLock(0);
		Do(TEXT("при ключ 2"), [] { GetHero()->SetActorLocation(FVector(-890.0, -372.0, 92.0), false, nullptr, ETeleportType::TeleportPhysics); });
		Wait(0.4);
		UseLock(1);
		HoldKey(1);
		Add(TEXT("пултът е отключен"), [](double) { return GetLaunch()->GetLaunchLock().IsOpen(); }, 5.0);
		ReleaseKey();
		Do(TEXT("код"), [] { for (const int32 Digit : { 7, 2, 5 }) { GetLaunch()->PressButton(Digit); } });
		Add(TEXT("кодът е приет"), [](double) { return GetLaunch()->IsCodeAccepted(); }, 2.0);
		Do(TEXT("превключвателите"), [] { for (const int32 Missile : { 2, 4, 1, 3 }) { GetLaunch()->FlipSwitch(Missile); } });
		Check(TEXT("Загадка 6 има запис"), [this] { SecondSlot = GetSaves()->GetLastSlot(); return GetLaunch()->IsSolved() && SecondSlot.EndsWith(TEXT("_6")); });
		Tap(EKeys::Escape);
		Wait(0.3);
		Do(TEXT("записи от паузата"), [] { GetPlayer()->GetScreen()->GetSavesButton()->OnClicked.Broadcast(); });
		Wait(0.3);
		LoadFromList([this] { return SecondSlot; });
		Check(TEXT("От записа изстрелването е спряно, ключовете са в пулта, а люкът е отворен"), []
		{
			return GetLaunch()->IsSolved() && GetLaunch()->IsTurned(0) && GetLaunch()->HasKey(1) && !HasItem(TEXT("DA_Key_1")) && !HasItem(TEXT("DA_Bunk_Spring"))
				&& GetBallastHatch()->IsFullyOpen() && GetGameWorld()->GetSubsystem<UStorySubsystem>()->IsLaunchStopped();
		});
		Check(TEXT("И часовникът го помни"), [] { return GetHero()->GetWatch()->GetShownMessage().ToString().Contains(TEXT("ИЗСТРЕЛВАНЕ: ОТМЕНЕНО")); });
		Do(TEXT("поглед към пулта"), [] { AimAt(FVector(-1080.0, -476.0, 135.0)); });
		Wait(0.7);
		TakeShot(TEXT("s16_restored_launch"));

		// Загадка 7: запис по средата, после до края и пак запис.
		Do(TEXT("при баласта"), [] { GetHero()->SetActorLocation(FVector(-605.0, 0.0, -208.0), false, nullptr, ETeleportType::TeleportPhysics); });
		Wait(0.5);
		const auto Release = [this](int32 Missile)
		{
			Do(TEXT("ракета"), [Missile] { GetBallast()->SelectMissile(Missile); GetBallast()->ReleaseSelected(); });
			WaitRelease(FReleaseTimeline::Lift + 0.2f);
			Do(TEXT("помпите"), []
			{
				for (int32 Axis = 0; Axis < 2; ++Axis)
				{
					const int32 Tilt = GetBallast()->GetRule().GetTilt()[Axis];
					for (int32 Step = 0; Step < FMath::Abs(Tilt); ++Step) { GetBallast()->StartPump(Axis, FMath::Sign(Tilt)); }
				}
			});
			WaitRelease(FReleaseTimeline::End);
		};
		Release(1);
		Check(TEXT("Записът по средата е направен"), [this] { SecondSlot = GetSaves()->GetLastSlot(); return SecondSlot.EndsWith(TEXT("_6")) && GetSaves()->ListSaves()[0].Part == 1; });
		Tap(EKeys::Escape);
		Wait(0.3);
		Do(TEXT("записи от паузата"), [] { GetPlayer()->GetScreen()->GetSavesButton()->OnClicked.Broadcast(); });
		Wait(0.3);
		TakeShot(TEXT("s17_middle_save"));
		LoadFromList([this] { return SecondSlot; });
		Check(TEXT("От записа по средата: ракета 1 е на дъното, помпите са където бяха"), []
		{
			return GetBallast()->GetRule().Released == TArray<int32>({ 1 }) && GetBallast()->GetRule().Pump == FIntPoint(2, -2) && GetBallast()->GetRule().IsLevel() && !GetBallast()->IsSolved()
				&& GetSea()->IsLaunched(1) && !GetSea()->IsLaunched(4) && GetGameWorld()->GetSubsystem<UStorySubsystem>()->GetProgress() == 6;
		});
		Release(4);
		Release(2);
		Release(3);
		Add(TEXT("загадка 7"), [](double) { return GetBallast()->IsSolved(); }, 3.0);
		Do(TEXT("записът след нея"), [this] { SecondSlot = GetSaves()->GetLastSlot(); });
		Tap(EKeys::Escape);
		Wait(0.3);
		Do(TEXT("записи от паузата"), [] { GetPlayer()->GetScreen()->GetSavesButton()->OnClicked.Broadcast(); });
		Wait(0.3);
		LoadFromList([this] { return SecondSlot; });
		Check(TEXT("От записа след загадка 7 мостикът е отключен, а часовникът помни задачата"), [this]
		{
			return SecondSlot.EndsWith(TEXT("_7")) && GetBallast()->IsSolved() && !GetBridgeHatch()->IsLocked() && GetSea()->IsLaunched(3)
				&& GetHero()->GetWatch()->GetShownMessage().ToString().Contains(TEXT("ПОНЕ 3 КМ")) && GetLaunch()->GetStatusText().ToString().Contains(TEXT("ШАХТИТЕ СА ПРАЗНИ"));
		});

		// Записът след загадка 8: заключено под 3 км.
		Do(TEXT("заключване под 3 км"), [] { GetHelm()->PlaceBoat({ 1200.0, 120.0 }, 0.0); GetHelm()->PullLock(); GetHelm()->PullLock(); });
		Wait(0.5);
		Do(TEXT("записът след нея"), [this] { SecondSlot = GetSaves()->GetLastSlot(); });
		Tap(EKeys::Escape);
		Wait(0.3);
		Do(TEXT("записи от паузата"), [] { GetPlayer()->GetScreen()->GetSavesButton()->OnClicked.Broadcast(); });
		Wait(0.3);
		LoadFromList([this] { return SecondSlot; });
		Check(TEXT("От записа след загадка 8: изборът и мястото са същите, люкът е отключен"), [this]
		{
			return SecondSlot.EndsWith(TEXT("_8")) && GetHelm()->IsSolved() && !GetHelm()->IsSafe() && !GetCapsuleHatch()->IsLocked() && FMath::IsNearlyEqual(GetSea()->GetBoat().GetLocation().X, 120000.0, 10.0)
				&& GetHero()->GetWatch()->GetShownMessage().ToString().Contains(TEXT("НАМЕРИ СПАСИТЕЛНАТА КАПСУЛА"));
		});

		// Последните 10 минути.
		Do(TEXT("последните минути"), [] { GetCountdown()->AdvanceBy(GetCountdown()->GetRemainingSeconds() - 60.0); });
		Wait(3.0);
		Check(TEXT("Алармата се усилва в последните 10 минути"), [] { return FindActor<AAlarmSpeaker>([](AAlarmSpeaker& A) { return A.GetVolume() > 0.4f; }) != nullptr; });

		// Настройките действат в самата игра.
		Do(TEXT("запис на звука: пълна сила"), [] { UAudioMixerBlueprintLibrary::StartRecordingOutput(GetGameWorld(), 10.f); });
		Wait(2.5);
		Do(TEXT("звук на 10%"), [] { UNereyUserSettings::Get().Volume = 0.1f; GetPlayer()->ApplySettings(); });
		Wait(2.5);
		StopRecording(TEXT("Volume"));
		Do(TEXT("мишка 100%"), [this] { SavedLook = GetPlayer()->GetControlRotation(); SendKey(EKeys::MouseX, IE_Axis, 100.f); });
		Wait(0.2);
		Do(TEXT("мишка 200%"), [this] { Farthest = (GetPlayer()->GetControlRotation() - SavedLook).GetNormalized().Yaw; SavedLook = GetPlayer()->GetControlRotation(); UNereyUserSettings::Get().MouseSpeed = 2.f; SendKey(EKeys::MouseX, IE_Axis, 100.f); });
		Wait(0.2);
		Check(TEXT("Скоростта на мишката действа"), [this] { return FMath::IsNearlyEqual((GetPlayer()->GetControlRotation() - SavedLook).GetNormalized().Yaw, Farthest * 2.0, 0.2); });
		const auto Subtitle = []
		{
			TArray<UUserWidget*> Found;
			UWidgetBlueprintLibrary::GetAllWidgetsOfClass(GetGameWorld(), Found, UHUDWidget::StaticClass(), true);
			return Found.IsEmpty() ? FString(TEXT("?")) : Found[0]->WidgetTree->FindWidget<UTextBlock>(TEXT("SubtitleText"))->GetText().ToString();
		};
		Do(TEXT("реплика"), [] { GetHero()->SetSubtitle(INVTEXT("Проба")); });
		Wait(0.2);
		Check(TEXT("Субтитрите се виждат"), [Subtitle] { return Subtitle() == TEXT("Проба"); });
		Do(TEXT("без субтитри"), [] { UNereyUserSettings::Get().bSubtitles = false; });
		Wait(0.2);
		Check(TEXT("Субтитрите са спрени"), [Subtitle] { return Subtitle().IsEmpty(); });
		RestoreSettings();
	}

	void RestoreSettings()
	{
		Do(TEXT("връща настройките"), [this]
		{
			UNereyUserSettings& S = UNereyUserSettings::Get();
			S.SetGraphicsLevel(OldLevel);
			S.Volume = OldVolume;
			S.MouseSpeed = OldMouse;
			S.bSubtitles = bOldSubtitles;
			S.bCalm = bOldCalm;
			S.ApplyNonResolutionSettings();
			S.SaveSettings();
			GetPlayer()->ApplySettings();
		});
		Wait(0.5);
	}

	void StopRecording(const TCHAR* Name)
	{
		// Записът е в Saved/BouncedWavFiles, за да се провери силата на звука.
		Do(TEXT("край на звукозаписа"), [Name] { UAudioMixerBlueprintLibrary::StopRecordingOutput(GetGameWorld(), EAudioRecordingExportType::WavFile, Name, FString()); });
	}

	void PullLever()
	{
		Use(TEXT("лоста"), [] { return GetPanel()->GetLeverPart()->Bounds.Origin; },
			[](UPrimitiveComponent* Part) { return Part == GetPanel()->GetLeverPart(); });
	}

	void Check(const FString& What, TFunction<bool()> Condition)
	{
		Do(What, [this, What, Condition] { Test->TestTrue(What, Condition()); });
	}

	void WaitUntilAwake()
	{
		Add(TEXT("събуждане"), [](double)
		{
			if (GetPlayer())
			{
				GetPlayer()->SkipIntro();
			}
			return GetHero() && GetHero()->IsAwake();
		}, 60.0);
	}

	void BuildSteps()
	{
		Add(TEXT("зареждане"), [](double) { return GetHero() != nullptr; }, 60.0);
		Do(TEXT("начало на звукозаписа"), [] { UAudioMixerBlueprintLibrary::StartRecordingOutput(GetGameWorld(), 210.f); });
		PassMenu(TEXT("00_warning"), TEXT("01_menu"));
		Wait(1.0);
		Check(TEXT("Играта започва с интрото, а светът чака"), [] { return GetPlayer()->GetIntro() && GetGameWorld()->IsPaused() && !GetCountdown()->IsRunning(); });
		Do(TEXT("интервал прескача интрото"), [] { FSlateApplication::Get().ProcessKeyDownEvent(FKeyEvent(EKeys::SpaceBar, FModifierKeysState(), 0, false, 0, 0)); });
		Wait(0.1);
		Check(TEXT("Интрото е прескочено"), [] { return !GetPlayer()->GetIntro() && !GetGameWorld()->IsPaused(); });
		Add(TEXT("първо отваряне на очите"), [](double) { return GetHero()->GetEyeOpenness() > 0.6f; });
		TakeShot(TEXT("02_waking"));
		Check(TEXT("Таймерът не тече преди събуждане"), [] { return !GetCountdown()->IsRunning(); });
		WaitUntilAwake();
		Check(TEXT("Героят се събужда на пода, на мястото си"), [] { return FVector::Dist2D(GetHero()->GetActorLocation(), Electrical(150.0, -20.0, 90.0)) < 5.0 && FMath::Abs(GetHero()->GetActorLocation().Z + 210.0) < 5.0; });
		Check(TEXT("Таймерът тръгва от 60:00"), [] { return GetCountdown()->IsRunning() && GetCountdown()->GetRemainingSeconds() > 3598.0; });
		Wait(1.0);
		TakeShot(TEXT("03_watch"));
		Check(TEXT("Часовникът е вдигнат"), [] { return GetHero()->GetWatch()->IsRaised(); });
		Check(TEXT("Погледът слиза към часовника"), [] { return GetHero()->GetCamera()->GetComponentRotation().Pitch < -20.0; });
		Tap(EKeys::Tab);
		Wait(0.7);
		Check(TEXT("Tab сваля часовника"), [] { return !GetHero()->GetWatch()->IsRaised(); });
		Do(TEXT("ъгъл на погледа"), []
		{
			// Ако и ControlRotation е наклонен, погледът го е наклонила истинската мишка, а не часовникът.
			UE_LOG(LogNerey, Display, TEXT("Playthrough: camera pitch %.2f, control %s, raise %.2f"), GetHero()->GetCamera()->GetComponentRotation().Pitch,
				*GetPlayer()->GetControlRotation().ToCompactString(), GetHero()->GetWatch()->GetRaise());
		});
		Check(TEXT("Погледът се връща прав"), [] { return FMath::Abs(GetHero()->GetCamera()->GetComponentRotation().Pitch) < 1.0; });
		Do(TEXT("поглед към вратата"), [] { AimAt(Electrical(700.0, 0.0, 120.0)); });
		Wait(0.5);
		TakeShot(TEXT("04_emergency_light"));
		Do(TEXT("мишка надясно и нагоре"), [this]
		{
			SavedLook = GetPlayer()->GetControlRotation();
			SendKey(EKeys::MouseX, IE_Axis, 100.f);
			SendKey(EKeys::MouseY, IE_Axis, 100.f);
		});
		Wait(0.2);
		Check(TEXT("Мишката върти погледа"), [this]
		{
			const FRotator Turn = (GetPlayer()->GetControlRotation() - SavedLook).GetNormalized();
			return Turn.Yaw > 1.0 && Turn.Pitch > 1.0;
		});
		Tap(EKeys::F);
		Check(TEXT("Няма фенер, преди да е взет"), [] { return !GetHero()->IsFlashlightOn(); });

		PickUp(TEXT("DA_Flashlight"), TEXT("05_flashlight_on_floor"));
		Tap(EKeys::F);
		Check(TEXT("Фенерът свети"), [] { return GetHero()->IsFlashlightOn(); });
		Do(TEXT("ниво на графиката"), [] { ApplyGraphicsParam(*GetPlayer()); });
		Wait(1.0);
		Do(TEXT("начало на измерването"), [this] { bMeasure = true; });
		Do(TEXT("поглед към стаята"), [] { AimAt(Electrical(600.0, 60.0, 110.0)); });
		Wait(0.6);
		TakeShot(TEXT("06_flashlight"));

		WalkTo(TEXT("вратата"), [] { return Electrical(690.0, 0.0, 100.0); }, 90.f);
		Check(TEXT("Вратата е заключена"), [] { return FindActor<AHingedDoor>([](AHingedDoor& D) { return D.IsLocked(); }) != nullptr; });
		Wait(0.3);
		TakeShot(TEXT("07_locked_door"));

		Check(TEXT("Стъпките се чуват"), [] { return GetHero()->GetStepCount() >= 3; });
		Check(TEXT("Кутията искри, докато няма ток"), [] { return FindActor<ASparkSource>([](ASparkSource& A) { return A.IsActive(); }) != nullptr; });
		WalkTo(TEXT("ъгъла"), [] { return Electrical(600.0, -80.0, 100.0); }, 20.f);
		PickUp(TEXT("DA_Fuse_45"), TEXT("08_fuse_45"));
		WalkTo(TEXT("масата"), [] { return Electrical(320.0, -80.0, 100.0); }, 20.f);
		PickUp(TEXT("DA_Fuse_20"), TEXT("09_fuse_20"));
		PickUp(TEXT("DA_Fuse_10"), TEXT("10_fuse_10"));
		WalkTo(TEXT("задната стена"), [] { return Electrical(90.0, -70.0, 100.0); }, 20.f);
		PickUp(TEXT("DA_Fuse_60"), TEXT("11_fuse_60"));
		WalkTo(TEXT("шкафа"), [] { return Electrical(150.0, 40.0, 100.0); }, 20.f);
		const auto LockerCenter = [] { return Electrical(135.0, 155.0, 110.0); };
		Do(TEXT("поглед към шкафа"), [LockerCenter] { AimAt(LockerCenter()); });
		Wait(0.4);
		TakeShot(TEXT("12_locker"));
		Use(TEXT("шкафа"), LockerCenter, [](UPrimitiveComponent* Part) { return Part->GetOwner()->IsA<AHingedDoor>(); });
		Wait(1.2);
		PickUp(TEXT("DA_Fuse_35"), TEXT("13_fuse_35"));
		Check(TEXT("Всичките 5 бушона са в инвентара"), [] { return GetHero()->GetInventory()->GetItems().Num() == 5; });

		WalkTo(TEXT("средата"), [] { return Electrical(400.0, 0.0, 100.0); }, 25.f);
		WalkTo(TEXT("таблото"), [] { return Electrical(430.0, 185.0, 100.0); }, 92.f);
		Do(TEXT("поглед към таблото"), [] { AimAt(GetPanel()->GetActorLocation()); });
		Wait(0.5);
		TakeShot(TEXT("14_panel"));

		// Под 100: лампите примигват и гаснат.
		InsertFuse(0, 10);
		InsertFuse(1, 20);
		InsertFuse(2, 35);
		TakeShot(TEXT("15_three_fuses"));
		PullLever();
		Add(TEXT("примигване"), [](double)
		{
			return FindActor<ANereyLamp>([](ANereyLamp& L) { return L.GetBrightness() > 0.3f && L.GetBrightness() < 1.f; }) != nullptr;
		}, 4.0);
		TakeShot(TEXT("16_too_low"));
		Wait(3.0);
		Check(TEXT("65 A не решава загадката"), [] { return !GetPanel()->IsSolved(); });

		// Над 100: искра. 60+20+35 = 115.
		UseSlot(0);
		InsertFuse(0, 60);
		PullLever();
		Wait(0.22);
		TakeShot(TEXT("17_too_high"));
		Wait(2.0);
		Check(TEXT("115 A не решава загадката"), [] { return !GetPanel()->IsSolved(); });

		// Точно 100 в разбъркан ред: 45+20+35.
		UseSlot(0);
		InsertFuse(0, 45);

		// Пауза преди решението.
		Tap(EKeys::Escape);
		Wait(0.3);
		Do(TEXT("време при пауза"), [this] { SavedTime = GetCountdown()->GetRemainingSeconds(); });
		Wait(1.5);
		Check(TEXT("Паузата спира таймера"), [this] { return GetPlayer()->GetScreen() && GetCountdown()->GetRemainingSeconds() == SavedTime; });
		TakeShot(TEXT("18_pause"));
		// Менюто държи фокуса, затова Esc минава през Slate като от истинска клавиатура.
		Do(TEXT("Esc затваря паузата"), []
		{
			FSlateApplication::Get().ProcessKeyDownEvent(FKeyEvent(EKeys::Escape, FModifierKeysState(), 0, false, 0, 0));
		});
		Wait(0.1);
		Check(TEXT("Паузата е затворена"), [] { return !GetPlayer()->GetScreen() && !GetGameWorld()->IsPaused(); });
		Wait(0.5);
		Check(TEXT("След пауза таймерът продължава"), [this]
		{
			const double Spent = SavedTime - GetCountdown()->GetRemainingSeconds();
			return Spent > 0.2 && Spent < 1.0;
		});

		PullLever();
		Wait(3.0);
		Check(TEXT("100 A решава загадката"), [] { return GetPanel()->IsSolved(); });
		TakeShot(TEXT("19_solved_panel"));
		Check(TEXT("С тока тръгва и вентилацията, а искрите спират"), []
		{
			return FindActor<ANereyAtmosphere>([](ANereyAtmosphere& A) { return A.HasPower(); })
				&& !FindActor<ASparkSource>([](ASparkSource& A) { return A.IsActive(); });
		});
		Check(TEXT("Аварийните лампи са угасени, а другите светят"), []
		{
			// Червената лампа в коридора с пара чака загадка 3.
			return FindActor<ANereyLamp>([](ANereyLamp& L)
			{
				// Ракетният отсек и реакторът чакат загадка 5: там свети само аварийното.
				const FVector Place = L.GetActorLocation();
				const bool bReactor = Place.X < -434.0 && Place.Z > -100.0;
				const bool bWaiting = L.IsEmergency() && Place.X > 1034.0;
				return L.GetBrightness() != (bWaiting || L.IsEmergency() == bReactor ? 1.f : 0.f);
			}) == nullptr;
		});
		Do(TEXT("поглед към вратата"), [] { AimAt(Electrical(700.0, 0.0, 120.0)); });
		Wait(1.8);
		TakeShot(TEXT("20_power_back"));
		WalkTo(TEXT("прага"), [] { return Electrical(640.0, 0.0, 100.0); }, 25.f);
		WalkTo(TEXT("стълбището"), [] { return FVector(345.0, 0.0, -200.0); }, 15.f);
		Do(TEXT("поглед нагоре"), [] { AimAt(FVector(640.0, 0.0, 60.0)); });
		Wait(0.5);
		TakeShot(TEXT("20b_stairs"));
		WalkTo(TEXT("горната площадка"), [] { return FVector(672.0, 0.0, 100.0); }, 12.f);
		Check(TEXT("Стълбата води на средната палуба"), [] { return FMath::Abs(GetHero()->GetActorLocation().Z - 88.0) < 12.0; });
		LookAtSign(TEXT("НЕРЕЙ: ОТСЕЦИ"), TEXT("20c_map"));
		WalkTo(TEXT("обратно надолу"), [] { return FVector(345.0, 0.0, 100.0); }, 15.f);
		Check(TEXT("По стълбата се и слиза"), [] { return GetHero()->GetActorLocation().Z < -190.0; });
		WalkTo(TEXT("пак нагоре"), [] { return FVector(672.0, 0.0, 100.0); }, 12.f);
		PlayPuzzle2();
		PlayPuzzle3(TEXT("АБАБ"));
		PlayPuzzle4();
		Check(TEXT("Историята е стигнала до загадка 4"), [] { return GetGameWorld()->GetSubsystem<UStorySubsystem>()->GetProgress() == 4; });
		StopRecording(TEXT("Playthrough"));
		WalkToTheEnd();
		RememberSeen(false);
		PullRelease();
		Check(TEXT("Загадки 1 до 9 са решени поред"), [] { return GetGameWorld()->GetSubsystem<UStorySubsystem>()->GetProgress() == 9; });
		WatchLaunch();
		Do(TEXT("край на измерването"), [this] { bMeasure = false; });
		CheckEnding(TEXT("добър"), { TEXT("Войната не започна") }, TEXT("h1_good"));
		ForgetSeen();

		// Рестарт и загуба.
		PassMenu();
		WaitUntilAwake();
		Tap(EKeys::Escape);
		Wait(0.3);
		Do(TEXT("рестарт"), [] { GetPlayer()->GetScreen()->GetRestartButton()->OnClicked.Broadcast(); });
		Wait(2.0);
		Add(TEXT("ново начало"), [](double) { return GetHero() && !GetHero()->IsAwake(); });
		Check(TEXT("След рестарт интрото не се повтаря"), [] { return !GetPlayer()->GetIntro(); });
		WaitUntilAwake();
		Check(TEXT("След рестарт пак е 60:00"), [] { return GetCountdown()->GetRemainingSeconds() > 3598.0; });
		Do(TEXT("превъртане до последните 3 секунди"), [] { GetCountdown()->AdvanceBy(GetCountdown()->GetRemainingSeconds() - 3.0); });
		Wait(1.0);
		TakeShot(TEXT("41_last_seconds"));
		Add(TEXT("загуба"), [](double) { return GetPhase() == EGamePhase::Lost; }, 5.0);
		CheckEnding(TEXT("лош"), { TEXT("Ракетите излетяха") }, TEXT("42_lost"));
	}

	static void ReportFrameTime(const TCHAR* Name, const TArray<double>& Times)
	{
		if (Times.IsEmpty())
		{
			return;
		}
		TArray<double> Sorted = Times;
		Sorted.Sort();
		double Sum = 0.0;
		for (const double Time : Sorted)
		{
			Sum += Time;
		}
		UE_LOG(LogNerey, Display, TEXT("%s FPS: average %.1f, slowest 1%% %.1f, frames %d"), Name,
			Sorted.Num() / Sum, 1.0 / Sorted[Sorted.Num() * 99 / 100], Sorted.Num());
	}

	FAutomationTestBase* Test;
	TArray<FStep> Steps;
	TArray<double> FrameTimes;
	TArray<double> SteamTimes;
	TArray<double> RadioTimes;
	TArray<double> BypassTimes;
	TArray<double> ReactorTimes;
	TArray<double> MissileTimes;
	TArray<double> BallastTimes;
	TArray<double> BridgeTimes;
	TArray<double> EscapeTimes;
	FMorseListener Heard;
	int32 Current = 0;
	double StepStart = -1.0;
	double StuckSince = -1.0;
	double SavedTime = 0.0;
	double SavedClock = 0.0;
	double Farthest = 0.0;
	FVector SavedPlace = FVector::ZeroVector;
	FRotator SavedLook = FRotator::ZeroRotator;
	FString PhoneWord;
	FRotator SavedView = FRotator::ZeroRotator;
	FString LastSpoken;
	FString FirstSlot;
	FString SecondSlot;
	EGraphicsLevel OldLevel = EGraphicsLevel::High;
	float OldVolume = 1.f;
	float OldMouse = 1.f;
	bool bOldSubtitles = true;
	bool bOldCalm = false;
	bool bMeasure = false;
	bool bSteamPart = false;
	bool bRadioPart = false;
	bool bBypassPart = false;
	bool bReactorPart = false;
	bool bMissilePart = false;
	bool bBallastPart = false;
	bool bBridgePart = false;
	double LastPress = 0.0;
	bool bKnowsSeen = false;
	bool bOldSeen = false;
};

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlaythroughTest, "Nerey.Playthrough", EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)
bool FPlaythroughTest::RunTest(const FString&)
{
	AutomationOpenMap(TEXT("/Game/Nerey/Maps/L_Electrical"), true);
	ADD_LATENT_AUTOMATION_COMMAND(FPlaythroughCommand(this, ERoute::Whole));
	return true;
}

/** Само загадка 3, за бърза проверка. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSteamPlayTest, "Nerey.Steam", EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)
bool FSteamPlayTest::RunTest(const FString&)
{
	AutomationOpenMap(TEXT("/Game/Nerey/Maps/L_Electrical"), true);
	ADD_LATENT_AUTOMATION_COMMAND(FPlaythroughCommand(this, ERoute::SteamOnly));
	return true;
}

/** Загадка 4, обходният проход и ракетният отсек до края на прототипа. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRadioPlayTest, "Nerey.Radio", EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)
bool FRadioPlayTest::RunTest(const FString&)
{
	AutomationOpenMap(TEXT("/Game/Nerey/Maps/L_Electrical"), true);
	ADD_LATENT_AUTOMATION_COMMAND(FPlaythroughCommand(this, ERoute::RadioOnly));
	return true;
}

/** Само тамбурът, обходният проход и ракетният отсек. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBypassPlayTest, "Nerey.Bypass", EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)
bool FBypassPlayTest::RunTest(const FString&)
{
	AutomationOpenMap(TEXT("/Game/Nerey/Maps/L_Electrical"), true);
	ADD_LATENT_AUTOMATION_COMMAND(FPlaythroughCommand(this, ERoute::BypassOnly));
	return true;
}

/** Само загадка 5, от ракетния отсек до края на прототипа. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FReactorPlayTest, "Nerey.Reactor", EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)
bool FReactorPlayTest::RunTest(const FString&)
{
	AutomationOpenMap(TEXT("/Game/Nerey/Maps/L_Electrical"), true);
	ADD_LATENT_AUTOMATION_COMMAND(FPlaythroughCommand(this, ERoute::ReactorOnly));
	return true;
}

/** Меню, настройки, подсказки, записи и аларма. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMissilePlayTest, "Nerey.Missile", EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)
bool FMissilePlayTest::RunTest(const FString&)
{
	AutomationOpenMap(TEXT("/Game/Nerey/Maps/L_Electrical"), true);
	ADD_LATENT_AUTOMATION_COMMAND(FPlaythroughCommand(this, ERoute::MissileOnly));
	return true;
}

/** Само загадка 7: от люка до мостика, с аварийно изравняване. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBallastPlayTest, "Nerey.Ballast", EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)
bool FBallastPlayTest::RunTest(const FString&)
{
	AutomationOpenMap(TEXT("/Game/Nerey/Maps/L_Electrical"), true);
	ADD_LATENT_AUTOMATION_COMMAND(FPlaythroughCommand(this, ERoute::BallastOnly));
	return true;
}

/** Загадка 8 накратко: удар, задънен канал, подсказки, заключване под 3 км. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBridgePlayTest, "Nerey.Bridge", EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)
bool FBridgePlayTest::RunTest(const FString&)
{
	AutomationOpenMap(TEXT("/Game/Nerey/Maps/L_Electrical"), true);
	ADD_LATENT_AUTOMATION_COMMAND(FPlaythroughCommand(this, ERoute::BridgeOnly));
	return true;
}

/** Само видът на мостика и трите му камери. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBridgeViewsTest, "Nerey.HelmViews", EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)
bool FBridgeViewsTest::RunTest(const FString&)
{
	AutomationOpenMap(TEXT("/Game/Nerey/Maps/L_Electrical"), true);
	ADD_LATENT_AUTOMATION_COMMAND(FPlaythroughCommand(this, ERoute::BridgeViews));
	return true;
}

/** Загадка 8 от стълбата до капсулата, целият път на среден ход. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FVoyagePlayTest, "Nerey.Voyage", EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)
bool FVoyagePlayTest::RunTest(const FString&)
{
	AutomationOpenMap(TEXT("/Game/Nerey/Maps/L_Electrical"), true);
	ADD_LATENT_AUTOMATION_COMMAND(FPlaythroughCommand(this, ERoute::VoyageOnly));
	return true;
}

/** Само външните камери, под минута. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCamerasPlayTest, "Nerey.Cameras", EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)
bool FCamerasPlayTest::RunTest(const FString&)
{
	AutomationOpenMap(TEXT("/Game/Nerey/Maps/L_Electrical"), true);
	ADD_LATENT_AUTOMATION_COMMAND(FPlaythroughCommand(this, ERoute::CamerasOnly));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCapsulePlayTest, "Nerey.Capsule", EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)
bool FCapsulePlayTest::RunTest(const FString&)
{
	AutomationOpenMap(TEXT("/Game/Nerey/Maps/L_Electrical"), true);
	ADD_LATENT_AUTOMATION_COMMAND(FPlaythroughCommand(this, ERoute::CapsuleOnly));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEscapeViewTest, "Nerey.EscapeViews", EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)
bool FEscapeViewTest::RunTest(const FString&)
{
	AutomationOpenMap(TEXT("/Game/Nerey/Maps/L_Electrical"), true);
	ADD_LATENT_AUTOMATION_COMMAND(FPlaythroughCommand(this, ERoute::CapsuleViews));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEndingsPlayTest, "Nerey.Endings", EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)
bool FEndingsPlayTest::RunTest(const FString&)
{
	AutomationOpenMap(TEXT("/Game/Nerey/Maps/L_Electrical"), true);
	ADD_LATENT_AUTOMATION_COMMAND(FPlaythroughCommand(this, ERoute::EndingsOnly));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSystemsPlayTest, "Nerey.Menu", EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)
bool FSystemsPlayTest::RunTest(const FString&)
{
	AutomationOpenMap(TEXT("/Game/Nerey/Maps/L_Electrical"), true);
	ADD_LATENT_AUTOMATION_COMMAND(FPlaythroughCommand(this, ERoute::SystemsOnly));
	return true;
}

/** Цялото интро, трите края и важните предмети. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FIntroPlayTest, "Nerey.Intro", EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)
bool FIntroPlayTest::RunTest(const FString&)
{
	AutomationOpenMap(TEXT("/Game/Nerey/Maps/L_Electrical"), true);
	ADD_LATENT_AUTOMATION_COMMAND(FPlaythroughCommand(this, ERoute::IntroOnly));
	return true;
}

#endif
