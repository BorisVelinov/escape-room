#include "Puzzles/FusePanel.h"

#include "Components/PointLightComponent.h"
#include "Core/NereySave.h"
#include "Core/NereyUserSettings.h"
#include "Components/StaticMeshComponent.h"
#include "Effects/SparkComponent.h"
#include "Engine/StaticMesh.h"
#include "Inventory/InventoryComponent.h"
#include "Inventory/ItemDefinition.h"
#include "Kismet/GameplayStatics.h"
#include "Player/NereyCharacter.h"
#include "UI/LabelComponent.h"
#include "UObject/ConstructorHelpers.h"

#define LOCTEXT_NAMESPACE "Nerey"

namespace
{
	constexpr float LeverDownTime = 0.35f;
	constexpr float LeverHoldTime = 0.5f;
	constexpr float LeverUpTime = 0.6f;
	constexpr float LeverUpAngle = 55.f;
	constexpr float LeverDownAngle = -55.f;
	constexpr float SparkDuration = 0.7f;
	constexpr float SparkIntensity = 9.f;
}

EPuzzleResult FFuseRule::Evaluate(TConstArrayView<int32> Fuses, int32 SlotCount, int32 RequiredLoad)
{
	int32 Sum = 0;
	for (const int32 Fuse : Fuses)
	{
		Sum += Fuse;
	}
	if (Sum > RequiredLoad)
	{
		return EPuzzleResult::TooHigh;
	}
	return Sum == RequiredLoad && Fuses.Num() == SlotCount ? EPuzzleResult::Solved : EPuzzleResult::TooLow;
}

AFusePanel::AFusePanel()
{
	PrimaryActorTick.bCanEverTick = true;
	PuzzleNumber = 1;
	Fuses.SetNum(SlotCount);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeFinder(TEXT("/Engine/BasicShapes/Cube.Cube"));

	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));

	// Таблото гледа по +X, а нулата е средата на гърба му. Кубът е 100 см.
	const auto MakeBox = [this](FName Name, USceneComponent* Parent, const FVector& Center, const FVector& Size)
	{
		UStaticMeshComponent* Box = CreateDefaultSubobject<UStaticMeshComponent>(Name);
		Box->SetupAttachment(Parent);
		Box->SetStaticMesh(CubeFinder.Object);
		Box->SetRelativeLocation(Center);
		Box->SetRelativeScale3D(Size / 100.0);
		Box->SetMobility(EComponentMobility::Movable);
		return Box;
	};

	Cabinet = MakeBox(TEXT("Cabinet"), RootComponent, FVector(7.0, 0.0, 0.0), FVector(14.0, 90.0, 80.0));

	for (int32 Slot = 0; Slot < SlotCount; ++Slot)
	{
		// Гледано отпред, първото гнездо е вляво.
		const FVector Center(15.0, 32.0 - Slot * 18.0, -4.0);
		Sockets.Add(MakeBox(*FString::Printf(TEXT("Socket%d"), Slot), RootComponent, Center, FVector(2.0, 13.0, 24.0)));

		UStaticMeshComponent* FuseMesh = MakeBox(*FString::Printf(TEXT("Fuse%d"), Slot), RootComponent, Center + FVector(3.0, 0.0, 0.0), FVector(4.0, 6.0, 12.0));
		FuseMesh->SetVisibility(false);
		FuseMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		FuseMeshes.Add(FuseMesh);

		ULabelComponent* FuseLabel = CreateDefaultSubobject<ULabelComponent>(*FString::Printf(TEXT("FuseLabel%d"), Slot));
		FuseLabel->SetupAttachment(RootComponent);
		FuseLabel->Setup(FVector2D(5.0, 4.0), 30.f);
		FuseLabel->SetVisibility(false);
		FuseLabels.Add(FuseLabel);
	}

	LoadSign = CreateDefaultSubobject<ULabelComponent>(TEXT("LoadSign"));
	LoadSign->SetupAttachment(RootComponent);
	LoadSign->SetRelativeLocation(FVector(14.2, 0.0, 27.0));
	LoadSign->Setup(FVector2D(76.0, 13.0), 68.f);
	LoadSign->Text = FText::Format(LOCTEXT("LoadSign", "ОБЩ ТОВАР: ТОЧНО {0} A"), RequiredLoad);

	LeverSign = CreateDefaultSubobject<ULabelComponent>(TEXT("LeverSign"));
	LeverSign->SetupAttachment(RootComponent);
	LeverSign->SetRelativeLocation(FVector(14.2, -30.0, -32.0));
	LeverSign->Setup(FVector2D(22.0, 5.0), 26.f);
	LeverSign->Text = LOCTEXT("LeverSign", "ГЛАВЕН ЛОСТ");

	LeverPivot = CreateDefaultSubobject<USceneComponent>(TEXT("LeverPivot"));
	LeverPivot->SetupAttachment(RootComponent);
	LeverPivot->SetRelativeLocation(FVector(15.0, -30.0, -4.0));
	LeverPivot->SetRelativeRotation(FRotator(LeverUpAngle, 0.0, 0.0));
	Lever = MakeBox(TEXT("Lever"), LeverPivot, FVector(10.0, 0.0, 0.0), FVector(20.0, 5.0, 4.0));

	Sparks = CreateDefaultSubobject<USparkComponent>(TEXT("Sparks"));
	Sparks->SetupAttachment(RootComponent);
	Sparks->SetRelativeLocation(FVector(18.0, -18.0, -4.0));

	SparkLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("SparkLight"));
	SparkLight->SetupAttachment(RootComponent);
	SparkLight->SetRelativeLocation(FVector(35.0, -18.0, -4.0));
	SparkLight->SetIntensityUnits(ELightUnits::Candelas);
	SparkLight->SetIntensity(SparkIntensity);
	SparkLight->SetLightColor(FLinearColor(0.55f, 0.75f, 1.f));
	SparkLight->SetVisibility(false);
}

void AFusePanel::BeginPlay()
{
	Super::BeginPlay();
	LoadSign->SetText(FText::Format(LOCTEXT("LoadSign", "ОБЩ ТОВАР: ТОЧНО {0} A"), RequiredLoad));
}

UPrimitiveComponent* AFusePanel::GetSlotPart(int32 Slot) const { return Sockets[Slot]; }
UPrimitiveComponent* AFusePanel::GetLeverPart() const { return Lever; }

FText AFusePanel::GetInteractionPrompt(const ANereyCharacter& Player, const UPrimitiveComponent* Part) const
{
	if (IsLocked())
	{
		return FText::GetEmpty();
	}
	if (Part == Lever)
	{
		return LOCTEXT("PullLever", "Дръпни главния лост");
	}
	const int32 Slot = Sockets.IndexOfByKey(Part);
	if (Slot == INDEX_NONE)
	{
		return FText::GetEmpty();
	}
	if (Fuses[Slot])
	{
		return FText::Format(LOCTEXT("RemoveFuse", "Извади: {0}"), Fuses[Slot]->DisplayName);
	}
	if (const UItemDefinition* Selected = Player.GetInventory()->GetSelectedOfKind(FuseKind))
	{
		return FText::Format(LOCTEXT("InsertFuse", "Сложи: {0}"), Selected->DisplayName);
	}
	return LOCTEXT("EmptySlot", "Празно гнездо. Трябва бушон.");
}

void AFusePanel::Interact(ANereyCharacter& Player, UPrimitiveComponent* Part)
{
	if (Part == Lever)
	{
		PullLever();
		return;
	}
	const int32 Slot = Sockets.IndexOfByKey(Part);
	if (Slot == INDEX_NONE)
	{
		return;
	}
	UInventoryComponent* Inventory = Player.GetInventory();
	if (Fuses[Slot])
	{
		Inventory->Add(RemoveFuse(Slot));
	}
	else if (UItemDefinition* Selected = Inventory->GetSelectedOfKind(FuseKind); Selected && InsertFuse(Slot, Selected))
	{
		Inventory->Remove(Selected);
	}
}

bool AFusePanel::InsertFuse(int32 Slot, UItemDefinition* Fuse)
{
	if (IsLocked() || !Fuse || !Fuses.IsValidIndex(Slot) || Fuses[Slot])
	{
		return false;
	}
	Fuses[Slot] = Fuse;
	UpdateSlot(Slot);
	return true;
}

UItemDefinition* AFusePanel::RemoveFuse(int32 Slot)
{
	if (IsLocked() || !Fuses.IsValidIndex(Slot) || !Fuses[Slot])
	{
		return nullptr;
	}
	UItemDefinition* Fuse = Fuses[Slot];
	Fuses[Slot] = nullptr;
	UpdateSlot(Slot);
	return Fuse;
}

void AFusePanel::UpdateSlot(int32 Slot, bool bSilent)
{
	const UItemDefinition* Fuse = Fuses[Slot];
	FuseMeshes[Slot]->SetVisibility(Fuse != nullptr);
	FuseLabels[Slot]->SetVisibility(Fuse && !Fuse->Label.IsEmpty());
	if (Fuse)
	{
		FuseMeshes[Slot]->SetStaticMesh(Fuse->Mesh);
		FuseMeshes[Slot]->EmptyOverrideMaterials();
		if (Fuse->Material)
		{
			FuseMeshes[Slot]->SetMaterial(0, Fuse->Material);
		}
		FuseMeshes[Slot]->SetRelativeScale3D(Fuse->MeshScale);
		FuseLabels[Slot]->SetText(Fuse->Label);
		FuseLabels[Slot]->SetRelativeLocation(FuseMeshes[Slot]->GetRelativeLocation() + FVector(Fuse->GetFrontOffset(), 0.0, 0.0));
	}
	if (!bSilent)
	{
		UGameplayStatics::PlaySoundAtLocation(this, FuseSound, Sockets[Slot]->GetComponentLocation());
	}
}

void AFusePanel::SaveState(FActorRecord& Record) const
{
	for (const UItemDefinition* Fuse : Fuses)
	{
		Record.Items.Add(FSoftObjectPath(Fuse));
	}
}

void AFusePanel::LoadState(const FActorRecord& Record)
{
	for (int32 Slot = 0; Slot < FMath::Min(SlotCount, Record.Items.Num()); ++Slot)
	{
		Fuses[Slot] = Cast<UItemDefinition>(Record.Items[Slot].TryLoad());
		UpdateSlot(Slot, true);
	}
}

void AFusePanel::HandleRestored()
{
	LeverPivot->SetRelativeRotation(FRotator(LeverDownAngle, 0.0, 0.0));
}

EPuzzleResult AFusePanel::Evaluate() const
{
	TArray<int32, TInlineAllocator<SlotCount>> Values;
	for (const UItemDefinition* Fuse : Fuses)
	{
		if (Fuse)
		{
			Values.Add(Fuse->Value);
		}
	}
	return FFuseRule::Evaluate(Values, SlotCount, RequiredLoad);
}

void AFusePanel::PullLever()
{
	if (!IsLocked())
	{
		LeverTime = 0.f;
		bPullReported = false;
		UGameplayStatics::PlaySoundAtLocation(this, LeverSound, LeverPivot->GetComponentLocation());
	}
}

void AFusePanel::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (LeverTime >= 0.f)
	{
		LeverTime += DeltaTime;
		if (!bPullReported && LeverTime >= LeverDownTime)
		{
			FinishPull();
		}

		// При решена загадка лостът остава долу, иначе се връща сам.
		float Down = FMath::Clamp(LeverTime / LeverDownTime, 0.f, 1.f);
		if (!IsSolved())
		{
			Down -= FMath::Clamp((LeverTime - LeverDownTime - LeverHoldTime) / LeverUpTime, 0.f, 1.f);
		}
		LeverPivot->SetRelativeRotation(FRotator(FMath::InterpEaseInOut(LeverUpAngle, LeverDownAngle, Down, 2.f), 0.0, 0.0));

		if (LeverTime >= LeverDownTime + LeverHoldTime + LeverUpTime)
		{
			LeverTime = -1.f;
		}
	}

	if (SparkTime >= 0.f)
	{
		SparkTime += DeltaTime;
		const float Fade = FMath::Max(0.f, 1.f - SparkTime / SparkDuration);
		// При намалено мигане: една слаба светлина, която плавно гасне.
		const bool bCalm = UNereyUserSettings::IsCalm();
		SparkLight->SetVisibility(Fade > 0.f && (bCalm || FMath::FRand() < 0.35f + 0.6f * Fade));
		SparkLight->SetIntensity(SparkIntensity * Fade * (bCalm ? UNereyUserSettings::GetFlashShare() : FMath::FRandRange(0.4f, 1.f)));
		if (FMath::FRand() < Fade)
		{
			Sparks->Burst(6, GetActorForwardVector() - FVector(0.0, 0.0, 0.3), 70.f, 330.f);
		}
		if (Fade <= 0.f)
		{
			SparkTime = -1.f;
		}
	}
}

void AFusePanel::FinishPull()
{
	bPullReported = true;
	const EPuzzleResult Result = Evaluate();
	if (Result == EPuzzleResult::TooHigh)
	{
		SparkTime = 0.f;
		Sparks->Burst(70, GetActorForwardVector() + FVector(0.0, 0.0, 0.2), 65.f, 420.f);
		UGameplayStatics::PlaySoundAtLocation(this, SparkSound, Sparks->GetComponentLocation());
	}
	else if (Result == EPuzzleResult::Solved)
	{
		UGameplayStatics::PlaySoundAtLocation(this, PowerSound, GetActorLocation());
	}
	ReportResult(Result);
}

#undef LOCTEXT_NAMESPACE
