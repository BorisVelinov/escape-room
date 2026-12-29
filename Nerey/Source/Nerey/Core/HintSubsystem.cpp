#include "Core/HintSubsystem.h"

#include "Core/CountdownSubsystem.h"
#include "Core/StorySubsystem.h"
#include "EngineUtils.h"
#include "Inventory/InventoryComponent.h"
#include "Inventory/ItemDefinition.h"
#include "Kismet/GameplayStatics.h"
#include "Player/NereyCharacter.h"
#include "Puzzles/BallastConsole.h"
#include "Puzzles/FusePanel.h"
#include "Puzzles/HelmConsole.h"
#include "Puzzles/MissileConsole.h"
#include "Puzzles/ReactorLock.h"
#include "Puzzles/SteamValves.h"
#include "Puzzles/TapeRecorder.h"
#include "Puzzles/TowerHatch.h"
#include "World/HingedDoor.h"

#define LOCTEXT_NAMESPACE "Nerey"

int32 FHintRule::GetLevel(double SecondsWithoutProgress)
{
	int32 Level = 0;
	while (Level < LevelCount && SecondsWithoutProgress >= Delays[Level])
	{
		++Level;
	}
	return Level;
}

FString FHintRule::SolveSteam(int32 Pressure)
{
	const FSteamRule Rule;
	TArray<TPair<int32, FString>> Queue = { { Pressure, FString() } };
	TSet<int32> Seen = { Pressure };
	for (int32 Index = 0; Index < Queue.Num(); ++Index)
	{
		const TPair<int32, FString> Current = Queue[Index];
		for (const TPair<const TCHAR*, int32>& Valve : { TPair<const TCHAR*, int32>(TEXT("А"), 5), TPair<const TCHAR*, int32>(TEXT("Б"), -3) })
		{
			int32 Next = Current.Key;
			const EValveTurn Turn = Rule.Turn(Next, Valve.Value);
			const FString Path = Current.Value + (Current.Value.IsEmpty() ? TEXT("") : TEXT(", ")) + Valve.Key;
			if (Turn == EValveTurn::Solved)
			{
				return Path;
			}
			if (Turn == EValveTurn::Changed && !Seen.Contains(Next))
			{
				Seen.Add(Next);
				Queue.Add({ Next, Path });
			}
		}
	}
	return FString();
}

double UHintSubsystem::GetWaited() const
{
	return StepStart < 0.0 ? 0.0 : StepStart - GetWorld()->GetSubsystem<UCountdownSubsystem>()->GetRemainingSeconds();
}

int32 UHintSubsystem::GetLevel() const
{
	return FHintRule::GetLevel(GetWaited());
}

void UHintSubsystem::Ask(bool bMore)
{
	// Никога не прескача: решението идва само след леката и ясната.
	const int32 Next = FMath::Min(Shown + 1, GetLevel());
	if (Next > Shown && (bMore || Shown == 0))
	{
		Shown = Next;
		++Used;
	}
}

int32 UHintSubsystem::TakeUsedCount()
{
	const int32 Count = Used;
	Used = 0;
	return Count;
}

FText UHintSubsystem::GetText() const
{
	const int32 Level = GetLevel();
	const FText Wait = Shown < FHintRule::LevelCount
		? FText::FromString(FCountdown::Format(FHintRule::Delays[Shown] - GetWaited())) : FText::GetEmpty();
	if (Shown == 0)
	{
		return FText::Format(LOCTEXT("HintNotYet", "ПОДСКАЗКА СЛЕД {0}"), Wait);
	}
	const FText Hint = GetHint(Shown);
	if (Shown == FHintRule::LevelCount)
	{
		return Hint;
	}
	return Level > Shown ? FText::Format(LOCTEXT("HintMore", "{0}\nH: ОЩЕ"), Hint) : FText::Format(LOCTEXT("HintLater", "{0}\nОЩЕ СЛЕД {1}"), Hint, Wait);
}

bool UHintSubsystem::IsDone(EStep Which) const
{
	const int32 Progress = GetWorld()->GetSubsystem<UStorySubsystem>()->GetProgress();
	switch (Which)
	{
	case EStep::FindFuses:
	{
		const ANereyCharacter* Hero = Cast<ANereyCharacter>(UGameplayStatics::GetPlayerPawn(this, 0));
		if (Progress >= 1 || !Hero)
		{
			return Progress >= 1;
		}
		TSet<int32> Found;
		for (const UItemDefinition* Item : Hero->GetInventory()->GetItems())
		{
			Found.Add(Item->Value);
		}
		for (const AFusePanel* Panel : TActorRange<AFusePanel>(GetWorld()))
		{
			for (const UItemDefinition* Fuse : Panel->GetFuses())
			{
				Found.Add(Fuse ? Fuse->Value : 0);
			}
		}
		return Found.Contains(20) && Found.Contains(35) && Found.Contains(45);
	}
	case EStep::FusePanel: return Progress >= 1;
	case EStep::SafeCode: return Progress >= 2;
	case EStep::AccessCard:
		for (const AHingedDoor* Door : TActorRange<AHingedDoor>(GetWorld()))
		{
			if (Door->GetRequiredItem() && !Door->IsLocked())
			{
				return true;
			}
		}
		return Progress >= 3;
	case EStep::Valves: return Progress >= 3;
	case EStep::Tape:
		for (const ATapeRecorder* Recorder : TActorRange<ATapeRecorder>(GetWorld()))
		{
			if (Recorder->HasTape() && !Recorder->HasSecondTape())
			{
				return true;
			}
		}
		return Progress >= 4;
	case EStep::Morse: return Progress >= 4;
	case EStep::ReactorCard:
	{
		// Нужни са и картата, и втората лента.
		const ANereyCharacter* Hero = Cast<ANereyCharacter>(UGameplayStatics::GetPlayerPawn(this, 0));
		bool bCard = false, bTape = false;
		for (const AReactorLock* Lock : TActorRange<AReactorLock>(GetWorld()))
		{
			bCard = Lock->HasCard() || (Hero && Lock->GetCardItem() && Hero->GetInventory()->Contains(Lock->GetCardItem()));
		}
		for (const ATapeRecorder* Recorder : TActorRange<ATapeRecorder>(GetWorld()))
		{
			bTape = Recorder->HasSecondTape() || (Hero && Recorder->GetSecondItem() && Hero->GetInventory()->Contains(Recorder->GetSecondItem()));
		}
		return Progress >= 5 || (bCard && bTape) || IsDone(EStep::ReactorWord);
	}
	case EStep::ReactorWord:
		for (const AReactorLock* Lock : TActorRange<AReactorLock>(GetWorld()))
		{
			if (Lock->IsSolved())
			{
				return true;
			}
		}
		return Progress >= 5;
	case EStep::HoldReactor: return Progress >= 5;
	case EStep::MissileRoom:
	{
		// Нужен е ключ 2: в ръцете или вече в пулта.
		const ANereyCharacter* Hero = Cast<ANereyCharacter>(UGameplayStatics::GetPlayerPawn(this, 0));
		for (const AMissileConsole* Console : TActorRange<AMissileConsole>(GetWorld()))
		{
			if (Console->HasKey(1) || (Hero && Console->GetKeyItem(1) && Hero->GetInventory()->Contains(Console->GetKeyItem(1))))
			{
				return true;
			}
		}
		return Progress >= 6;
	}
	case EStep::LaunchKeys: return Progress >= 6;
	case EStep::BallastHatch:
	{
		// Долу е или вече е работил с пулта.
		for (const ABallastConsole* Console : TActorRange<ABallastConsole>(GetWorld()))
		{
			const TActorIterator<ANereyCharacter> Hero(GetWorld());
			if (!Console->GetRule().Released.IsEmpty() || (Hero && FMath::Abs(Hero->GetActorLocation().Z - Console->GetActorLocation().Z) < 150.0 && FVector::Dist2D(Hero->GetActorLocation(), Console->GetActorLocation()) < 1150.0))
			{
				return true;
			}
		}
		return Progress >= 7;
	}
	case EStep::ReleaseMissiles: return Progress >= 7;
	case EStep::BridgeHatch:
		// Горе е или подводницата вече е тръгвала.
		for (const AHelmConsole* Helm : TActorRange<AHelmConsole>(GetWorld()))
		{
			const TActorIterator<ANereyCharacter> Hero(GetWorld());
			if (Helm->GetProgressMark() > 0 || (Hero && FMath::Abs(Hero->GetActorLocation().Z - Helm->GetActorLocation().Z) < 150.0 && FVector::Dist2D(Hero->GetActorLocation(), Helm->GetActorLocation()) < 700.0))
			{
				return true;
			}
		}
		return Progress >= 8;
	case EStep::SteerAway: return Progress >= 8;
	case EStep::CapsuleHatch:
		// В кулата е.
		for (const ATowerHatch* Hatch : TActorRange<ATowerHatch>(GetWorld()))
		{
			const TActorIterator<ANereyCharacter> Hero(GetWorld());
			if (Hero && FMath::Abs(Hero->GetActorLocation().Z - Hatch->GetActorLocation().Z) < 90.0 && FVector::Dist2D(Hero->GetActorLocation(), Hatch->GetActorLocation()) < 700.0)
			{
				return true;
			}
		}
		return Progress >= 9;
	default: return false;
	}
}

FText UHintSubsystem::GetHint(int32 Level) const
{
	const auto Pick = [Level](const FText& Light, const FText& Clear, const FText& Solution) { return Level == 1 ? Light : Level == 2 ? Clear : Solution; };
	switch (Step)
	{
	case EStep::FindFuses: return Pick(
		LOCTEXT("Hint1a1", "Таблото е без бушони. Огледай целия отсек."),
		LOCTEXT("Hint1a2", "Бушоните са по пода, на масата, на стената и в металния шкаф."),
		LOCTEXT("Hint1a3", "35 A е в металния шкаф, 20 A на пода до масата, 45 A на пода до вратата."));
	case EStep::FusePanel: return Pick(
		LOCTEXT("Hint1b1", "На таблото пише какъв трябва да е общият товар."),
		LOCTEXT("Hint1b2", "Трите бушона заедно трябва да дават точно 100 A."),
		LOCTEXT("Hint1b3", "Сложи 20, 35 и 45 A. После дръпни главния лост."));
	case EStep::SafeCode: return Pick(
		LOCTEXT("Hint2a1", "Вратата напред иска карта. Потърси в каютата на капитана."),
		LOCTEXT("Hint2a2", "Кодът на сейфа е денят на спускане на вода. Виж табелата в столовата."),
		LOCTEXT("Hint2a3", "Кодът на сейфа е 1409."));
	case EStep::AccessCard: return Pick(
		LOCTEXT("Hint2b1", "В сейфа има нещо за вратата напред."),
		LOCTEXT("Hint2b2", "Картата за достъп от сейфа отключва вратата в края на коридора."),
		LOCTEXT("Hint2b3", "Вземи картата от сейфа и отвори с нея вратата „Коридор с пара“."));
	case EStep::Valves:
	{
		// Решението е от сегашното налягане, а не от началото.
		int32 Pressure = FSteamRule().Start;
		for (const ASteamValves* Valves : TActorRange<ASteamValves>(GetWorld()))
		{
			Pressure = Valves->GetPressure();
		}
		return Pick(
			LOCTEXT("Hint3a1", "На манометъра пише при какво налягане тръбата е спокойна."),
			LOCTEXT("Hint3a2", "Трябва точно 6. Вентил А вдига с 5, вентил Б сваля с 3."),
			FText::Format(LOCTEXT("Hint3a3", "Завърти вентилите поред: {0}."), FText::FromString(FHintRule::SolveSteam(Pressure))));
	}
	case EStep::Tape: return Pick(
		LOCTEXT("Hint4a1", "Капитанът е оставил запис в радиорубката."),
		LOCTEXT("Hint4a2", "Лентата е в чекмедже на бюрото, до магнетофона."),
		LOCTEXT("Hint4a3", "Лентата е в средното чекмедже. Сложи я в магнетофона и натисни пуск."));
	case EStep::Morse: return Pick(
		LOCTEXT("Hint4b1", "След гласа има код. Филтърът чисти шума, а лампичката мига с кода."),
		LOCTEXT("Hint4b2", "Филтърът е ясен на 4. Сравни знаците с таблицата на стената: три цифри."),
		LOCTEXT("Hint4b3", "Кодът за терминала на ЦЕРБЕР е 725."));
	case EStep::ReactorCard: return Pick(
		LOCTEXT("Hint5a1", "Следващият е реакторът, зад ракетния отсек. Вратата му иска карта и дума."),
		LOCTEXT("Hint5a2", "И двете са в радиорубката: карта и втора лента на капитана."),
		LOCTEXT("Hint5a3", "Картата е в горното чекмедже на бюрото, а лентата в долното."));
	case EStep::ReactorWord: return Pick(
		LOCTEXT("Hint5c1", "Капитанът изрежда цифри. Виж копчетата на стария телефон от бюрото."),
		LOCTEXT("Hint5c2", "Колко пъти се повтаря цифрата, толкова пъти се натиска: 22 е B."),
		LOCTEXT("Hint5c3", "Думата е MORE. До вратата на реактора опри картата и я набери."));
	case EStep::HoldReactor: return Pick(
		LOCTEXT("Hint5b1", "Първо нагласи мощността и температурата, после налягането."),
		LOCTEXT("Hint5b2", "Пръти на 4, охлаждане на 4."),
		LOCTEXT("Hint5b3", "А на 4, Б на 4, В на 3, а след отказа на клапана В на 5."));
	case EStep::MissileRoom: return Pick(
		LOCTEXT("Hint6a1", "Токът се върна и в ракетния отсек. Пултът иска два ключа."),
		LOCTEXT("Hint6a2", "Помощник-капитанът е в дъното на отсека. Виж какво държи."),
		LOCTEXT("Hint6a3", "Вземи от него ключа „ШКАФ 4“. Ключ 2 е в шкаф 4, в другия край."));
	case EStep::LaunchKeys: return Pick(
		LOCTEXT("Hint6b1", "Някой трябва да държи втория ключ. Или нещо."),
		LOCTEXT("Hint6b2", "Пружината от койката."),
		LOCTEXT("Hint6b3", "Пружината на ключ 1, после дръж ключ 2. Код 725. Превключватели: 2, 4, 1, 3."));
	case EStep::BallastHatch: return Pick(
		LOCTEXT("Hint6c1", "Изстрелването е спряно. Пътят е надолу."),
		LOCTEXT("Hint6c2", "Люкът към баластната палуба е зад решетката, до пулта."),
		LOCTEXT("Hint6c3", "Мини покрай ключ 1 и слез през отворения люк в пода."));
	case EStep::ReleaseMissiles:
	{
		// Решението е за останалите ракети, а не от началото.
		FBallastRule Rule;
		for (const ABallastConsole* Console : TActorRange<ABallastConsole>(GetWorld()))
		{
			Rule = Console->GetRule();
		}
		return Pick(
			LOCTEXT("Hint7a1", "Всяка ракета вдига своя ъгъл."),
			LOCTEXT("Hint7a2", "След 1 пусни 4, след 2 пусни 3."),
			Rule.Released.Num() == FBallastRule::MissileCount ? LOCTEXT("Hint7a4", "Всички ракети са навън. Изравни наклона с помпите.")
				: FText::Format(LOCTEXT("Hint7a3", "Пусни поред {0}. Изравнявай с помпите след всяка."), FText::FromString(FBallastRule::ToText(Rule.GetBestOrder()))));
	}
	case EStep::BridgeHatch: return Pick(
		LOCTEXT("Hint7b1", "Ракетите са на дъното. „Нерей“ трябва да се отдалечи от тях."),
		LOCTEXT("Hint7b2", "Мостикът вече е отключен. Влиза се през тамбура."),
		LOCTEXT("Hint7b3", "По обходния проход до тамбура, после по стълбата през люка на тавана."));
	case EStep::SteerAway: return Pick(
		LOCTEXT("Hint8a1", "На среден ход сонарът е ясен."),
		LOCTEXT("Hint8a2", "На разклонението десният канал е отворен."),
		LOCTEXT("Hint8a3", "Жълтата линия на сонара показва пътя. Над 3 км заключи курса."));
	case EStep::CapsuleHatch: return Pick(
		LOCTEXT("Hint8b1", "Курсът е заключен. Остава капсулата."),
		LOCTEXT("Hint8b2", "На тавана на мостика има люк. Вече е отключен."),
		LOCTEXT("Hint8b3", "Качи се по стълбата в задния край на мостика."));
	default: return Pick(
		LOCTEXT("Hint9a1", "Двата листа са част от един план."),
		LOCTEXT("Hint9a2", "Завърти втория лист, докато линиите се свържат."),
		LOCTEXT("Hint9a3", "Люк 4, после 1."));
	}
}

void UHintSubsystem::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	const UCountdownSubsystem* Countdown = GetWorld()->GetSubsystem<UCountdownSubsystem>();
	if (!Countdown->IsRunning())
	{
		return;
	}
	const EStep Before = Step;
	// Всяка освободена ракета е напредък и в рамките на същата стъпка.
	int32 Gone = 0;
	for (const ABallastConsole* Console : TActorRange<ABallastConsole>(GetWorld()))
	{
		Gone = Console->GetRule().Released.Num();
	}
	int32 Marks = 0;
	for (const AHelmConsole* Helm : TActorRange<AHelmConsole>(GetWorld()))
	{
		Marks = Helm->GetProgressMark();
	}
	const bool bMoved = Gone != Released || Marks != Sailed;
	Released = Gone;
	Sailed = Marks;
	while (Step != EStep::Evacuate && IsDone(Step))
	{
		Step = static_cast<EStep>(static_cast<uint8>(Step) + 1);
	}
	if (Step != Before || bMoved || StepStart < 0.0)
	{
		StepStart = Countdown->GetRemainingSeconds();
		Shown = 0;
		bAnnounced = false;
	}
	if (!bAnnounced && GetLevel() > 0)
	{
		// Казва се веднъж на стъпка. Останалото е по желание.
		if (ANereyCharacter* Hero = Cast<ANereyCharacter>(UGameplayStatics::GetPlayerPawn(this, 0)); Hero && Hero->GetHint().IsEmpty())
		{
			bAnnounced = true;
			Hero->ShowHint(LOCTEXT("HintReady", "H: подсказка от часовника"), 6.f);
		}
	}
}

TStatId UHintSubsystem::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UHintSubsystem, STATGROUP_Tickables);
}

bool UHintSubsystem::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

#undef LOCTEXT_NAMESPACE
