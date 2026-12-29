#include "Puzzles/PlanTable.h"

#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Inventory/InventoryComponent.h"
#include "Inventory/ItemDefinition.h"
#include "Kismet/GameplayStatics.h"
#include "Player/NereyCharacter.h"
#include "Puzzles/ShapeParts.h"
#include "UI/LabelComponent.h"

#define LOCTEXT_NAMESPACE "Nerey"

namespace
{
	/** Страната на листа и къде е нулата на модела му: ръката го държи за долния ръб (Tools/models/tower.py). */
	constexpr double SheetSide = 22.0;
	constexpr double SheetGrip = 8.0;
	/** На таблото листата са по-едри, за да се четат линиите. */
	constexpr double SheetScale = 1.9;
	constexpr double BoardSide = 48.0;
	constexpr float TurnSpeed = 260.f;
}

APlanTable::APlanTable()
{
	PrimaryActorTick.bCanEverTick = true;
	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));
	Board = ShapeParts::Make(*this, TEXT("Board"), RootComponent, FVector(2.0, 0.0, 0.0), FVector(4.0, BoardSide + 6.0, BoardSide + 6.0));
	Light = ShapeParts::Make(*this, TEXT("Light"), RootComponent, FVector(4.2, 0.0, 0.0), FVector(0.4, BoardSide, BoardSide));
	Light->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Light->SetCastShadow(false);

	SheetPivot = CreateDefaultSubobject<USceneComponent>(TEXT("SheetPivot"));
	SheetPivot->SetupAttachment(RootComponent);
	SheetPivot->SetRelativeLocation(FVector(5.8, 0.0, 0.0));
	for (int32 Index = 0; Index < 2; ++Index)
	{
		UStaticMeshComponent* Sheet = ShapeParts::Make(*this, Index ? TEXT("Sheet2") : TEXT("Sheet1"), Index ? SheetPivot.Get() : RootComponent.Get(),
			FVector(Index ? 0.0 : 5.0, 0.0, -SheetGrip * SheetScale), FVector(0.1, SheetSide * SheetScale, SheetSide * SheetScale));
		Sheet->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Sheet->SetCastShadow(false);
		Sheet->SetVisibility(false);
		Sheets.Add(Sheet);
	}

	// За гледащия +Y е наляво.
	TurnButton = ShapeParts::Make(*this, TEXT("TurnButton"), RootComponent, FVector(3.0, 13.0, -34.0), FVector(6.0, 9.0, 7.0));
	FlipButton = ShapeParts::Make(*this, TEXT("FlipButton"), RootComponent, FVector(3.0, -13.0, -34.0), FVector(6.0, 9.0, 7.0));
	const auto MakePlate = [this](const FVector& Place, const FVector2D& Size, float Font, const FText& Text)
	{
		ULabelComponent* Plate = CreateDefaultSubobject<ULabelComponent>(*FString::Printf(TEXT("Plate%d"), Plates.Num()));
		Plate->SetupAttachment(RootComponent);
		Plate->SetRelativeLocation(Place);
		Plate->Setup(Size, Font);
		Plate->Text = Text;
		Plates.Add(Plate);
	};
	MakePlate(FVector(0.8, 0.0, 33.0), FVector2D(48.0, 6.0), 36.f, LOCTEXT("PlateEvac", "ПЛАН ЗА ЕВАКУАЦИЯ"));
	MakePlate(FVector(0.8, 13.0, -42.0), FVector2D(24.0, 5.0), 30.f, LOCTEXT("PlateTurn", "ЗАВЪРТИ 90°"));
	MakePlate(FVector(0.8, -13.0, -42.0), FVector2D(24.0, 5.0), 30.f, LOCTEXT("PlateFlip", "ОБЪРНИ"));

	Glow = ShapeParts::MakeGlow(*this, TEXT("Glow"), RootComponent, FVector(22.0, 0.0, 0.0), 0.5f, 190.f);
	Glow->SetVisibility(true);
	Glow->SetLightColor(FLinearColor(0.85f, 0.95f, 1.f));
	Glow->SetSourceRadius(18.f);
	Glow->SetSpecularScale(0.1f);
}

void APlanTable::BeginPlay()
{
	Super::BeginPlay();
	Turn = FEvacPlan::GetFirstTurn();
	ShownPose = GetPose();
	UpdateLook(0.f);
}

UPrimitiveComponent* APlanTable::GetBoardPart() const { return Board; }

FText APlanTable::GetInteractionPrompt(const ANereyCharacter& Player, const UPrimitiveComponent* Part) const
{
	if (Part == Board)
	{
		const bool bCanPut = (!bSheets[0] && Player.GetInventory()->Contains(FirstItem)) || (!bSheets[1] && Player.GetInventory()->Contains(SecondItem));
		return bCanPut ? LOCTEXT("PutSheet", "Сложи листа") : HasBoth() ? FText::GetEmpty()
			: bSheets[0] ? LOCTEXT("NeedSecond", "Липсва втори лист") : bSheets[1] ? LOCTEXT("NeedFirst", "Липсва първият лист") : LOCTEXT("NeedSheets", "Място за два прозрачни листа");
	}
	if (!HasBoth() || bMatched)
	{
		return FText::GetEmpty();
	}
	return Part == TurnButton ? LOCTEXT("TurnSheet", "Завърти втория лист") : Part == FlipButton ? LOCTEXT("FlipSheet", "Обърни втория лист") : FText::GetEmpty();
}

void APlanTable::Interact(ANereyCharacter& Player, UPrimitiveComponent* Part)
{
	const auto Click = [this] { UGameplayStatics::PlaySoundAtLocation(this, SheetSound, GetActorLocation()); };
	if (Part == Board)
	{
		for (int32 Index = 0; Index < 2; ++Index)
		{
			if (UItemDefinition* Item = GetSheetItem(Index); Item && !bSheets[Index] && Player.GetInventory()->Remove(Item))
			{
				bSheets[Index] = true;
				Sheets[Index]->SetVisibility(true);
				Click();
			}
		}
		return;
	}
	if (Part == TurnButton ? TurnSheet() : Part == FlipButton && FlipSheet())
	{
		Click();
		CheckMatch(&Player);
	}
}

bool APlanTable::TurnSheet()
{
	if (!HasBoth() || bMatched)
	{
		return false;
	}
	Turn.Quarters = (Turn.Quarters + 1) % 4;
	CheckMatch(nullptr);
	return true;
}

bool APlanTable::FlipSheet()
{
	if (!HasBoth() || bMatched)
	{
		return false;
	}
	// Обръща се както го вижда играчът: ляво и дясно си сменят местата, както и да е завъртян.
	Turn.bFlipped = !Turn.bFlipped;
	Turn.Quarters = (4 - Turn.Quarters) % 4;
	CheckMatch(nullptr);
	return true;
}

void APlanTable::CheckMatch(ANereyCharacter* Player)
{
	if (!bMatched && HasBoth() && FEvacPlan::IsMatch(Turn))
	{
		bMatched = true;
		UGameplayStatics::PlaySoundAtLocation(this, MatchSound, GetActorLocation());
	}
	if (bMatched && Player)
	{
		Player->ShowNote(FText::Format(LOCTEXT("PlanMatched", "Линиите се свързаха: ЛЮК {0}"), FEvacPlan::RightHatch), 6.f);
	}
}

FQuat APlanTable::GetPose() const
{
	// Първо се обръща около отвесната ос, после се върти по часовника за гледащия.
	return FQuat(FVector::ForwardVector, FMath::DegreesToRadians(90.0 * Turn.Quarters)) * FQuat(FVector::UpVector, Turn.bFlipped ? UE_DOUBLE_PI : 0.0);
}

void APlanTable::UpdateLook(float DeltaTime)
{
	ShownPose = FMath::QInterpConstantTo(ShownPose, GetPose(), DeltaTime, FMath::DegreesToRadians(TurnSpeed));
	SheetPivot->SetRelativeRotation(ShownPose);
	Glow->SetIntensity(FMath::FInterpTo(Glow->Intensity, bMatched ? 1.f : 0.5f, DeltaTime, 4.f));
	Glow->SetLightColor(bMatched ? FLinearColor(0.55f, 1.f, 0.65f) : FLinearColor(0.85f, 0.95f, 1.f));
}

void APlanTable::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	UpdateLook(DeltaTime);
}

#undef LOCTEXT_NAMESPACE
