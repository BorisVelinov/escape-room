#if WITH_DEV_AUTOMATION_TESTS

#include "AudioMixerBlueprintLibrary.h"
#include "Camera/CameraComponent.h"
#include "Components/Button.h"
#include "Core/CountdownSubsystem.h"
#include "Core/NereyGameMode.h"
#include "Effects/SparkSource.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "EngineUtils.h"
#include "Framework/Application/SlateApplication.h"
#include "Interaction/InteractionComponent.h"
#include "Inventory/InventoryComponent.h"
#include "Inventory/ItemDefinition.h"
#include "Inventory/ItemPickup.h"
#include "Misc/AutomationTest.h"
#include "Misc/Paths.h"
#include "Nerey.h"
#include "Player/NereyCharacter.h"
#include "Player/NereyPlayerController.h"
#include "Player/WristWatchComponent.h"
#include "Puzzles/FusePanel.h"
#include "Tests/AutomationCommon.h"
#include "UI/ScreenWidget.h"
#include "UnrealClient.h"
#include "World/HingedDoor.h"
#include "World/NereyAtmosphere.h"
#include "World/NereyLamp.h"

/**
 * Минава прототипа от начало до край с истински клавиши и прави снимки в Saved/Screenshots/Playthrough.
 * Пуска се само в играта (-game), не в редактора. Виж docs/SETUP.md.
 */
namespace
{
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
		GetPlayer()->SetControlRotation((Target - Eyes).Rotation());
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
	explicit FPlaythroughCommand(FAutomationTestBase* InTest) : Test(InTest) { BuildSteps(); }

	virtual bool Update() override
	{
		if (!Steps.IsValidIndex(Current))
		{
			ReportFrameTime();
			return true;
		}
		const double Now = FPlatformTime::Seconds();
		if (StepStart < 0.0)
		{
			StepStart = Now;
			UE_LOG(LogNerey, Display, TEXT("Playthrough: %s"), *Steps[Current].Name);
		}
		if (bMeasure)
		{
			FrameTimes.Add(FApp::GetDeltaTime());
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
		Add(TEXT("събуждане"), [](double) { return GetHero() && GetHero()->IsAwake(); }, 60.0);
	}

	void BuildSteps()
	{
		Add(TEXT("зареждане"), [](double) { return GetHero() != nullptr; }, 60.0);
		Do(TEXT("начало на звукозаписа"), [] { UAudioMixerBlueprintLibrary::StartRecordingOutput(GetGameWorld(), 90.f); });
		Wait(1.0);
		TakeShot(TEXT("01_black"));
		Add(TEXT("първо отваряне на очите"), [](double) { return GetHero()->GetEyeOpenness() > 0.6f; });
		TakeShot(TEXT("02_waking"));
		Check(TEXT("Таймерът не тече преди събуждане"), [] { return !GetCountdown()->IsRunning(); });
		WaitUntilAwake();
		Check(TEXT("Таймерът тръгва от 60:00"), [] { return GetCountdown()->IsRunning() && GetCountdown()->GetRemainingSeconds() > 3598.0; });
		Wait(1.0);
		TakeShot(TEXT("03_watch"));
		Check(TEXT("Часовникът е вдигнат"), [] { return GetHero()->GetWatch()->IsRaised(); });
		Tap(EKeys::Tab);
		Wait(0.7);
		Check(TEXT("Tab сваля часовника"), [] { return !GetHero()->GetWatch()->IsRaised(); });
		Do(TEXT("поглед към вратата"), [] { AimAt(FVector(700.0, 0.0, 120.0)); });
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
		Do(TEXT("начало на измерването"), [this] { bMeasure = true; });
		Do(TEXT("поглед към стаята"), [] { AimAt(FVector(600.0, 60.0, 110.0)); });
		Wait(0.6);
		TakeShot(TEXT("06_flashlight"));

		WalkTo(TEXT("вратата"), [] { return FVector(690.0, 0.0, 100.0); }, 90.f);
		Check(TEXT("Вратата е заключена"), [] { return FindActor<AHingedDoor>([](AHingedDoor& D) { return D.IsLocked(); }) != nullptr; });
		Wait(0.3);
		TakeShot(TEXT("07_locked_door"));

		Check(TEXT("Стъпките се чуват"), [] { return GetHero()->GetStepCount() >= 3; });
		Check(TEXT("Кутията искри, докато няма ток"), [] { return FindActor<ASparkSource>([](ASparkSource& A) { return A.IsActive(); }) != nullptr; });
		WalkTo(TEXT("ъгъла"), [] { return FVector(600.0, -80.0, 100.0); }, 20.f);
		PickUp(TEXT("DA_Fuse_45"), TEXT("08_fuse_45"));
		WalkTo(TEXT("масата"), [] { return FVector(320.0, -80.0, 100.0); }, 20.f);
		PickUp(TEXT("DA_Fuse_20"), TEXT("09_fuse_20"));
		PickUp(TEXT("DA_Fuse_10"), TEXT("10_fuse_10"));
		WalkTo(TEXT("задната стена"), [] { return FVector(90.0, -70.0, 100.0); }, 20.f);
		PickUp(TEXT("DA_Fuse_60"), TEXT("11_fuse_60"));
		WalkTo(TEXT("шкафа"), [] { return FVector(150.0, 40.0, 100.0); }, 20.f);
		const auto LockerCenter = [] { return FVector(135.0, 155.0, 110.0); };
		Do(TEXT("поглед към шкафа"), [LockerCenter] { AimAt(LockerCenter()); });
		Wait(0.4);
		TakeShot(TEXT("12_locker"));
		Use(TEXT("шкафа"), LockerCenter, [](UPrimitiveComponent* Part) { return Part->GetOwner()->IsA<AHingedDoor>(); });
		Wait(1.2);
		PickUp(TEXT("DA_Fuse_35"), TEXT("13_fuse_35"));
		Check(TEXT("Всичките 5 бушона са в инвентара"), [] { return GetHero()->GetInventory()->GetItems().Num() == 5; });

		WalkTo(TEXT("средата"), [] { return FVector(400.0, 0.0, 100.0); }, 25.f);
		WalkTo(TEXT("таблото"), [] { return FVector(430.0, 185.0, 100.0); }, 92.f);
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
			return FindActor<ANereyLamp>([](ANereyLamp& L) { return L.GetBrightness() != (L.IsEmergency() ? 0.f : 1.f); }) == nullptr;
		});
		Do(TEXT("поглед към вратата"), [] { AimAt(FVector(700.0, 0.0, 120.0)); });
		Wait(1.8);
		TakeShot(TEXT("20_power_back"));
		Do(TEXT("край на измерването"), [this] { bMeasure = false; });
		// Записът е в Saved/BouncedWavFiles, за да се провери силата на звука.
		Do(TEXT("край на звукозаписа"), []
		{
			UAudioMixerBlueprintLibrary::StopRecordingOutput(GetGameWorld(), EAudioRecordingExportType::WavFile, TEXT("Playthrough"), FString());
		});
		WalkTo(TEXT("прага"), [] { return FVector(640.0, 0.0, 100.0); }, 25.f);
		Do(TEXT("тръгва през вратата"), [] { AimAt(FVector(900.0, 0.0, 160.0)); SendKey(EKeys::W, IE_Pressed); });
		Add(TEXT("край на прототипа"), [](double) { return GetPhase() == EGamePhase::Finished; }, 8.0);
		Wait(0.4);
		TakeShot(TEXT("21_end"));
		Check(TEXT("Екранът за край"), [] { return GetPlayer()->GetScreen() && GetPlayer()->GetScreen()->GetTitle().ToString() == TEXT("Край на прототипа"); });

		// Рестарт и загуба.
		Do(TEXT("рестарт"), [] { GetPlayer()->GetScreen()->GetRestartButton()->OnClicked.Broadcast(); });
		Wait(2.0);
		Add(TEXT("ново начало"), [](double) { return GetHero() && !GetHero()->IsAwake(); });
		WaitUntilAwake();
		Check(TEXT("След рестарт пак е 60:00"), [] { return GetCountdown()->GetRemainingSeconds() > 3598.0; });
		Do(TEXT("превъртане до последните 3 секунди"), [] { GetCountdown()->AdvanceBy(GetCountdown()->GetRemainingSeconds() - 3.0); });
		Wait(1.0);
		TakeShot(TEXT("22_last_seconds"));
		Add(TEXT("загуба"), [](double) { return GetPhase() == EGamePhase::Lost; }, 5.0);
		Wait(0.4);
		TakeShot(TEXT("23_lost"));
		Check(TEXT("Екранът за загуба"), [] { return GetPlayer()->GetScreen() && GetPlayer()->GetScreen()->GetTitle().ToString() == TEXT("Загуби"); });
	}

	void ReportFrameTime() const
	{
		if (FrameTimes.IsEmpty())
		{
			return;
		}
		TArray<double> Sorted = FrameTimes;
		Sorted.Sort();
		double Sum = 0.0;
		for (const double Time : Sorted)
		{
			Sum += Time;
		}
		UE_LOG(LogNerey, Display, TEXT("Playthrough FPS: average %.1f, slowest 1%% %.1f, frames %d"),
			Sorted.Num() / Sum, 1.0 / Sorted[Sorted.Num() * 99 / 100], Sorted.Num());
	}

	FAutomationTestBase* Test;
	TArray<FStep> Steps;
	TArray<double> FrameTimes;
	int32 Current = 0;
	double StepStart = -1.0;
	double StuckSince = -1.0;
	double SavedTime = 0.0;
	FRotator SavedLook = FRotator::ZeroRotator;
	bool bMeasure = false;
};

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlaythroughTest, "Nerey.Playthrough", EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)
bool FPlaythroughTest::RunTest(const FString&)
{
	AutomationOpenMap(TEXT("/Game/Nerey/Maps/L_Electrical"), true);
	ADD_LATENT_AUTOMATION_COMMAND(FPlaythroughCommand(this));
	return true;
}

#endif
