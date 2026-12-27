#include "Puzzles/MissileConsole.h"

#include "Components/BoxComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Core/StorySubsystem.h"
#include "Engine/World.h"
#include "Inventory/InventoryComponent.h"
#include "Inventory/ItemDefinition.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Player/NereyCharacter.h"
#include "Player/WristWatchComponent.h"
#include "Puzzles/ShapeParts.h"
#include "UI/LabelComponent.h"

#define LOCTEXT_NAMESPACE "Nerey"

namespace
{
	constexpr double ConsoleTop = 84.0;
	/** Ключалките са на 4 метра една от друга. Лявата за гледащия е към +Y. */
	constexpr double LockY[] = { 200.0, -200.0 };
	constexpr double LockX = 40.0;
	constexpr double LockZ = ConsoleTop + 14.0;
	/** Превключвателите са вдясно от клавиатурата. */
	constexpr double SwitchY[] = { -52.0, -74.0, -96.0, -118.0 };

	constexpr float KeyTurnTime = 0.45f;
	/** Дръжката на ключа е отвесна, а завъртян е напречно. */
	constexpr double KeyTurnAngle = 90.0;
	/** Колкото стига ръката: от едната ключалка другата не може да се държи. */
	constexpr double KeyReach = 190.0;
	/** Колко държат грешните предмети, след като ключът се завърти. */
	constexpr float StrapTime = 1.6f;
	constexpr float ScrewdriverTime = 0.9f;
	/** След грешен ред времето тръгва пак чак след толкова секунди. */
	constexpr float SwitchPause = 5.f;

	const FLinearColor MissileRed(1.f, 0.03f, 0.016f);
	const FLinearColor MissileAmber(1.f, 0.45f, 0.06f);
	const FLinearColor MissileGreen(0.1f, 1.f, 0.25f);

	/** Къде е предметът, докато държи ключ 1: каиш, отвертка, пружина. */
	const FVector HolderPlaces[] = { FVector(LockX + 4.0, 211.0, LockZ), FVector(LockX + 5.0, 205.0, LockZ - 2.0), FVector(LockX + 4.0, 214.0, LockZ) };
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

	// Гледа по +X, нулата е на пода, в средата на стената зад пулта. С прости форми: моделите са за етап Б.
	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));
	Body = ShapeParts::Make(*this, TEXT("Body"), RootComponent, FVector(31.0, 0.0, ConsoleTop / 2.0), FVector(62.0, 440.0, ConsoleTop));
	Body->SetCollisionResponseToChannel(ECC_Pawn, ECR_Block);
	Back = ShapeParts::Make(*this, TEXT("Back"), RootComponent, FVector(12.0, 0.0, ConsoleTop + 45.0), FVector(24.0, 330.0, 90.0));

	const auto MakePart = [this](const FString& Name, const FVector& Center, const FVector& Size, ShapeParts::EShape Shape = ShapeParts::EShape::Cube, const FRotator& Turn = FRotator::ZeroRotator)
	{
		UStaticMeshComponent* Part = ShapeParts::Make(*this, *Name, RootComponent, Center, Size, Shape, Turn);
		Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		return Part;
	};
	const auto MakePlate = [this](const FName Name, const FVector& Place, const FVector2D& Size, float Font, const FText& Text)
	{
		ULabelComponent* Plate = CreateDefaultSubobject<ULabelComponent>(Name);
		Plate->SetupAttachment(RootComponent);
		Plate->SetRelativeLocation(Place);
		Plate->Setup(Size, Font);
		Plate->Text = Text;
		Plates.Add(Plate);
	};

	// Клавиатурата е обща със сейфа и терминала.
	BuildPad(RootComponent, { FVector(24.6, 5.0, 160.0), FVector2D(66.0, 24.0), 34.f, FVector(24.9, 14.0, 138.0), FVector(25.0, -20.0, 118.0) });
	LampLight->SetIntensity(0.2f);
	StatusScreen = CreateDefaultSubobject<ULabelComponent>(TEXT("StatusScreen"));
	StatusScreen->SetupAttachment(RootComponent);
	StatusScreen->SetRelativeLocation(FVector(24.6, 88.0, 138.0));
	StatusScreen->Setup(FVector2D(88.0, 62.0), 64.f);
	for (ULabelComponent* Screen : { Display.Get(), StatusScreen.Get() })
	{
		Screen->TextColor = FLinearColor(1.f, 0.55f, 0.12f);
		Screen->BackColor = FLinearColor(0.01f, 0.01f, 0.01f);
	}

	for (int32 Lock = 0; Lock < LockCount; ++Lock)
	{
		const double Y = LockY[Lock];
		LockBoxes.Add(MakePart(FString::Printf(TEXT("LockBox%d"), Lock), FVector(LockX - 8.0, Y, LockZ), FVector(12.0, 26.0, 28.0)));
		KeyParts.Add(MakePart(FString::Printf(TEXT("Key%d"), Lock), FVector(LockX + 3.0, Y, LockZ), FVector(9.0, 1.6, 9.0)));
		KeyParts[Lock]->SetVisibility(false);
		LockLamps.Add(MakePart(FString::Printf(TEXT("LockLamp%d"), Lock), FVector(LockX - 2.0, Y - 9.0, LockZ + 10.0), FVector(2.4, 3.0, 3.0), ShapeParts::EShape::Sphere));

		UBoxComponent* Grip = CreateDefaultSubobject<UBoxComponent>(*FString::Printf(TEXT("LockGrip%d"), Lock));
		Grip->SetupAttachment(RootComponent);
		Grip->SetRelativeLocation(FVector(LockX, Y, LockZ));
		Grip->SetBoxExtent(FVector(9.0, 13.0, 14.0));
		Grip->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
		Grip->SetCollisionResponseToAllChannels(ECR_Ignore);
		Grip->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
		LockGrips.Add(Grip);

		// Табелата е на стената над ключалката, на височината на очите.
		MakePlate(*FString::Printf(TEXT("LockNumber%d"), Lock), FVector(LockX - 1.8, Y + 7.0, LockZ + 10.0), FVector2D(8.0, 6.0), 40.f, FText::AsNumber(Lock + 1));
		MakePlate(*FString::Printf(TEXT("LockPlate%d"), Lock), FVector(1.5, Lock == 0 ? 194.0 : -194.0, 148.0), FVector2D(50.0, 30.0), 38.f,
			LOCTEXT("TwoKeysPlate", "ДВАТА КЛЮЧА СЕ ДЪРЖАТ\nЗАВЪРТЕНИ\nЕДНОВРЕМЕННО"));
	}

	// Парапетът е на края на пулта, до ключ 1.
	Rail.Add(MakePart(TEXT("RailBar"), FVector(LockX + 4.0, 228.0, ConsoleTop + 22.0), FVector(3.0, 3.0, 44.0), ShapeParts::EShape::Cylinder));
	Rail.Add(MakePart(TEXT("RailFoot"), FVector(LockX + 4.0, 224.0, ConsoleTop - 3.0), FVector(5.0, 14.0, 5.0)));

	// Каишът е пристегнат, отвертката е подпряна, пружината е опъната между ключа и парапета.
	HolderParts.Add(MakePart(TEXT("HolderStrap"), HolderPlaces[0], FVector(4.0, 30.0, 0.8)));
	HolderParts.Add(MakePart(TEXT("HolderScrewdriver"), HolderPlaces[1], FVector(2.0, 2.0, 24.0), ShapeParts::EShape::Cylinder, FRotator(0.0, 0.0, 35.0)));
	HolderParts.Add(MakePart(TEXT("HolderSpring"), HolderPlaces[2], FVector(3.0, 3.0, 24.0), ShapeParts::EShape::Cylinder, FRotator(0.0, 0.0, 90.0)));
	for (UStaticMeshComponent* Part : HolderParts)
	{
		Part->SetVisibility(false);
	}

	for (int32 Missile = 1; Missile <= FLaunchRule::MissileCount; ++Missile)
	{
		const double Y = SwitchY[Missile - 1];
		Switches.Add(ShapeParts::Make(*this, *FString::Printf(TEXT("Switch%d"), Missile), RootComponent, FVector(29.0, Y, 122.0), FVector(10.0, 9.0, 13.0)));
		MakePlate(*FString::Printf(TEXT("SwitchPlate%d"), Missile), FVector(24.6, Y, 143.0), FVector2D(18.0, 10.0), 34.f, FText::Format(LOCTEXT("SwitchName", "РАКЕТА\n{0}"), Missile));
	}
	MakePlate(TEXT("OrderPlate"), FVector(24.6, -85.0, 162.0), FVector2D(84.0, 12.0), 44.f, LOCTEXT("OrderPlate", "СПИРАНЕ: В ОБРАТЕН РЕД"));
}

void AMissileConsole::BeginPlay()
{
	Super::BeginPlay();
	for (UStaticMeshComponent* Part : LockLamps)
	{
		LockLampMaterials.Add(Part->CreateDynamicMaterialInstance(0));
	}
	if (UStorySubsystem* Story = GetWorld()->GetSubsystem<UStorySubsystem>())
	{
		Story->OnProgress.AddUObject(this, &AMissileConsole::HandleProgress);
		HandleProgress(Story->GetProgress());
	}
	UpdateLook();
}

void AMissileConsole::HandleProgress(int32 Progress)
{
	bPower |= Progress >= PoweredAfterPuzzle;
	UpdateLook();
}

ANereyCharacter* AMissileConsole::GetHero() const
{
	return Operator.IsValid() ? Operator.Get() : Cast<ANereyCharacter>(UGameplayStatics::GetPlayerPawn(this, 0));
}

UPrimitiveComponent* AMissileConsole::GetLockPart(int32 Lock) const { return LockGrips[Lock]; }
UPrimitiveComponent* AMissileConsole::GetSwitchPart(int32 Missile) const { return Switches[Missile - 1]; }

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
			return LOCTEXT("SpringHolds", "Пружината държи ключа");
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
	if (const int32 Switch = Switches.IndexOfByKey(Part); Switch != INDEX_NONE)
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
				UGameplayStatics::PlaySoundAtLocation(this, KeyInSound, KeyParts[Lock]->GetComponentLocation());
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
		Player.HoldUse();
		return;
	}
	if (const int32 Switch = Switches.IndexOfByKey(Part); Switch != INDEX_NONE)
	{
		FlipSwitch(Switch + 1);
		return;
	}
	Super::Interact(Player, Part);
}

void AMissileConsole::StartHolder(ANereyCharacter& Player, UItemDefinition& Item, EKeyHolder Kind)
{
	Holder = Kind;
	HolderItem = &Item;
	HolderTime = 0.f;
	HandLock = INDEX_NONE;
	Player.GetInventory()->Remove(&Item);
	UGameplayStatics::PlaySoundAtLocation(this, Kind == EKeyHolder::Spring ? SpringSound : KeyInSound, KeyParts[0]->GetComponentLocation());
	UpdateLook();
}

void AMissileConsole::UpdateHolder(float DeltaTime)
{
	if (Holder == EKeyHolder::None || Holder == EKeyHolder::Spring || Keys[0].Turn < 1.f)
	{
		return;
	}
	HolderTime += DeltaTime;
	const bool bStrap = Holder == EKeyHolder::Strap;
	const float Duration = bStrap ? StrapTime : ScrewdriverTime;
	// Вижда се как предметът поддава, преди да пусне.
	const float Slip = FMath::Square(HolderTime / Duration);
	const int32 Shape = static_cast<int32>(Holder) - 1;
	HolderParts[Shape]->SetRelativeLocation(HolderPlaces[Shape] + (bStrap ? FVector(5.0, 0.0, -3.0) : FVector(9.0, 0.0, -10.0)) * Slip);
	if (HolderTime < Duration)
	{
		return;
	}
	HolderParts[Shape]->SetRelativeLocation(HolderPlaces[Shape]);
	Holder = EKeyHolder::None;
	UGameplayStatics::PlaySoundAtLocation(this, DropSound, KeyParts[0]->GetComponentLocation());
	if (ANereyCharacter* Hero = GetHero())
	{
		Hero->GetInventory()->Add(HolderItem);
		Hero->ShowNote(bStrap ? LOCTEXT("StrapSlips", "Каишът се изплъзна.") : LOCTEXT("ScrewdriverFalls", "Отвертката падна."), 3.f);
	}
	HolderItem = nullptr;
	UpdateLook();
}

void AMissileConsole::UpdateKeys(float DeltaTime)
{
	if (HandLock != INDEX_NONE)
	{
		const bool bNear = Operator.IsValid() && FVector::Dist(Operator->GetPawnViewLocation(), LockGrips[HandLock]->GetComponentLocation()) <= KeyReach;
		if (!bNear || !Operator->IsUseHeld())
		{
			HandLock = INDEX_NONE;
		}
	}
	for (int32 Lock = 0; Lock < LockCount; ++Lock)
	{
		FKeyState& Key = Keys[Lock];
		const bool bWanted = Key.bIn && (Lock == HandLock || (Lock == 0 && Holder != EKeyHolder::None));
		if (bWanted != Key.bWanted)
		{
			Key.bWanted = bWanted;
			UGameplayStatics::PlaySoundAtLocation(this, KeyTurnSound, KeyParts[Lock]->GetComponentLocation(), bWanted ? 1.f : 0.7f, bWanted ? 1.f : 1.15f);
		}
		Key.Turn = FMath::FInterpConstantTo(Key.Turn, bWanted ? 1.f : 0.f, DeltaTime, 1.f / KeyTurnTime);
		KeyParts[Lock]->SetRelativeRotation(FRotator(0.0, 0.0, KeyTurnAngle * Key.Turn));
	}
}

bool AMissileConsole::FlipSwitch(int32 Missile)
{
	if (IsSolved() || !bPower || !LaunchLock.IsOpen() || !IsAccepted() || Missile < 1 || Missile > FLaunchRule::MissileCount)
	{
		return false;
	}
	SwitchIdle = 0.f;
	UGameplayStatics::PlaySoundAtLocation(this, SwitchSound, Switches[Missile - 1]->GetComponentLocation());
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
		Hero->GetWatch()->ShowMessage(LOCTEXT("LaunchCancelledWatch", "ИЗСТРЕЛВАНЕ: ОТМЕНЕНО\nСАМОУНИЩОЖЕНИЕ: АКТИВНО\nРАКЕТИТЕ СА НА БОРДА"));
	}
	ReportResult(EPuzzleResult::Solved);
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
	Order.Reset();
	for (int32 Index = FLaunchRule::MissileCount - 1; Index >= 0; --Index)
	{
		Order.Add(FLaunchRule::LaunchOrder[Index]);
	}
	if (ANereyCharacter* Hero = GetHero())
	{
		Hero->GetWatch()->RememberCode(FString());
		Hero->GetWatch()->SetMessage(LOCTEXT("LaunchCancelledWatch", "ИЗСТРЕЛВАНЕ: ОТМЕНЕНО\nСАМОУНИЩОЖЕНИЕ: АКТИВНО\nРАКЕТИТЕ СА НА БОРДА"));
	}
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
		return LOCTEXT("LaunchCancelled", "ИЗСТРЕЛВАНЕ: ОТМЕНЕНО\nСАМОУНИЩОЖЕНИЕ: АКТИВНО\nРАКЕТИТЕ СА НА БОРДА");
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
	for (int32 Missile = 1; Missile <= Switches.Num(); ++Missile)
	{
		Switches[Missile - 1]->SetRelativeRotation(FRotator(IsSwitchUp(Missile) ? 35.0 : -35.0, 0.0, 0.0));
	}
}

void AMissileConsole::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	UpdateKeys(DeltaTime);
	UpdateHolder(DeltaTime);
	SwitchIdle += DeltaTime;
	if (!IsSolved() && bPower)
	{
		const bool bSwitching = !Order.IsEmpty() || SwitchIdle < SwitchPause;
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
