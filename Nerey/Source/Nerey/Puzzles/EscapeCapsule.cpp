#include "Puzzles/EscapeCapsule.h"

#include "AudioDevice.h"
#include "Camera/CameraComponent.h"
#include "Components/AudioComponent.h"
#include "Components/BoxComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Core/CountdownSubsystem.h"
#include "Core/NereyGameMode.h"
#include "Core/NereyUserSettings.h"
#include "Core/SoundFade.h"
#include "Core/StorySubsystem.h"
#include "Engine/GameViewportClient.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Inventory/InventoryComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Nerey.h"
#include "Player/NereyCharacter.h"
#include "Player/NereyPlayerController.h"
#include "Player/OtherHandComponent.h"
#include "Player/WristWatchComponent.h"
#include "Puzzles/HelmConsole.h"
#include "Puzzles/ShapeParts.h"
#include "Puzzles/TowerHatch.h"
#include "UI/LabelComponent.h"
#include "UnrealClient.h"
#include "World/OuterSea.h"
#include "World/SeaSurface.h"

#define LOCTEXT_NAMESPACE "Nerey"

namespace
{
	using FT = FEscapeTimeline;

	// Мерките са и в Tools/models/tower_layout.py: сменят се заедно.
	const FVector SeatPlace(-45.0, 10.0, 0.0);
	constexpr double SeatedEyes = 115.0;
	/** Илюминаторът е в наклонената стена пред седалката. */
	const FVector WindowPlace(70.0, 0.0, 55.0);
	constexpr double WindowSize = 116.0;
	const FVector WindowNormal(-UE_DOUBLE_INV_SQRT_2, 0.0, UE_DOUBLE_INV_SQRT_2);
	const FVector TerminalPlace(20.0, 108.0, 140.0);
	const FVector LeverPlace(8.0, 58.0, 88.0);

	constexpr float SitTime = 1.5f;
	/** Ръцете хващат двата колана, събират ги отпред, катарамата щраква. */
	constexpr float BeltTime = 3.4f;
	constexpr float BeltReach = 0.6f;
	constexpr float BeltClick = 2.1f;
	/** Къде са дръжките на коланите: закопчани и свободни, за десния. Левият е огледален. */
	const FVector BeltWorn(27.0, 9.5, 84.0);
	const FVector BeltFree(4.0, 25.0, 88.0);
	/** Ако ръката не може да стигне, копчето и ръчката пак тръгват. */
	constexpr float CapsuleHandWait = 0.9f;
	constexpr float FingerRest = 0.9f;
	/** Дръжката на ръчката спрямо оста ѝ (Tools/models/tower.py). */
	const FVector LeverGripPoint(0.0, 0.0, 23.0);
	/** „ПРИЕТО. 1“ и кратка тишина, после звукът се връща. */
	constexpr float AnswerDelay = 0.5f;
	constexpr float AnswerSilence = 2.f;
	constexpr float AnswerReturn = 1.5f;

	/** Най-много толкова реда се рисуват през илюминатора: той не заема целия екран. */
	constexpr int32 WindowMaxHeight = 1080;
	/** Височината на очите над водата, когато капсулата плава, и колко е наклонена назад, за да се вижда хоризонтът. */
	constexpr double FloatEyes = 95.0;
	constexpr double FloatPitch = 24.0;

	const FLinearColor DeepWater(0.0006f, 0.0022f, 0.0026f);
	const FLinearColor BlueWater(0.035f, 0.22f, 0.36f);

	/** Лицето на копчето пред средата му. */
	constexpr double ButtonFace = 1.2;

	bool Crossed(float From, float To, float Moment) { return From < Moment && To >= Moment; }
}

AEscapeCapsule::AEscapeCapsule()
{
	// Погледът на героя вече е на мястото си: иначе гледката изостава с един кадър.
	PrimaryActorTick.TickGroup = TG_PostUpdateWork;
	Code = TEXT("1");
	PuzzleNumber = 9;
	ErrorTime = 2.5f;

	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));
	Shell = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Shell"));
	Shell->SetupAttachment(RootComponent);
	Shell->SetMobility(EComponentMobility::Movable);

	const auto MakePart = [this](const TCHAR* Name, USceneComponent* Parent, const FVector& Center, const FVector& Size, const FRotator& Turn = FRotator::ZeroRotator)
	{
		UStaticMeshComponent* Part = ShapeParts::Make(*this, Name, Parent, Center, Size, ShapeParts::EShape::Cube, Turn);
		Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		return Part;
	};

	// Лицето на кутията е по +X, обърнато към седалката.
	const FRotator Facing = WindowNormal.Rotation();
	Window = MakePart(TEXT("Window"), RootComponent, WindowPlace - WindowNormal * 5.0, FVector(0.4, WindowSize, WindowSize), Facing);
	Window->SetCastShadow(false);
	Glass = MakePart(TEXT("Glass"), RootComponent, WindowPlace + WindowNormal * 2.0, FVector(0.2, WindowSize, WindowSize), Facing);
	Glass->SetCastShadow(false);
	Glass->SetStaticMesh(nullptr);
	Services = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Services"));
	Services->SetupAttachment(RootComponent);
	Services->SetMobility(EComponentMobility::Movable);
	Services->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	const struct { double Across, Up, Length, Turn; } Lines[] = { { 14.0, 10.0, 34.0, 25.0 }, { 3.0, -9.0, 27.0, 70.0 }, { 27.0, 1.0, 22.0, 118.0 }, { 20.0, 27.0, 24.0, -30.0 }, { -8.0, 12.0, 19.0, 160.0 } };
	for (const auto& Line : Lines)
	{
		const FRotationMatrix Axes(Facing);
		const FVector Place = WindowPlace - WindowNormal * 4.0 + Axes.GetUnitAxis(EAxis::Y) * Line.Across + Axes.GetUnitAxis(EAxis::Z) * Line.Up;
		UStaticMeshComponent* Crack = MakePart(*FString::Printf(TEXT("Crack%d"), Cracks.Num()), RootComponent, Place, FVector(0.1, 0.35, Line.Length), (Facing.Quaternion() * FRotator(0.0, 0.0, Line.Turn).Quaternion()).Rotator());
		Crack->SetVisibility(false);
		Crack->SetCastShadow(false);
		Cracks.Add(Crack);
	}

	// Терминалът е на десния борд и гледа навътре.
	Terminal = CreateDefaultSubobject<USceneComponent>(TEXT("Terminal"));
	Terminal->SetupAttachment(RootComponent);
	Terminal->SetRelativeLocationAndRotation(TerminalPlace, FRotator(0.0, -90.0, 0.0));
	TerminalBody = ShapeParts::Make(*this, TEXT("TerminalBody"), Terminal, FVector(3.0, 0.0, 0.0), FVector(6.0, 46.0, 74.0));
	BuildPad(Terminal, { FVector(6.4, 0.0, 21.0), FVector2D(40.0, 22.0), 34.f, FVector(6.75, 9.0, 0.0), FVector(6.8, -17.0, 0.0), 3 });
	LampLight->SetIntensity(0.07f);

	// Четири седалки. Първата е на героя, другите остават празни.
	const struct { FVector Place; double Yaw; } Chairs[] = { { SeatPlace, 0.0 }, { FVector(-72.0, 66.0, 0.0), -28.0 }, { FVector(-8.0, -76.0, 0.0), 62.0 }, { FVector(-94.0, -86.0, 0.0), 45.0 } };
	for (const auto& Chair : Chairs)
	{
		const FQuat Turn = FRotator(0.0, Chair.Yaw, 0.0).Quaternion();
		const int32 Number = Seats.Num() / 2;
		Seats.Add(MakePart(*FString::Printf(TEXT("Seat%d"), Number), RootComponent, Chair.Place + FVector(0.0, 0.0, 22.0), FVector(42.0, 42.0, 44.0), Turn.Rotator()));
		Seats.Add(MakePart(*FString::Printf(TEXT("SeatBack%d"), Number), RootComponent, Chair.Place + Turn.RotateVector(FVector(-24.0, 0.0, 84.0)), FVector(8.0, 42.0, 82.0), Turn.Rotator()));
		if (Number > 0)
		{
			UStaticMeshComponent* Loose = MakePart(*FString::Printf(TEXT("LooseBelt%d"), Number), RootComponent, Chair.Place, FVector::OneVector, Turn.Rotator());
			Loose->SetStaticMesh(nullptr);
			LooseBelts.Add(Loose);
		}
	}
	for (int32 Side = 0; Side < 2; ++Side)
	{
		UStaticMeshComponent* Belt = MakePart(Side ? TEXT("BeltRight") : TEXT("BeltLeft"), RootComponent, FVector::ZeroVector, FVector(1.0, 5.0, 56.0));
		Belt->SetVisibility(false);
		Belts.Add(Belt);
	}

	LeftHold = CreateDefaultSubobject<USceneComponent>(TEXT("LeftHold"));
	LeftHold->SetupAttachment(RootComponent);

	LeverBox = ShapeParts::Make(*this, TEXT("LeverBox"), RootComponent, LeverPlace - FVector(0.0, 0.0, LeverPlace.Z / 2.0), FVector(20.0, 26.0, LeverPlace.Z));
	LeverPivot = CreateDefaultSubobject<USceneComponent>(TEXT("LeverPivot"));
	LeverPivot->SetupAttachment(RootComponent);
	LeverPivot->SetRelativeLocation(LeverPlace);
	Lever = MakePart(TEXT("Lever"), LeverPivot, FVector(0.0, 0.0, 12.0), FVector(4.0, 14.0, 24.0));
	LeverPlate = CreateDefaultSubobject<ULabelComponent>(TEXT("LeverPlate"));
	LeverPlate->SetupAttachment(RootComponent);
	LeverPlate->SetRelativeLocationAndRotation(LeverPlace + FVector(-10.6, 0.0, -6.0), FRotator(0.0, 180.0, 0.0));
	LeverPlate->Setup(FVector2D(24.0, 6.0), 34.f);
	LeverPlate->Text = LOCTEXT("PlateRelease", "ОТДЕЛЯНЕ");
	LeverPlate->BackColor = FLinearColor(0.55f, 0.03f, 0.02f);
	LeverPlate->TextColor = FLinearColor(0.9f, 0.88f, 0.8f);

	const auto MakeLoop = [this](const FName Name)
	{
		UAudioComponent* Loop = CreateDefaultSubobject<UAudioComponent>(Name);
		Loop->SetupAttachment(RootComponent);
		Loop->bAllowSpatialization = false;
		Loop->bAutoActivate = false;
		return Loop;
	};
	BreathLoop = MakeLoop(TEXT("BreathLoop"));
	WaterLoop = MakeLoop(TEXT("WaterLoop"));
	OceanLoop = MakeLoop(TEXT("OceanLoop"));

	const auto MakeGrip = [this](const FName Name, const FVector& Place, const FVector& Extent)
	{
		UBoxComponent* Grip = CreateDefaultSubobject<UBoxComponent>(Name);
		Grip->SetupAttachment(RootComponent);
		Grip->SetRelativeLocation(Place);
		Grip->SetBoxExtent(Extent);
		Grip->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
		Grip->SetCollisionResponseToAllChannels(ECR_Ignore);
		Grip->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
		Grips.Add(Grip);
	};
	MakeGrip(TEXT("GripSeat"), SeatPlace + FVector(-6.0, 0.0, 52.0), FVector(24.0, 23.0, 52.0));
	MakeGrip(TEXT("GripLever"), LeverPlace + FVector(0.0, 0.0, 12.0), FVector(9.0, 13.0, 15.0));

	RoomLight = ShapeParts::MakeGlow(*this, TEXT("RoomLight"), RootComponent, FVector(-40.0, 0.0, 200.0), 2.2f, 320.f);
	RoomLight->SetLightColor(FLinearColor(1.f, 0.86f, 0.68f));
	RedLight = ShapeParts::MakeGlow(*this, TEXT("RedLight"), RootComponent, FVector(-60.0, -60.0, 195.0), 2.6f, 340.f);
	RedLight->SetLightColor(FLinearColor(1.f, 0.05f, 0.025f));
	WindowLight = ShapeParts::MakeGlow(*this, TEXT("WindowLight"), RootComponent, WindowPlace + WindowNormal * 24.0, 0.f, 330.f);
	WindowLight->SetSourceRadius(40.f);
	for (UPointLightComponent* Light : { RoomLight.Get(), RedLight.Get(), WindowLight.Get() })
	{
		Light->SetVisibility(true);
		Light->SetVolumetricScatteringIntensity(0.2f);
	}
	RoomLight->SetSourceRadius(3.f);
	RoomLight->SetSpecularScale(0.3f);
	RedLight->SetIntensity(0.f);
	WindowLight->SetSpecularScale(0.2f);
}

void AEscapeCapsule::BeginPlay()
{
	Super::BeginPlay();
	WindowLook = Window->CreateDynamicMaterialInstance(0);
	SetStage(EStage::Waiting);
	UpdateWindow();
}

UPrimitiveComponent* AEscapeCapsule::GetSeatPart() const { return Grips[0]; }
UPrimitiveComponent* AEscapeCapsule::GetLeverPart() const { return Grips[1]; }
ANereyCharacter* AEscapeCapsule::GetHero() const { return User.IsValid() ? User.Get() : Cast<ANereyCharacter>(UGameplayStatics::GetPlayerPawn(this, 0)); }
FVector AEscapeCapsule::GetSeatedEyes() const { return GetActorTransform().TransformPosition(SeatPlace + FVector(0.0, 0.0, SeatedEyes)); }

FVector AEscapeCapsule::GetSeatedPlace(const ANereyCharacter& Player) const
{
	return GetSeatedEyes() - FVector(0.0, 0.0, Player.GetCamera()->GetComponentLocation().Z - Player.GetActorLocation().Z);
}

bool AEscapeCapsule::IsRight() const { return !GetEntered().IsEmpty() && FCString::Atoi(*GetEntered()) == 1; }

bool AEscapeCapsule::IsBitter() const { return Helm && FStoryRules::ChooseEscapeEnding(Helm->GetDistanceKm()) != EEnding::Good; }

bool AEscapeCapsule::HasProof() const
{
	const ANereyCharacter* Hero = GetHero();
	if (!Hero || ProofItems.IsEmpty())
	{
		return false;
	}
	for (const UItemDefinition* Item : ProofItems)
	{
		if (!Hero->GetInventory()->Contains(Item))
		{
			return false;
		}
	}
	return true;
}

FText AEscapeCapsule::GetDisplayText() const
{
	if (IsAccepted())
	{
		return LOCTEXT("CapsuleAccepted", "ПРИЕТО. 1");
	}
	if (IsShowingError())
	{
		return LOCTEXT("CapsuleWrong", "ТЕГЛОТО\nНЕ СЪВПАДА");
	}
	return FText::Format(LOCTEXT("CapsuleAsk", "БРОЙ\nОЦЕЛЕЛИ?\n{0}"), FText::FromString(GetEntered().IsEmpty() ? FString(TEXT("–")) : GetEntered()));
}

void AEscapeCapsule::HandleAccepted()
{
	SilenceTime = AnswerDelay + AnswerSilence + AnswerReturn;
}

void AEscapeCapsule::HandleChecked(bool bRight)
{
	// Верният отговор още не е краят: загадката е решена с ръчката.
	if (!bRight)
	{
		ReportResult(EPuzzleResult::Wrong);
	}
}

void AEscapeCapsule::UpdateSilence(float DeltaTime)
{
	if (SilenceTime <= 0.f)
	{
		return;
	}
	SilenceTime = FMath::Max(0.f, SilenceTime - DeltaTime);
	const float Passed = AnswerDelay + AnswerSilence + AnswerReturn - SilenceTime;
	const float Share = Passed < AnswerDelay ? 1.f : FMath::Clamp((Passed - AnswerDelay - AnswerSilence) / AnswerReturn, 0.f, 1.f);
	if (FAudioDeviceHandle Device = GetWorld()->GetAudioDevice())
	{
		Device->SetTransientPrimaryVolume(UNereyUserSettings::Get().Volume * Share);
	}
}

FText AEscapeCapsule::GetInteractionPrompt(const ANereyCharacter& Player, const UPrimitiveComponent* Part) const
{
	if (Part == Grips[0])
	{
		return Stage != EStage::Waiting ? FText::GetEmpty() : IsAccepted() ? LOCTEXT("Sit", "Седни") : LOCTEXT("AnswerFirst", "Терминалът чака отговор");
	}
	if (Part == Grips[1])
	{
		return Stage == EStage::Ready ? LOCTEXT("PullRelease", "Дръпни: ОТДЕЛЯНЕ") : FText::GetEmpty();
	}
	return Super::GetInteractionPrompt(Player, Part);
}

void AEscapeCapsule::Interact(ANereyCharacter& Player, UPrimitiveComponent* Part)
{
	User = &Player;
	if (Part == Grips[0])
	{
		if (Stage == EStage::Waiting && IsAccepted())
		{
			SitFrom = Player.GetActorLocation();
			Player.GetCharacterMovement()->StopMovementImmediately();
			Player.GetCharacterMovement()->DisableMovement();
			SetStage(EStage::Sitting);
		}
		return;
	}
	if (Part == Grips[1])
	{
		PullLever();
		return;
	}
	if (const int32 Button = Buttons.IndexOfByKey(Part); Button != INDEX_NONE && CanType() && !IsAccepted() && !IsShowingError())
	{
		if (PressQueue.IsEmpty())
		{
			PressTime = 0.f;
			Player.GetOtherHand()->Press(Buttons[Button], ButtonFace);
		}
		PressQueue.Add(Button);
	}
}

void AEscapeCapsule::SetStage(EStage NewStage)
{
	Stage = NewStage;
	StageTime = 0.f;
	Grips[0]->SetCollisionEnabled(Stage == EStage::Waiting ? ECollisionEnabled::QueryOnly : ECollisionEnabled::NoCollision);
	Grips[1]->SetCollisionEnabled(Stage == EStage::Ready ? ECollisionEnabled::QueryOnly : ECollisionEnabled::NoCollision);
	for (UStaticMeshComponent* Belt : Belts)
	{
		Belt->SetVisibility(Stage >= EStage::Sitting);
	}
	// Ръчката излиза чак когато коланите са закопчани.
	Lever->SetVisibility(Stage >= EStage::Ready);
	LeverPlate->SetVisibility(Stage >= EStage::Ready);
}

void AEscapeCapsule::SeatNow(ANereyCharacter& Player)
{
	User = &Player;
	if (!IsAccepted())
	{
		Super::HandleRestored();
	}
	Player.GetCharacterMovement()->StopMovementImmediately();
	Player.GetCharacterMovement()->DisableMovement();
	Player.SetActorLocation(GetSeatedPlace(Player), false, nullptr, ETeleportType::TeleportPhysics);
	if (AController* Eyes = Player.GetController())
	{
		Eyes->SetControlRotation((Window->GetComponentLocation() - GetSeatedEyes()).Rotation() + FRotator(12.0, 0.0, 0.0));
	}
	if (Hatch)
	{
		Hatch->PlaceOpen();
		Hatch->Shut();
	}
	SetStage(EStage::Ready);
	UpdateSeat(0.f);
}

void AEscapeCapsule::HandleRestored()
{
	Super::HandleRestored();
	bLaunchWhenPlaying = true;
}

void AEscapeCapsule::UpdateSeat(float DeltaTime)
{
	StageTime += DeltaTime;
	ANereyCharacter* Hero = GetHero();
	if (Stage == EStage::Sitting && Hero)
	{
		Hero->SetActorLocation(FMath::Lerp(SitFrom, GetSeatedPlace(*Hero), FMath::SmoothStep(0.f, 1.f, StageTime / SitTime)), false, nullptr, ETeleportType::TeleportPhysics);
		if (StageTime >= SitTime)
		{
			SetStage(EStage::Belting);
			Play(BeltSound);
			if (Hatch)
			{
				Hatch->Shut();
			}
		}
	}
	else if (Stage == EStage::Belting && StageTime >= BeltTime)
	{
		SetStage(EStage::Ready);
	}
	// Коланите идват от раменете: първо ръцете ги хващат, после ги събират отпред.
	const float Share = Stage == EStage::Belting ? FMath::SmoothStep(BeltReach, BeltClick, StageTime) : Stage < EStage::Belting ? 0.f : 1.f;
	for (int32 Side = 0; Side < Belts.Num(); ++Side)
	{
		const FVector Mirror(1.0, Side ? 1.0 : -1.0, 1.0);
		// Дъга напред, за да не минат през гърдите.
		const FVector Place = FMath::Lerp(BeltFree, BeltWorn, Share) + FVector(7.0, 0.0, 0.0) * FMath::Sin(Share * UE_PI);
		Belts[Side]->SetRelativeLocationAndRotation(SeatPlace + Place * Mirror, FRotator(0.0, (Side ? 1.0 : -1.0) * -34.0 * (1.f - Share), 0.0));
	}
	LeftHold->SetRelativeLocationAndRotation(Belts[0]->GetRelativeLocation(), Belts[0]->GetRelativeRotation() + FRotator(0.0, 180.0, 0.0));
	if (Stage == EStage::Belting && !bBuckled && StageTime >= BeltClick)
	{
		bBuckled = true;
		Play(BuckleSound);
	}
	if (Stage == EStage::Pulling)
	{
		const UOtherHandComponent* Hand = Hero ? Hero->GetOtherHand() : nullptr;
		if ((Hand && Hand->IsHolding(LeverPivot)) || StageTime >= CapsuleHandWait || LeverShown > 0.f)
		{
			if (LeverShown <= 0.f)
			{
				Play(LeverSound);
			}
			LeverShown = FMath::FInterpConstantTo(LeverShown, 1.f, DeltaTime, 2.4f);
			if (LeverShown >= 1.f && GetWorld()->GetSubsystem<UCountdownSubsystem>()->GetRemainingSeconds() > 0.0)
			{
				// Първо записът и времената, после таймерът спира.
				ReportResult(EPuzzleResult::Solved);
				Launch();
			}
		}
	}
	UpdateHands();
	LeverPivot->SetRelativeRotation(FRotator(55.0 * FMath::SmoothStep(0.f, 1.f, LeverShown), 0.0, 0.0));
}

void AEscapeCapsule::UpdateHands()
{
	ANereyCharacter* Hero = GetHero();
	if (!Hero || Stage < EStage::Belting)
	{
		return;
	}
	UWristWatchComponent* Left = Hero->GetWatch();
	UOtherHandComponent* Right = Hero->GetOtherHand();
	// Стискат коланите при откачането, при ударната вълна и при изскачането.
	const bool bTight = IsLaunched() && ((Time > 0.4f && Time < FT::Clear + 5.f) || (Time > FT::Flash + 0.5f && Time < FT::Shock + 6.f) || (Time > FT::Breach - 5.f && Time < FT::Calm));
	const bool bBelting = Stage == EStage::Belting && StageTime < BeltClick + 0.9f;
	if (Stage == EStage::Pulling)
	{
		Right->Grab(LeverPivot, LeverGripPoint);
	}
	else if (bTight || bBelting)
	{
		Right->Grab(Belts[1], FVector::ZeroVector);
	}
	else
	{
		Right->Release();
	}
	if ((bTight || bBelting) && !Left->IsRaised())
	{
		Left->Grab(LeftHold, FVector::ZeroVector);
	}
	else if (Left->IsReaching())
	{
		Left->Release();
	}
}

void AEscapeCapsule::UpdateFinger(float DeltaTime)
{
	ANereyCharacter* Hero = User.Get();
	if (!Hero || Stage != EStage::Waiting)
	{
		return;
	}
	PressTime += DeltaTime;
	UOtherHandComponent* Finger = Hero->GetOtherHand();
	if (PressQueue.IsEmpty())
	{
		if (PressTime > FingerRest && Finger->IsBusy())
		{
			Finger->Release();
		}
		return;
	}
	if (Finger->IsPressing(Buttons[PressQueue[0]]) || PressTime >= CapsuleHandWait)
	{
		PressButton(PressQueue[0]);
		PressQueue.RemoveAt(0);
		PressTime = 0.f;
		if (!PressQueue.IsEmpty())
		{
			Finger->Press(Buttons[PressQueue[0]], ButtonFace);
		}
	}
}

void AEscapeCapsule::UpdateLoops(float DeltaTime)
{
	const auto Move = [DeltaTime](UAudioComponent& Loop, float& Shown, float Wanted, float Speed)
	{
		Shown = FMath::FInterpConstantTo(Shown, Wanted, DeltaTime, Speed);
		if (Loop.GetSound() && (Shown > 0.f) != Loop.IsPlaying())
		{
			Shown > 0.f ? Loop.Play() : Loop.Stop();
		}
		Loop.SetVolumeMultiplier(FMath::Max(Shown, 0.001f));
	};
	const bool bOut = IsLaunched();
	const bool bEnding = Stage == EStage::Finished;
	// Океанът отстъпва, докато радиото говори.
	const bool bRadio = !IsBitter() && Time > FT::Voice - 0.4f && Time < FT::Speech + 4.2f;
	// Дишането се чува най-ясно в тишината, а след изскачането утихва.
	Move(*BreathLoop, BreathShown, !bOut || Time > FT::Calm ? 0.f : Time > FT::Dark - 4.f && Time < FT::Flash ? 0.85f : Time > FT::Clear ? 0.45f : 0.2f, 0.35f);
	Move(*WaterLoop, WaterShown, !bOut || Time < FT::Boost || Time >= FT::Breach ? 0.f : Time < FT::Clear + 3.f ? 1.f : Time < FT::Rise ? 0.28f : 0.7f, Time >= FT::Breach ? 2.f : 0.5f);
	Move(*OceanLoop, OceanShown, !bOut || Time < FT::Breach + 0.3f ? 0.f : bRadio ? 0.3f : bEnding ? 0.6f : 0.9f, 0.7f);
}

bool AEscapeCapsule::PullLever()
{
	// 00:00 вече е дошло: ръчката закъсня.
	if (Stage != EStage::Ready || GetWorld()->GetSubsystem<UCountdownSubsystem>()->GetRemainingSeconds() <= 0.0)
	{
		return false;
	}
	SetStage(EStage::Pulling);
	return true;
}

void AEscapeCapsule::Launch()
{
	GetWorld()->GetSubsystem<UCountdownSubsystem>()->StopCountdown();
	if (ANereyGameMode* GameMode = GetWorld()->GetAuthGameMode<ANereyGameMode>())
	{
		GameMode->Escape(Helm ? Helm->GetDistanceKm() : 0.0);
	}
	Time = 0.f;
	SetStage(EStage::Launched);
	SilenceSubmarine();
	// Зелената лампа на терминала пречи на тъмното.
	LampLight->SetVisibility(false);
	if (ANereyCharacter* Hero = GetHero())
	{
		Hero->SetCinematic(true);
		if (Hero->GetWatch()->IsRaised())
		{
			Hero->GetWatch()->Toggle();
		}
		if (CanSkip())
		{
			Hero->ShowHint(LOCTEXT("HintSkip", "Интервал: прескочи"), 6.f);
		}
	}
}

void AEscapeCapsule::SilenceSubmarine()
{
	// Алармата, вентилацията и пултовете остават в подводницата.
	FadeWorldSounds(GetWorld(), FEscapeTimeline::Boost, this);
}

bool AEscapeCapsule::CanSkip() const { return UNereyUserSettings::Get().bEscapeSeen; }

bool AEscapeCapsule::SkipLaunch()
{
	if (Stage != EStage::Launched || !CanSkip() || Time >= FT::Breach)
	{
		return false;
	}
	SetTime(FT::Breach - 0.6f);
	return true;
}

void AEscapeCapsule::SetTime(float NewTime)
{
	Time = NewTime;
	for (UStaticMeshComponent* Crack : Cracks)
	{
		Crack->SetVisibility(Time >= FT::Shock);
	}
	if (ANereyCharacter* Hero = GetHero())
	{
		Hero->SetSubtitle(FText::GetEmpty());
		Hero->GetWatch()->SetOwnTime(Time >= FT::Wake ? TOptional<double>(FMath::Max(0.0, FT::CountSeconds - FMath::Max(0.f, Time - FT::LastCount))) : TOptional<double>());
	}
	SayTime = 0.f;
}

void AEscapeCapsule::Say(const FText& Text, float Seconds)
{
	if (ANereyCharacter* Hero = GetHero())
	{
		Hero->SetSubtitle(Text);
		SayTime = Seconds;
	}
}

void AEscapeCapsule::Play(USoundBase* Sound, float Volume, float Pitch)
{
	UGameplayStatics::PlaySoundAtLocation(this, Sound, GetActorTransform().TransformPosition(WindowPlace), Volume, Pitch);
}

void AEscapeCapsule::UpdateEvents(float From, float To)
{
	ANereyCharacter* Hero = GetHero();
	const auto Shake = [Hero](float Seconds) { if (Hero) { Hero->Shake(Seconds); } };
	for (int32 Clamp = 0; Clamp < FT::ClampCount; ++Clamp)
	{
		if (Crossed(From, To, FT::FirstClamp + FT::ClampStep * Clamp))
		{
			Play(ClampSound, 1.f, 1.f - 0.05f * Clamp);
			Shake(0.9f);
			Say(FText::Format(LOCTEXT("SayClamp", "[Скоба {0} се откача]"), Clamp + 1), 0.9f);
		}
	}
	if (Crossed(From, To, FT::Boost))
	{
		Play(BoostSound);
		Play(BubbleSound);
		Shake(5.f);
		Say(LOCTEXT("SayBoost", "[Тласък. Капсулата излита от кулата]"), 3.f);
	}
	if (Crossed(From, To, FT::Dark))
	{
		Say(LOCTEXT("SayDark", "[Тишина. Само дишането и скърцането на капсулата]"), 4.5f);
	}
	if (Crossed(From, To, FT::WatchUp) && Hero)
	{
		Hero->GetWatch()->SetOwnTime(FT::CountSeconds);
		Hero->GetWatch()->ShowMessage(LOCTEXT("WatchLast", "САМОУНИЩОЖЕНИЕ"));
	}
	if (To >= FT::LastCount && To < FT::Rise && Hero)
	{
		Hero->GetWatch()->SetOwnTime(FMath::Max(0.0, static_cast<double>(FT::CountSeconds) - (To - FT::LastCount)));
	}
	if (Crossed(From, To, FT::Flash) && Hero && Hero->GetWatch()->IsRaised())
	{
		// Погледът се връща към илюминатора: долу проблясва.
		Hero->GetWatch()->Toggle();
	}
	if (Crossed(From, To, FT::Shock))
	{
		Play(ShockSound);
		Play(CrackSound, 0.9f);
		Shake(6.f);
		FlickerTime = 3.5f;
		for (UStaticMeshComponent* Crack : Cracks)
		{
			Crack->SetVisibility(true);
		}
		Say(LOCTEXT("SayShock", "[Ударна вълна. „Нерей“ вече я няма]"), 3.5f);
	}
	if (IsBitter() && Crossed(From, To, FT::SecondShock))
	{
		Play(SecondShockSound);
		Shake(5.f);
		FlickerTime = 2.f;
		Say(LOCTEXT("SaySecond", "[Втори, по-глух тътен. Ракетите]"), 4.f);
	}
	if (Crossed(From, To, FT::Breach))
	{
		Play(SplashSound);
		Shake(2.5f);
		Say(LOCTEXT("SayBreach", "[Капсулата изскача на повърхността]"), 3.f);
		if (UNereyUserSettings& Settings = UNereyUserSettings::Get(); !Settings.bEscapeSeen)
		{
			Settings.bEscapeSeen = true;
			if (!GIsAutomationTesting)
			{
				Settings.SaveSettings();
			}
		}
	}
	if (Crossed(From, To, FT::Voice))
	{
		if (IsBitter())
		{
			Say(LOCTEXT("SayDose", "[Дозиметърът щрака все по-бързо]"), 5.f);
		}
		else
		{
			UGameplayStatics::PlaySound2D(this, RadioSound);
			Say(LOCTEXT("SayStatic", "[Радиото оживява]"), 3.f);
		}
	}
	if (!IsBitter() && Crossed(From, To, FT::Speech))
	{
		UGameplayStatics::PlaySound2D(this, VoiceSound, 1.7f);
		Say(LOCTEXT("SayRadio", "Радио: „СИГНАЛЪТ Е ПРИЕТ. ПОМОЩТА ИДВА“"), 4.4f);
	}
	if (Crossed(From, To, FT::Ending) && Stage == EStage::Launched)
	{
		SetStage(EStage::Finished);
		if (ANereyPlayerController* Player = Hero ? Hero->GetController<ANereyPlayerController>() : nullptr)
		{
			Player->StartEnding(HasProof());
		}
	}
}

void AEscapeCapsule::UpdateLaunch(float DeltaTime)
{
	const float From = Time;
	Time += DeltaTime;
	UpdateEvents(From, Time);

	if (SayTime > 0.f)
	{
		SayTime -= DeltaTime;
		if (SayTime <= 0.f)
		{
			if (ANereyCharacter* Hero = GetHero())
			{
				Hero->SetSubtitle(FText::GetEmpty());
			}
		}
	}
	if (ANereyCharacter* Hero = GetHero())
	{
		Hero->SetEyeOpenness(FT::GetEyes(Time));
	}
	// Капсулата скърца от водата наоколо, най-вече в тъмното.
	CreakTime -= DeltaTime;
	if (Time > FT::Clear && Time < FT::Breach && CreakTime <= 0.f && !CreakSounds.IsEmpty())
	{
		CreakTime = FMath::FRandRange(2.8f, 5.5f);
		Play(CreakSounds[FMath::RandHelper(CreakSounds.Num())], 0.5f, FMath::FRandRange(1.15f, 1.4f));
	}
	if (IsBitter() && FT::GetTickRate(Time) > 0.f)
	{
		TickTime -= DeltaTime;
		if (TickTime <= 0.f)
		{
			// Щракванията са неравномерни, както при истински прибор.
			TickTime = -FMath::Loge(FMath::FRandRange(0.05f, 1.f)) / FT::GetTickRate(Time);
			Play(TickSound, FMath::FRandRange(0.5f, 0.8f), FMath::FRandRange(0.95f, 1.05f));
		}
	}
}

void AEscapeCapsule::UpdateWindow()
{
	if (!WindowLook)
	{
		return;
	}
	const bool bLive = IsLaunched() && Time >= FT::Boost;
	const bool bAfloat = Time >= FT::Breach;
	const ANereyCharacter* Hero = GetHero();
	const UGameViewportClient* Client = GetWorld()->GetGameViewport();
	const bool bDeep = Time >= FT::Blink + 1.f && !bAfloat;
	if (bLive && Hero && Sea && Client && Client->Viewport && Client->Viewport->GetSizeXY().Y > 0)
	{
		const FIntPoint Screen = Client->Viewport->GetSizeXY();
		const double Aspect = static_cast<double>(Screen.X) / Screen.Y;
		const int32 Height = FMath::Min(Screen.Y, FMath::Min(WindowMaxHeight, UNereyUserSettings::Get().GetRenderHeight()));
		const FIntPoint Size(FMath::RoundToInt32(Height * Aspect), Height);
		// Ъгълът на камерата е за екран 16:9. На друг екран Unreal пази височината.
		const double Angle = FMath::RadiansToDegrees(2.0 * FMath::Atan(FMath::Tan(FMath::DegreesToRadians(Hero->GetCamera()->FieldOfView / 2.0)) / (16.0 / 9.0) * Aspect));
		const FTransform Eyes = Hero->GetCamera()->GetComponentTransform().GetRelativeTransform(GetActorTransform());
		const FTransform Plain(Eyes.GetRotation(), Eyes.GetTranslation());
		if (bAfloat && Surface)
		{
			Surface->Show(true, IsBitter());
			// Вълните я полюшват. Намаленото тресене ги успокоява.
			const double Sway = UNereyUserSettings::IsCalm() ? 0.35 : 1.0;
			const double Settle = 1.0 + 2.5 * FMath::Exp(-(Time - FT::Breach) / 2.2);
			const FRotator Turn(FloatPitch + (2.2 * FMath::Sin(Time * 0.9) + 0.8 * FMath::Sin(Time * 1.7)) * Sway * Settle, 0.0, 2.6 * FMath::Sin(Time * 0.7 + 1.0) * Sway * Settle);
			const FVector Place(0.0, 0.0, FloatEyes - SeatedEyes + 9.0 * FMath::Sin(Time * 0.8) * Sway * Settle);
			const FTransform View = Plain * FTransform(Turn, Place);
			Surface->SetEyes(View.GetLocation().Z / 100.0);
			Sea->WatchFrom(View, Angle, Size, Surface);
		}
		else if (!bAfloat && !bDeep)
		{
			// Първо тъмнее корпусът, а лампите по него се виждат най-дълго.
			Sea->DimHull(1.f - FMath::SmoothStep(FT::Dark - 8.f, FT::Dark - 1.f, Time));
			Sea->WatchFrom(Plain * FTransform(FT::GetTurn(Time), FT::GetPlace(Time)) * Sea->GetBoat(), Angle, Size, nullptr);
		}
		WindowLook->SetTextureParameterValue(TEXT("Picture"), Sea->GetWindowPicture());
	}
	const float Day = FT::GetDaylight(Time);
	const float Calm = UNereyUserSettings::IsCalm() ? 0.35f : 1.f;
	WindowLook->SetScalarParameterValue(TEXT("Live"), bLive ? 1.f : 0.f);
	WindowLook->SetScalarParameterValue(TEXT("Scene"), bLive && !bDeep ? 1.f : 0.f);
	WindowLook->SetScalarParameterValue(TEXT("Air"), bAfloat ? 1.f : 0.f);
	WindowLook->SetScalarParameterValue(TEXT("Foam"), IsLaunched() ? FT::GetFoam(Time) : 0.f);
	const float Runoff = IsLaunched() ? FT::GetRunoff(Time) : 0.f;
	WindowLook->SetScalarParameterValue(TEXT("Runoff"), Runoff);
	// После водата се стече, но дребните капки остават.
	WindowLook->SetScalarParameterValue(TEXT("Wet"), bAfloat && IsLaunched() ? FMath::Lerp(0.34f, 0.95f, Runoff) : 0.f);
	WindowLook->SetScalarParameterValue(TEXT("Day"), IsLaunched() && !bAfloat ? Day : 0.f);
	WindowLook->SetScalarParameterValue(TEXT("Blast"), IsLaunched() ? FT::GetBlast(Time, IsBitter()) * Calm : 0.f);
	// Окото свиква: отблизо прожекторите са силни, а от 40 метра едва се виждат.
	WindowLook->SetScalarParameterValue(TEXT("Exposure"), FMath::GetMappedRangeValueClamped(FVector2D(20.0, 46.0), FVector2D(0.24, 6.0), FT::GetDistance(Time)) * (1.f - FMath::SmoothStep(FT::Dark - 1.f, FT::Dark + 3.f, Time)));
	WindowLook->SetVectorParameterValue(TEXT("Water"), FMath::Lerp(DeepWater, BlueWater, Day));
}

void AEscapeCapsule::UpdateLights(float DeltaTime)
{
	FlickerTime = FMath::Max(0.f, FlickerTime - DeltaTime);
	const bool bOut = IsLaunched();
	// Намаленото мигане оставя само едно плавно потъмняване.
	const float Flicker = FlickerTime <= 0.f ? 1.f : UNereyUserSettings::IsCalm() ? 0.6f : FMath::PerlinNoise1D(FlickerTime * 9.f) > 0.05f ? 1.f : 0.12f;
	const float Dark = bOut ? FMath::SmoothStep(FT::Clear - 1.f, FT::Clear + 6.f, Time) : 0.f;
	const float Day = bOut ? FMath::Max(FT::GetDaylight(Time) * 0.6f, Time >= FT::Breach ? 1.f : 0.f) : 0.f;
	RoomLight->SetIntensity(bOut ? 0.f : 2.2f);
	// Червената светлина е силна при откачането, после остава колкото да се виждат ръцете.
	RedLight->SetIntensity(bOut ? FMath::Lerp(2.6f, 0.22f, Dark) * Flicker * (1.f - 0.8f * Day) : 0.f);
	const float Blast = bOut ? FT::GetBlast(Time, IsBitter()) * (UNereyUserSettings::IsCalm() ? 0.35f : 1.f) : 0.f;
	const FLinearColor DayColor = Time < FT::Breach ? FLinearColor(0.25f, 0.65f, 1.f) : IsBitter() ? FLinearColor(0.72f, 0.78f, 0.82f) : FLinearColor(1.f, 0.72f, 0.45f);
	WindowLight->SetLightColor(FMath::Lerp(DayColor, FLinearColor(1.f, 0.86f, 0.6f), FMath::Clamp(Blast, 0.f, 1.f)));
	WindowLight->SetIntensity(5.f * Day + 3.5f * Blast);
}

void AEscapeCapsule::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	UpdateSilence(DeltaTime);
	if (bLaunchWhenPlaying)
	{
		const ANereyGameMode* GameMode = GetWorld()->GetAuthGameMode<ANereyGameMode>();
		if (ANereyCharacter* Hero = GetHero(); Hero && GameMode && GameMode->GetPhase() == EGamePhase::Playing)
		{
			bLaunchWhenPlaying = false;
			SeatNow(*Hero);
			Launch();
		}
	}
	UpdateFinger(DeltaTime);
	UpdateSeat(DeltaTime);
	UpdateLoops(DeltaTime);
	if (IsLaunched())
	{
		UpdateLaunch(DeltaTime);
	}
	UpdateWindow();
	UpdateLights(DeltaTime);
}

#undef LOCTEXT_NAMESPACE
