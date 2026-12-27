#include "Puzzles/MissileConsole.h"

#include "AudioDevice.h"
#include "Components/AudioComponent.h"
#include "Components/BoxComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Core/NereyUserSettings.h"
#include "Core/StorySubsystem.h"
#include "Engine/World.h"
#include "Inventory/InventoryComponent.h"
#include "Inventory/ItemDefinition.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Player/NereyCharacter.h"
#include "Player/WristWatchComponent.h"
#include "Puzzles/ShapeParts.h"
#include "TimerManager.h"
#include "UI/LabelComponent.h"

#define LOCTEXT_NAMESPACE "Nerey"

namespace
{
	// Местата са същите като в Tools/models/missile_layout.py: сменят се заедно.
	constexpr double ConsoleTop = 84.0;
	/** Ключалките са на 4 метра една от друга. Лявата за гледащия е към +Y. */
	constexpr double LockY[] = { 200.0, -200.0 };
	constexpr double LockX = 43.0;
	constexpr double LockZ = 98.0;
	/** Средата на дръжката и краят ѝ, за който се закача пружината, спрямо оста на ключа. */
	const FVector KeyGrip(6.0, 0.0, 0.0);
	const FVector KeyEnd(6.0, -7.0, 0.0);
	/** Къде по парапета е закачен другият край. */
	const FVector RailPoint(47.0, 230.0, 107.0);
	/** Превключвателите са вдясно от клавиатурата. */
	constexpr double SwitchY[] = { -52.0, -74.0, -96.0, -118.0 };
	constexpr double SwitchX = 27.0;
	constexpr double SwitchZ = 120.0;
	constexpr double GuardZ = 132.0;
	const FVector SwitchGripPoint(8.0, 0.0, 0.0);
	constexpr double SwitchAngle = 32.0;
	constexpr double GuardAngle = 118.0;

	/** Дълги са колкото моделите без опъване. */
	constexpr double HolderLength = 24.0;

	constexpr float KeyTurnTime = 0.45f;
	/** Дръжката на ключа е напречна, а завъртян е отвесна, с дланта наляво. */
	constexpr double KeyTurnAngle = 90.0;
	/** Колкото стига ръката: от едната ключалка другата не може да се държи. */
	constexpr double KeyReach = 190.0;
	/** Ако ръката не може да стигне дръжката, нещата пак стават. */
	constexpr float HandWait = 0.9f;
	/** Толкова трае носенето на пружината до ключа. */
	constexpr float CarryTime = 0.6f;
	/** Ръката остава за малко, преди да пусне. */
	constexpr float HandLinger = 0.35f;
	constexpr float SwitchLinger = 0.45f;
	/** Колко държат грешните предмети, след като ръката пусне. */
	constexpr float StrapTime = 1.6f;
	constexpr float ScrewdriverTime = 0.9f;
	/** След грешен ред времето тръгва пак чак след толкова секунди. */
	constexpr float SwitchPause = 5.f;

	constexpr float AlarmLocked = 0.22f;
	constexpr float AlarmOpen = 1.35f;
	/** Щракането от отмяната се чува, после идва тишината. */
	constexpr float SilenceDelay = 0.35f;
	constexpr float SoundReturn = 1.5f;

	FText GetCancelledText()
	{
		return LOCTEXT("LaunchCancelled", "ИЗСТРЕЛВАНЕ: ОТМЕНЕНО\nСАМОУНИЩОЖЕНИЕ: АКТИВНО\nРАКЕТИТЕ СА НА БОРДА");
	}

	const FLinearColor MissileRed(1.f, 0.03f, 0.016f);
	const FLinearColor MissileAmber(1.f, 0.45f, 0.06f);
	const FLinearColor MissileGreen(0.1f, 1.f, 0.25f);
}

bool FLaunchRule::IsRightOrder(const TArray<int32>& Missiles)
{
	if (Missiles.Num() != MissileCount)
	{
		return false;
	}
	for (int32 Index = 0; Index < MissileCount; ++Index)
	{
		if (Missiles[Index] != LaunchOrder[MissileCount - 1 - Index])
		{
			return false;
		}
	}
	return true;
}

FString FLaunchRule::GetLaunchText()
{
	FString Text;
	for (const int32 Missile : LaunchOrder)
	{
		Text += (Text.IsEmpty() ? TEXT("") : TEXT(" – ")) + FString::FromInt(Missile);
	}
	return Text;
}

ELaunchEvent FLaunchLock::Advance(bool bBothTurned, bool bPaused, float DeltaTime)
{
	if (IsOpen())
	{
		Held = 0.f;
		Left = bPaused ? Left : FMath::Max(0.f, Left - DeltaTime);
		return IsOpen() ? ELaunchEvent::None : ELaunchEvent::Locked;
	}
	Held = bBothTurned ? Held + DeltaTime : 0.f;
	if (Held < HoldTime)
	{
		return ELaunchEvent::None;
	}
	Held = 0.f;
	Left = OpenTime;
	return ELaunchEvent::Unlocked;
}

AMissileConsole::AMissileConsole()
{
	Code = TEXT("725");
	PuzzleNumber = 6;
	ErrorTime = 5.f;

	// Гледа по +X, нулата е на пода, в средата на стената зад пулта. Моделите се слагат в BP_MissileConsole.
	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));
	Body = ShapeParts::Make(*this, TEXT("Body"), RootComponent, FVector(31.0, 0.0, ConsoleTop / 2.0), FVector(62.0, 440.0, ConsoleTop));
	Body->SetCollisionResponseToChannel(ECC_Pawn, ECR_Block);

	const auto MakePart = [this](const TCHAR* Name, int32 Index, USceneComponent* Parent, const FVector& Center, const FVector& Size, ShapeParts::EShape Shape = ShapeParts::EShape::Cube)
	{
		// Мерникът лови само невидимите зони.
		UStaticMeshComponent* Part = ShapeParts::Make(*this, *FString::Printf(TEXT("%s%d"), Name, Index), Parent, Center, Size, Shape);
		Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		return Part;
	};
	const auto MakePivot = [this](const FString& Name, const FVector& Place)
	{
		USceneComponent* Pivot = CreateDefaultSubobject<USceneComponent>(*Name);
		Pivot->SetupAttachment(RootComponent);
		Pivot->SetRelativeLocation(Place);
		return Pivot;
	};
	const auto MakeGrip = [this](const FString& Name, const FVector& Place, const FVector& Extent)
	{
		UBoxComponent* Grip = CreateDefaultSubobject<UBoxComponent>(*Name);
		Grip->SetupAttachment(RootComponent);
		Grip->SetRelativeLocation(Place);
		Grip->SetBoxExtent(Extent);
		Grip->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
		Grip->SetCollisionResponseToAllChannels(ECR_Ignore);
		Grip->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
		return Grip;
	};

	// Клавиатурата е обща със сейфа и терминала.
	BuildPad(RootComponent, { FVector(24.6, 5.0, 160.0), FVector2D(64.0, 22.0), 36.f, FVector(24.9, 14.0, 138.0), FVector(24.6, -20.0, 118.0) });
	LampLight->SetIntensity(0.2f);
	StatusScreen = CreateDefaultSubobject<ULabelComponent>(TEXT("StatusScreen"));
	StatusScreen->SetupAttachment(RootComponent);
	StatusScreen->SetRelativeLocation(FVector(24.6, 88.0, 138.0));
	StatusScreen->Setup(FVector2D(86.0, 60.0), 56.f);
	for (ULabelComponent* Screen : { Display.Get(), StatusScreen.Get() })
	{
		Screen->TextColor = FLinearColor(1.f, 0.55f, 0.12f);
		Screen->BackColor = FLinearColor(0.01f, 0.01f, 0.01f);
	}

	for (int32 Lock = 0; Lock < LockCount; ++Lock)
	{
		const double Y = LockY[Lock];
		KeyPivots.Add(MakePivot(FString::Printf(TEXT("KeyPivot%d"), Lock), FVector(LockX, Y, LockZ)));
		Handles.Add(MakePart(TEXT("Handle"), Lock, KeyPivots[Lock], KeyGrip, FVector(3.4, 16.0, 3.4)));
		KeyParts.Add(MakePart(TEXT("Key"), Lock, KeyPivots[Lock], FVector(10.0, 0.0, 0.0), FVector(6.0, 0.6, 3.0)));
		KeyParts[Lock]->SetVisibility(false);
		LockLamps.Add(MakePart(TEXT("LockLamp"), Lock, RootComponent, FVector(37.4, Y - 11.5, 109.5), FVector(2.4, 3.0, 3.0), ShapeParts::EShape::Sphere));
		LockGrips.Add(MakeGrip(FString::Printf(TEXT("LockGrip%d"), Lock), FVector(40.0, Y, LockZ), FVector(12.0, 15.0, 15.0)));
	}
	Hook = MakePivot(TEXT("Hook"), RailPoint);
	for (int32 Shape = 0; Shape < 3; ++Shape)
	{
		HolderParts.Add(MakePart(TEXT("Holder"), Shape, RootComponent, RailPoint, FVector(3.0, 24.0, 3.0)));
		HolderParts[Shape]->SetVisibility(false);
	}

	for (int32 Index = 0; Index < FLaunchRule::MissileCount; ++Index)
	{
		const double Y = SwitchY[Index];
		SwitchPivots.Add(MakePivot(FString::Printf(TEXT("SwitchPivot%d"), Index), FVector(SwitchX, Y, SwitchZ)));
		Switches.Add(MakePart(TEXT("Switch"), Index, SwitchPivots[Index], FVector(4.0, 0.0, 0.0), FVector(9.0, 2.5, 2.5)));
		Guards.Add(MakePart(TEXT("Guard"), Index, RootComponent, FVector(24.5, Y, GuardZ), FVector(2.0, 10.0, 2.0)));
		SwitchLamps.Add(MakePart(TEXT("SwitchLamp"), Index, RootComponent, FVector(25.0, Y - 8.4, 109.5), FVector(2.0, 2.4, 2.4), ShapeParts::EShape::Sphere));
		SwitchGrips.Add(MakeGrip(FString::Printf(TEXT("SwitchGrip%d"), Index + 1), FVector(29.0, Y, 117.0), FVector(8.0, 9.8, 17.0)));
	}

	Alarm = CreateDefaultSubobject<UAudioComponent>(TEXT("Alarm"));
	Alarm->SetupAttachment(RootComponent);
	Alarm->SetRelativeLocation(FVector(24.0, 60.0, 172.0));
	Alarm->bAutoActivate = false;
}

void AMissileConsole::BeginPlay()
{
	Super::BeginPlay();
	for (UStaticMeshComponent* Part : LockLamps)
	{
		LockLampMaterials.Add(Part->CreateDynamicMaterialInstance(0));
	}
	for (UStaticMeshComponent* Part : SwitchLamps)
	{
		SwitchLampMaterials.Add(Part->CreateDynamicMaterialInstance(0));
	}
	if (UStorySubsystem* Story = GetWorld()->GetSubsystem<UStorySubsystem>())
	{
		Story->OnProgress.AddUObject(this, &AMissileConsole::HandleProgress);
		HandleProgress(Story->GetProgress());
	}
	UpdateSwitches(0.f);
	UpdateLook();
}

void AMissileConsole::EndPlay(const EEndPlayReason::Type Reason)
{
	// Рестарт или друг запис по средата на тишината: следващата игра трябва да се чува.
	if (FAudioDeviceHandle Device = SilenceTime > 0.f ? GetWorld()->GetAudioDevice() : FAudioDeviceHandle())
	{
		Device->SetTransientPrimaryVolume(UNereyUserSettings::Get().Volume);
	}
	Super::EndPlay(Reason);
}

void AMissileConsole::HandleProgress(int32 Progress)
{
	bPower |= Progress >= PoweredAfterPuzzle;
	bEmpty |= Progress > PuzzleNumber;
	UpdateLook();
}

ANereyCharacter* AMissileConsole::GetHero() const
{
	return Operator.IsValid() ? Operator.Get() : Cast<ANereyCharacter>(UGameplayStatics::GetPlayerPawn(this, 0));
}

UPrimitiveComponent* AMissileConsole::GetLockPart(int32 Lock) const { return LockGrips[Lock]; }
UPrimitiveComponent* AMissileConsole::GetSwitchPart(int32 Missile) const { return SwitchGrips[Missile - 1]; }

EKeyHolder AMissileConsole::GetHolderKind(const UItemDefinition* Item)
{
	if (!Item)
	{
		return EKeyHolder::None;
	}
	return Item->Kind == TEXT("Strap") ? EKeyHolder::Strap : Item->Kind == TEXT("Screwdriver") ? EKeyHolder::Screwdriver : Item->Kind == TEXT("Spring") ? EKeyHolder::Spring : EKeyHolder::None;
}

FText AMissileConsole::GetInteractionPrompt(const ANereyCharacter& Player, const UPrimitiveComponent* Part) const
{
	if (IsSolved() || !bPower)
	{
		return FText::GetEmpty();
	}
	if (const int32 Lock = LockGrips.IndexOfByKey(Part); Lock != INDEX_NONE)
	{
		if (!Keys[Lock].bIn)
		{
			if (Player.GetInventory()->Contains(GetKeyItem(Lock)))
			{
				return FText::Format(LOCTEXT("InsertKey", "Сложи: ключ {0}"), Lock + 1);
			}
			return Lock == 0 ? LOCTEXT("NeedKey1", "Трябва ключ 1. Беше в сейфа на капитана.") : LOCTEXT("NeedKey2", "Трябва ключ 2");
		}
		if (Lock == 0 && Holder == EKeyHolder::Spring)
		{
			return HolderStage == EHolderStage::Hold ? LOCTEXT("SpringHolds", "Пружината държи ключа") : FText::GetEmpty();
		}
		if (Lock == 0 && Holder != EKeyHolder::None)
		{
			return FText::GetEmpty();
		}
		const UItemDefinition* Selected = Player.GetInventory()->GetSelected();
		if (Lock == 0 && GetHolderKind(Selected) != EKeyHolder::None)
		{
			return FText::Format(LOCTEXT("FixKey", "Закрепи завъртения ключ: {0}"), Selected->DisplayName);
		}
		return FText::Format(LOCTEXT("HoldKey", "Задръж: завърти ключ {0}"), Lock + 1);
	}
	if (const int32 Switch = SwitchGrips.IndexOfByKey(Part); Switch != INDEX_NONE)
	{
		if (!LaunchLock.IsOpen())
		{
			return LOCTEXT("SwitchLocked", "Пултът е заключен");
		}
		return !IsAccepted() ? LOCTEXT("SwitchNeedsCode", "Първо кодът за ЦЕРБЕР")
			: FText::Format(IsSwitchUp(Switch + 1) ? LOCTEXT("SwitchBack", "Върни: ракета {0}") : LOCTEXT("SwitchOff", "Спри: ракета {0}"), Switch + 1);
	}
	return Super::GetInteractionPrompt(Player, Part);
}

void AMissileConsole::Interact(ANereyCharacter& Player, UPrimitiveComponent* Part)
{
	if (IsSolved() || !bPower)
	{
		return;
	}
	Operator = &Player;
	if (const int32 Lock = LockGrips.IndexOfByKey(Part); Lock != INDEX_NONE)
	{
		FKeyState& Key = Keys[Lock];
		if (!Key.bIn)
		{
			// Ключът остава в пулта: оттам не може да се изгуби.
			if (KeyItems.IsValidIndex(Lock) && Player.GetInventory()->Remove(KeyItems[Lock]))
			{
				Key.bIn = true;
				UGameplayStatics::PlaySoundAtLocation(this, KeyInSound, KeyPivots[Lock]->GetComponentLocation());
				UpdateLook();
			}
			return;
		}
		if (Lock == 0 && Holder != EKeyHolder::None)
		{
			return;
		}
		UItemDefinition* Selected = Player.GetInventory()->GetSelected();
		if (const EKeyHolder Kind = GetHolderKind(Selected); Lock == 0 && Kind != EKeyHolder::None)
		{
			StartHolder(Player, *Selected, Kind);
			return;
		}
		HandLock = Lock;
		HandTime = 0.f;
		SwitchQueue.Reset();
		Player.HoldUse();
		Player.GetWatch()->Grab(KeyPivots[Lock], KeyGrip);
		return;
	}
	if (const int32 Switch = SwitchGrips.IndexOfByKey(Part); Switch != INDEX_NONE)
	{
		ReachFor(Player, Switch + 1);
		return;
	}
	Super::Interact(Player, Part);
}

bool AMissileConsole::IsSilent() const
{
	return SilenceTime > SoundReturn && SilenceTime <= SoundReturn + SilenceDuration;
}

bool AMissileConsole::IsHandReady(const USceneComponent* Handle, float Waited) const
{
	return Waited > HandWait || (Operator.IsValid() && Operator->GetWatch()->IsHolding(Handle));
}

void AMissileConsole::ReleaseHand()
{
	if (Operator.IsValid())
	{
		Operator->GetWatch()->Release();
	}
}

void AMissileConsole::StartHolder(ANereyCharacter& Player, UItemDefinition& Item, EKeyHolder Kind)
{
	Holder = Kind;
	HolderItem = &Item;
	HolderStage = EHolderStage::Carry;
	HolderTime = HookShare = Slip = 0.f;
	HandLock = INDEX_NONE;
	SwitchQueue.Reset();
	Player.GetInventory()->Remove(&Item);
	PlaceHolder();
	Player.GetWatch()->Grab(Hook, FVector::ZeroVector);
	UpdateLook();
}

void AMissileConsole::PlaceHolder()
{
	const FVector End = KeyPivots[0]->GetRelativeTransform().TransformPosition(KeyEnd);
	const float Share = FMath::SmoothStep(0.f, 1.f, HookShare);
	// Ръката носи края по лека дъга към играча, а изплъзналият се предмет пада.
	const FVector Place = FMath::Lerp(RailPoint - FVector(0.0, 10.0, 0.0), End, Share) + FVector(7.0, 0.0, 3.0) * FMath::Sin(Share * UE_PI);
	Hook->SetRelativeLocation(Place);
	if (Holder == EKeyHolder::None)
	{
		return;
	}
	UStaticMeshComponent* Part = HolderParts[static_cast<int32>(Holder) - 1];
	const bool bStretch = Holder != EKeyHolder::Screwdriver;
	const FVector Tip = Place + FVector(4.0, 5.0, -15.0) * (bStretch ? 0.5 : 0.2) * Slip;
	const FVector Along = Tip - RailPoint;
	Part->SetRelativeLocationAndRotation(RailPoint + (bStretch ? FVector::ZeroVector : FVector(0.0, 0.0, -21.0) * FMath::Square(Slip)),
		FRotationMatrix::MakeFromYZ(Along, FVector::UpVector).Rotator());
	Part->SetRelativeScale3D(FVector(1.0, bStretch ? Along.Size() / HolderLength : 1.0, 1.0));
}

void AMissileConsole::UpdateHolder(float DeltaTime)
{
	if (Holder == EKeyHolder::None)
	{
		return;
	}
	HolderTime += DeltaTime;
	// Ако играчът вече държи друго или се е отдалечил, пружината се дозакача без ръката му.
	const bool bHandFree = HandLock == INDEX_NONE && SwitchQueue.IsEmpty() && Operator.IsValid()
		&& FVector::Dist(Operator->GetPawnViewLocation(), LockGrips[0]->GetComponentLocation()) <= KeyReach;
	switch (HolderStage)
	{
	case EHolderStage::Carry:
		if (HookShare > 0.f || IsHandReady(Hook, HolderTime))
		{
			if (HookShare <= 0.f)
			{
				UGameplayStatics::PlaySoundAtLocation(this, Holder == EKeyHolder::Spring ? SpringSound : Holder == EKeyHolder::Strap ? StrapSound : KeyInSound, Hook->GetComponentLocation());
			}
			HookShare = FMath::Min(1.f, HookShare + DeltaTime / CarryTime);
		}
		if (HookShare >= 1.f)
		{
			HolderStage = EHolderStage::Turn;
			HolderTime = 0.f;
			if (bHandFree)
			{
				Operator->GetWatch()->Grab(KeyPivots[0], KeyGrip);
			}
		}
		break;
	case EHolderStage::Turn:
		if (Keys[0].Turn >= 1.f && HolderTime > KeyTurnTime + HandLinger)
		{
			HolderStage = EHolderStage::Hold;
			HolderTime = 0.f;
			if (HandLock == INDEX_NONE && SwitchQueue.IsEmpty())
			{
				ReleaseHand();
			}
		}
		break;
	case EHolderStage::Hold:
	{
		if (Holder == EKeyHolder::Spring)
		{
			break;
		}
		const bool bStrap = Holder == EKeyHolder::Strap;
		const float Duration = bStrap ? StrapTime : ScrewdriverTime;
		// Вижда се как предметът поддава, преди да пусне.
		Slip = FMath::Square(FMath::Min(1.f, HolderTime / Duration));
		if (HolderTime < Duration)
		{
			break;
		}
		Holder = EKeyHolder::None;
		UGameplayStatics::PlaySoundAtLocation(this, bStrap ? StrapSound : ScrewdriverSound, KeyPivots[0]->GetComponentLocation(), 1.f, bStrap ? 0.8f : 1.f);
		if (ANereyCharacter* Hero = GetHero())
		{
			Hero->GetInventory()->Add(HolderItem);
			Hero->ShowNote(bStrap ? LOCTEXT("StrapSlips", "Каишът се изплъзна.") : LOCTEXT("ScrewdriverFalls", "Отвертката падна."), 3.f);
		}
		HolderItem = nullptr;
		break;
	}
	}
	PlaceHolder();
}

void AMissileConsole::UpdateKeys(float DeltaTime)
{
	HandTime += DeltaTime;
	if (HandLock != INDEX_NONE)
	{
		const bool bNear = Operator.IsValid() && FVector::Dist(Operator->GetPawnViewLocation(), LockGrips[HandLock]->GetComponentLocation()) <= KeyReach;
		// Вдигне ли се часовникът, ръката вече не държи ключа.
		if (!bNear || !Operator->IsUseHeld() || !Operator->GetWatch()->IsReaching())
		{
			HandLock = INDEX_NONE;
			ReleaseHand();
		}
	}
	for (int32 Lock = 0; Lock < LockCount; ++Lock)
	{
		FKeyState& Key = Keys[Lock];
		const bool bHand = Lock == HandLock && (Key.bWanted || IsHandReady(KeyPivots[Lock], HandTime));
		const bool bFixed = Lock == 0 && Holder != EKeyHolder::None && (HolderStage == EHolderStage::Hold || (HolderStage == EHolderStage::Turn && (Key.bWanted || IsHandReady(KeyPivots[0], HolderTime))));
		const bool bWanted = Key.bIn && (bHand || bFixed);
		if (bWanted != Key.bWanted)
		{
			Key.bWanted = bWanted;
			UGameplayStatics::PlaySoundAtLocation(this, bWanted ? KeyTurnSound : KeyBackSound, KeyPivots[Lock]->GetComponentLocation());
		}
		Key.Turn = FMath::FInterpConstantTo(Key.Turn, bWanted ? 1.f : 0.f, DeltaTime, 1.f / KeyTurnTime);
		KeyPivots[Lock]->SetRelativeRotation(FRotator(0.0, 0.0, KeyTurnAngle * FMath::SmoothStep(0.f, 1.f, Key.Turn)));
	}
}

bool AMissileConsole::CanFlip(int32 Missile) const
{
	return !IsSolved() && bPower && LaunchLock.IsOpen() && IsAccepted() && Missile >= 1 && Missile <= FLaunchRule::MissileCount;
}

void AMissileConsole::ReachFor(ANereyCharacter& Player, int32 Missile)
{
	if (CanFlip(Missile))
	{
		Operator = &Player;
		// Още докато ръката посяга, времето стои.
		SwitchIdle = 0.f;
		if (SwitchQueue.IsEmpty())
		{
			SwitchTime = 0.f;
		}
		SwitchQueue.Add(Missile);
		Player.GetWatch()->Grab(SwitchPivots[SwitchQueue[0] - 1], SwitchGripPoint);
	}
}

void AMissileConsole::UpdateSwitches(float DeltaTime)
{
	SwitchTime += DeltaTime;
	if (!SwitchQueue.IsEmpty())
	{
		const int32 Missile = SwitchQueue[0];
		if (!CanFlip(Missile))
		{
			SwitchQueue.Reset();
			ReleaseHand();
		}
		else if (IsHandReady(SwitchPivots[Missile - 1], SwitchTime))
		{
			SwitchQueue.RemoveAt(0);
			SwitchTime = 0.f;
			FlipSwitch(Missile);
			if (!SwitchQueue.IsEmpty() && Operator.IsValid())
			{
				Operator->GetWatch()->Grab(SwitchPivots[SwitchQueue[0] - 1], SwitchGripPoint);
			}
		}
	}
	else if (Operator.IsValid() && SwitchTime > SwitchLinger)
	{
		for (const USceneComponent* Pivot : SwitchPivots)
		{
			if (Operator->GetWatch()->IsHolding(Pivot))
			{
				ReleaseHand();
			}
		}
	}
	for (int32 Index = 0; Index < FLaunchRule::MissileCount; ++Index)
	{
		const bool bUp = IsSwitchUp(Index + 1);
		const bool bInHand = SwitchQueue.Contains(Index + 1) || (Operator.IsValid() && Operator->GetWatch()->IsHolding(SwitchPivots[Index]));
		const float GuardWanted = bUp || bInHand ? 1.f : 0.f;
		if (GuardWanted > 0.f && GuardShown[Index] <= 0.f && DeltaTime > 0.f)
		{
			UGameplayStatics::PlaySoundAtLocation(this, GuardSound, Guards[Index]->GetComponentLocation());
		}
		SwitchShown[Index] = FMath::FInterpConstantTo(SwitchShown[Index], bUp ? 1.f : 0.f, DeltaTime, 7.f);
		// Капачето чака превключвателя да се върне под него.
		GuardShown[Index] = FMath::FInterpConstantTo(GuardShown[Index], GuardWanted > 0.f || SwitchShown[Index] > 0.f ? 1.f : 0.f, DeltaTime, 4.5f);
		SwitchPivots[Index]->SetRelativeRotation(FRotator(FMath::Lerp(-SwitchAngle, SwitchAngle, static_cast<double>(SwitchShown[Index])), 0.0, 0.0));
		Guards[Index]->SetRelativeRotation(FRotator(GuardAngle * FMath::SmoothStep(0.f, 1.f, GuardShown[Index]), 0.0, 0.0));
	}
}

void AMissileConsole::UpdateSound(float DeltaTime)
{
	const bool bWanted = bPower && !IsSolved();
	if (bWanted != Alarm->IsPlaying() && Alarm->GetSound())
	{
		bWanted ? Alarm->Play() : Alarm->Stop();
	}
	AlarmVolume = FMath::FInterpTo(AlarmVolume, LaunchLock.IsOpen() ? AlarmOpen : AlarmLocked, DeltaTime, 4.f);
	Alarm->SetVolumeMultiplier(FMath::Max(AlarmVolume, 0.01f));

	if (SilenceTime <= 0.f)
	{
		return;
	}
	SilenceTime = FMath::Max(0.f, SilenceTime - DeltaTime);
	// Времето върви назад: щракането, тишината и после звукът се връща постепенно.
	const float Passed = SilenceDelay + SilenceDuration + SoundReturn - SilenceTime;
	const float Share = Passed < SilenceDelay ? 1.f : FMath::Clamp((Passed - SilenceDelay - SilenceDuration) / SoundReturn, 0.f, 1.f);
	if (FAudioDeviceHandle Device = GetWorld()->GetAudioDevice())
	{
		Device->SetTransientPrimaryVolume(UNereyUserSettings::Get().Volume * Share);
	}
}

bool AMissileConsole::FlipSwitch(int32 Missile)
{
	if (!CanFlip(Missile))
	{
		return false;
	}
	SwitchIdle = 0.f;
	UGameplayStatics::PlaySoundAtLocation(this, SwitchSound, SwitchPivots[Missile - 1]->GetComponentLocation());
	if (Order.Remove(Missile) == 0)
	{
		Order.Add(Missile);
	}
	// Чак след четвъртия: така грешният ред не издава докъде е бил верен.
	if (Order.Num() == FLaunchRule::MissileCount)
	{
		if (FLaunchRule::IsRightOrder(Order))
		{
			Finish();
		}
		else
		{
			Order.Reset();
			UGameplayStatics::PlaySoundAtLocation(this, WrongSound, StatusScreen->GetComponentLocation());
			ReportResult(EPuzzleResult::Wrong);
		}
	}
	UpdateLook();
	return true;
}

void AMissileConsole::Finish()
{
	UGameplayStatics::PlaySoundAtLocation(this, CancelSound, StatusScreen->GetComponentLocation());
	if (ANereyCharacter* Hero = GetHero())
	{
		// Преди записа: кодът вече не трябва и на часовника остава новото съобщение.
		Hero->GetWatch()->RememberCode(FString());
		Hero->GetWatch()->SetMessage(GetCancelledText());
	}
	SilenceTime = SilenceDelay + SilenceDuration + SoundReturn;
	ReportResult(EPuzzleResult::Solved);
	// Ръката с часовника се вдига чак след тишината.
	GetWorldTimerManager().SetTimer(MessageTimer, FTimerDelegate::CreateWeakLambda(this, [this]
	{
		if (const ANereyCharacter* Hero = GetHero())
		{
			Hero->GetWatch()->ShowMessage(GetCancelledText());
		}
	}), SilenceDelay + SilenceDuration, false);
}

void AMissileConsole::HandleRestored()
{
	Super::HandleRestored();
	bPower = true;
	for (FKeyState& Key : Keys)
	{
		Key.bIn = true;
	}
	Keys[0].Turn = 1.f;
	Keys[0].bWanted = true;
	Holder = EKeyHolder::Spring;
	HolderStage = EHolderStage::Hold;
	HookShare = 1.f;
	Order.Reset();
	for (int32 Index = FLaunchRule::MissileCount - 1; Index >= 0; --Index)
	{
		Order.Add(FLaunchRule::LaunchOrder[Index]);
	}
	if (ANereyCharacter* Hero = GetHero())
	{
		Hero->GetWatch()->RememberCode(FString());
		Hero->GetWatch()->SetMessage(GetCancelledText());
	}
	UpdateKeys(0.f);
	PlaceHolder();
	UpdateSwitches(1.f);
	UpdateLook();
}

FText AMissileConsole::GetStatusText() const
{
	if (!bPower)
	{
		return FText::GetEmpty();
	}
	if (IsSolved())
	{
		return bEmpty ? LOCTEXT("LaunchEmpty", "ИЗСТРЕЛВАНЕ: ОТМЕНЕНО\nСАМОУНИЩОЖЕНИЕ: АКТИВНО\nШАХТИТЕ СА ПРАЗНИ") : GetCancelledText();
	}
	FString Lines;
	for (int32 Missile = 1; Missile <= FLaunchRule::MissileCount; ++Missile)
	{
		Lines += FText::Format(IsSwitchUp(Missile) ? LOCTEXT("MissileStopped", "РАКЕТА {0}: СПРЯНА") : LOCTEXT("MissileReady", "РАКЕТА {0}: ГОТОВА"), Missile).ToString() + TEXT("\n");
	}
	return FText::Format(LOCTEXT("LaunchOrder", "{0}РЕД НА ИЗСТРЕЛВАНЕ:\n{1}"), FText::FromString(Lines), FText::FromString(FLaunchRule::GetLaunchText()));
}

FText AMissileConsole::GetDisplayText() const
{
	if (!bPower)
	{
		return FText::GetEmpty();
	}
	if (IsSolved())
	{
		return LOCTEXT("ConsoleDone", "ИЗСТРЕЛВАНЕ:\nОТМЕНЕНО");
	}
	if (!LaunchLock.IsOpen())
	{
		const bool bFirst = IsTurned(0), bSecond = IsTurned(1);
		if (bFirst && bSecond)
		{
			return FText::Format(LOCTEXT("ConsoleBoth", "ДВАТА КЛЮЧА СА ЗАВЪРТЕНИ\nОЩЕ {0}"), FMath::CeilToInt32(FLaunchLock::HoldTime - LaunchLock.Held));
		}
		return bFirst || bSecond ? LOCTEXT("ConsoleOne", "ЧАКА СЕ\nВТОРИ КЛЮЧ") : LOCTEXT("ConsoleLocked", "ПУЛТЪТ Е ЗАКЛЮЧЕН\nНУЖНИ СА ДВА КЛЮЧА");
	}
	const int32 Left = FMath::CeilToInt32(LaunchLock.Left);
	if (IsShowingError())
	{
		return FText::Format(LOCTEXT("ConsoleWrong", "ГРЕШЕН КОД\nБЛОКИРАН: {0}"), FMath::CeilToInt32(GetErrorTimeLeft()));
	}
	if (IsAccepted())
	{
		return FText::Format(LOCTEXT("ConsoleSwitches", "КОД ПРИЕТ. ОСТАВАТ {0} СЕК.\nСПРЕТЕ РАКЕТИТЕ"), Left);
	}
	return FText::Format(LOCTEXT("ConsoleCode", "ОТКЛЮЧЕН: {0} СЕК.\nКОД ЗА ЦЕРБЕР: {1}"), Left, FText::FromString(GetDigitsText()));
}

void AMissileConsole::UpdateLook()
{
	UpdateDisplay();
	if (const FText Status = GetStatusText(); !Status.EqualTo(StatusScreen->Text))
	{
		StatusScreen->SetText(Status);
	}
	for (int32 Lock = 0; Lock < LockCount; ++Lock)
	{
		KeyParts[Lock]->SetVisibility(Keys[Lock].bIn);
		if (LockLampMaterials.IsValidIndex(Lock) && LockLampMaterials[Lock])
		{
			LockLampMaterials[Lock]->SetVectorParameterValue(TEXT("Color"), IsSolved() || LaunchLock.IsOpen() ? MissileGreen : IsTurned(Lock) ? MissileAmber : MissileRed);
			LockLampMaterials[Lock]->SetScalarParameterValue(TEXT("Glow"), bPower ? 5.f : 0.f);
		}
	}
	for (int32 Shape = 0; Shape < HolderParts.Num(); ++Shape)
	{
		HolderParts[Shape]->SetVisibility(static_cast<int32>(Holder) == Shape + 1);
	}
	for (int32 Missile = 1; Missile <= SwitchLampMaterials.Num(); ++Missile)
	{
		if (UMaterialInstanceDynamic* Glass = SwitchLampMaterials[Missile - 1])
		{
			Glass->SetVectorParameterValue(TEXT("Color"), IsSwitchUp(Missile) ? MissileGreen : MissileRed);
			Glass->SetScalarParameterValue(TEXT("Glow"), bPower ? 5.f : 0.f);
		}
	}
}

void AMissileConsole::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	UpdateKeys(DeltaTime);
	UpdateHolder(DeltaTime);
	UpdateSwitches(DeltaTime);
	UpdateSound(DeltaTime);
	SwitchIdle += DeltaTime;
	if (!IsSolved() && bPower)
	{
		const bool bSwitching = !Order.IsEmpty() || !SwitchQueue.IsEmpty() || SwitchIdle < SwitchPause;
		switch (LaunchLock.Advance(IsTurned(0) && IsTurned(1), bSwitching, DeltaTime))
		{
		case ELaunchEvent::Unlocked:
			UGameplayStatics::PlaySoundAtLocation(this, OpenSound, Display->GetComponentLocation());
			break;
		case ELaunchEvent::Locked:
			ClearEntered();
			UGameplayStatics::PlaySoundAtLocation(this, WrongSound, Display->GetComponentLocation());
			break;
		default:
			break;
		}
	}
	UpdateLook();
}

#undef LOCTEXT_NAMESPACE
