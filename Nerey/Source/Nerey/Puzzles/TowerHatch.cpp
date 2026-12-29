#include "Puzzles/TowerHatch.h"

#include "Camera/CameraComponent.h"
#include "Components/BoxComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Interaction/InteractionComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Player/NereyCharacter.h"
#include "Player/WristWatchComponent.h"
#include "Puzzles/EvacPlan.h"
#include "Puzzles/ShapeParts.h"
#include "UI/LabelComponent.h"

#define LOCTEXT_NAMESPACE "Nerey"

namespace
{
	// Мерките са и в Tools/models/tower_layout.py: сменят се заедно.
	constexpr double HatchRadius = 32.0;
	constexpr double InnerDepth = -9.0;
	constexpr float LidTime = 2.4f;
	constexpr float InnerTime = 1.8f;
	constexpr float LidOpenAngle = 100.f;
	constexpr float InnerOpenAngle = 112.f;
	/** Пуснатият вентил изпуска налягането обратно по-бавно, отколкото се е качило. */
	constexpr float LeakShare = 0.5f;
	constexpr float CrawlSpeed = 95.f;
	/** Ако ръката не може да стигне, колелото пак тръгва. */
	constexpr float HatchHandWait = 0.9f;
	constexpr double HatchWheelRadius = 13.0;
	constexpr double ValveRadius = 9.0;
	/** Едно дръпване на вентила: завърта се, после ръката се връща за ново хващане. */
	constexpr float StrokeTurn = 0.62f;
	constexpr float StrokeBack = 0.38f;
	constexpr double StrokeAngle = 78.0;
	/** Откъде лявата ръка хваща венеца, в градуси от върха му (плюс: надясно за гледащия). */
	constexpr double HoldFrom = -58.0;
	const FLinearColor HatchRed(1.f, 0.1f, 0.05f);
	const FLinearColor HatchAmber(1.f, 0.55f, 0.12f);
	const FLinearColor HatchGreen(0.2f, 1.f, 0.4f);
}

ATowerHatch::ATowerHatch()
{
	PrimaryActorTick.bCanEverTick = true;
	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));

	const auto MakePivot = [this](const FName Name, USceneComponent* Parent, const FVector& Place)
	{
		USceneComponent* Pivot = CreateDefaultSubobject<USceneComponent>(Name);
		Pivot->SetupAttachment(Parent);
		Pivot->SetRelativeLocation(Place);
		return Pivot;
	};
	const auto MakeWheel = [this](const TCHAR* Name, USceneComponent* Pivot, double Radius, TArray<TObjectPtr<UStaticMeshComponent>>& Parts)
	{
		for (int32 Index = 0; Index < 2; ++Index)
		{
			UStaticMeshComponent* Spoke = ShapeParts::Make(*this, *FString::Printf(TEXT("%sSpoke%d"), Name, Index), Pivot, FVector::ZeroVector, FVector(2.0, 2.0, Radius * 2.0), ShapeParts::EShape::Cube, FRotator(0.0, 0.0, 45.0 + 90.0 * Index));
			Spoke->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			Parts.Add(Spoke);
		}
		for (int32 Index = 0; Index < 10; ++Index)
		{
			const double Angle = FMath::DegreesToRadians(36.0 * Index);
			UStaticMeshComponent* Rim = ShapeParts::Make(*this, *FString::Printf(TEXT("%sRim%d"), Name, Index), Pivot, FVector(0.0, FMath::Sin(Angle) * Radius, FMath::Cos(Angle) * Radius), FVector(2.6, Radius * 0.66, 2.6), ShapeParts::EShape::Cube, FRotator(0.0, 0.0, 36.0 * Index));
			Rim->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			Parts.Add(Rim);
		}
	};
	const auto MakeGrip = [this](const FName Name, const FVector& Place, const FVector& Extent)
	{
		UBoxComponent* Grip = CreateDefaultSubobject<UBoxComponent>(Name);
		Grip->SetupAttachment(RootComponent);
		Grip->SetRelativeLocation(Place);
		Grip->SetBoxExtent(Extent);
		Grip->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Grip->SetCollisionResponseToAllChannels(ECR_Ignore);
		Grip->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
		Grips.Add(Grip);
	};
	const auto MakePlate = [this](const FName Name, const FVector& Place, const FVector2D& Size, float Font)
	{
		ULabelComponent* Plate = CreateDefaultSubobject<ULabelComponent>(Name);
		Plate->SetupAttachment(RootComponent);
		Plate->SetRelativeLocation(Place);
		Plate->Setup(Size, Font);
		return Plate;
	};
	// Дисковете са цилиндри, легнали с лице по +X.
	const FRotator Lying(90.0, 0.0, 0.0);

	// Четири парчета около отвора: през верния люк се вижда навътре.
	Ring = ShapeParts::Make(*this, TEXT("Ring"), RootComponent, FVector(1.0, 0.0, HatchRadius + 3.0), FVector(4.0, HatchRadius * 1.5, 5.0));
	LidHinge = MakePivot(TEXT("LidHinge"), RootComponent, FVector(3.0, HatchRadius, 0.0));
	Lid = ShapeParts::Make(*this, TEXT("Lid"), LidHinge, FVector(1.0, -HatchRadius, 0.0), FVector(HatchRadius * 2.0, HatchRadius * 2.0, 5.0), ShapeParts::EShape::Cylinder, Lying);
	WheelPivot = MakePivot(TEXT("WheelPivot"), LidHinge, FVector(9.0, -HatchRadius, 0.0));
	MakeWheel(TEXT("Wheel"), WheelPivot, HatchWheelRadius, WheelParts);

	Holds.Add(MakePivot(TEXT("WheelHold"), LidHinge, FVector(9.0, -HatchRadius, 0.0)));
	InnerHinge = MakePivot(TEXT("InnerHinge"), RootComponent, FVector(InnerDepth - 4.0, -HatchRadius + 3.0, 0.0));
	InnerLid = ShapeParts::Make(*this, TEXT("InnerLid"), InnerHinge, FVector(0.0, HatchRadius - 3.0, 0.0), FVector(HatchRadius * 1.9, HatchRadius * 1.9, 4.0), ShapeParts::EShape::Cylinder, Lying);
	ValvePivot = MakePivot(TEXT("ValvePivot"), InnerHinge, FVector(5.0, HatchRadius - 3.0, 0.0));
	MakeWheel(TEXT("Valve"), ValvePivot, ValveRadius, ValveParts);
	Holds.Add(MakePivot(TEXT("ValveHold"), InnerHinge, FVector(5.0, HatchRadius - 3.0, 0.0)));

	MakeGrip(TEXT("GripWheel"), FVector(8.0, 0.0, 0.0), FVector(7.0, 24.0, 24.0));
	MakeGrip(TEXT("GripValve"), FVector(InnerDepth + 5.0, 0.0, 0.0), FVector(6.0, 20.0, 20.0));
	MakeGrip(TEXT("GripPassage"), FVector(InnerDepth, 0.0, 0.0), FVector(8.0, 25.0, 25.0));

	NumberPlate = MakePlate(TEXT("NumberPlate"), FVector(2.4, 0.0, HatchRadius + 15.0), FVector2D(26.0, 9.0), 60.f);
	StatusPlate = MakePlate(TEXT("StatusPlate"), FVector(2.4, 0.0, HatchRadius + 25.0), FVector2D(34.0, 7.0), 40.f);
	StatusPlate->BackColor = FLinearColor(0.01f, 0.01f, 0.01f);
	StatusGlow = ShapeParts::MakeGlow(*this, TEXT("StatusGlow"), RootComponent, FVector(16.0, 0.0, HatchRadius + 24.0), 0.12f, 110.f);
}

void ATowerHatch::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	NumberPlate->Text = FText::Format(LOCTEXT("HatchNumber", "ЛЮК {0}"), Number);
}

void ATowerHatch::BeginPlay()
{
	Super::BeginPlay();
	NumberPlate->SetText(FText::Format(LOCTEXT("HatchNumber", "ЛЮК {0}"), Number));
	// Зад другите люкове няма нищо.
	InnerHinge->SetVisibility(IsRight(), true);
	UpdateGrips();
	UpdateStatus();
}

bool ATowerHatch::IsRight() const { return Number == FEvacPlan::RightHatch; }
UPrimitiveComponent* ATowerHatch::GetWheelPart() const { return Grips[0]; }
UPrimitiveComponent* ATowerHatch::GetValvePart() const { return Grips[1]; }
UPrimitiveComponent* ATowerHatch::GetPassagePart() const { return Grips[2]; }

bool ATowerHatch::IsInside(const ANereyCharacter& Player) const
{
	return GetActorTransform().InverseTransformPosition(Player.GetActorLocation()).X < 0.0;
}

FText ATowerHatch::GetInteractionPrompt(const ANereyCharacter& Player, const UPrimitiveComponent* Part) const
{
	if (Part == Grips[0] && State == EState::Closed)
	{
		return IsShowingBlocked() ? LOCTEXT("HatchBlocked", "БЛОКИРАН") : FText::Format(LOCTEXT("OpenHatch", "Отвори люк {0}"), Number);
	}
	if (Part == Grips[1] && State == EState::Valve)
	{
		return LOCTEXT("HoldValve", "Задръж: изравни налягането");
	}
	if (Part == Grips[2] && State == EState::Open && !IsPassing())
	{
		return IsInside(Player) ? LOCTEXT("LeaveCapsule", "Излез на площадката") : LOCTEXT("EnterCapsule", "Влез в капсулата");
	}
	return FText::GetEmpty();
}

void ATowerHatch::Interact(ANereyCharacter& Player, UPrimitiveComponent* Part)
{
	User = &Player;
	if (Part == Grips[0] && State == EState::Closed && !IsShowingBlocked())
	{
		if (ReachTime < 0.f)
		{
			// Колелото тръгва, след като ръката го стисне.
			ReachTime = 0.f;
			PlaceHold(0, HoldFrom);
			Player.GetWatch()->Grab(Holds[0], FVector::ZeroVector);
		}
		return;
	}
	if (Part == Grips[1] && State == EState::Valve)
	{
		PlaceHold(1, HoldFrom);
		Player.GetWatch()->Grab(Holds[1], FVector::ZeroVector);
		return;
	}
	if (Part == Grips[2] && State == EState::Open && !IsPassing())
	{
		const auto At = [this](double X, double Z) { return GetActorTransform().TransformPosition(FVector(X, 0.0, Z)); };
		const double Standing = Player.GetCapsuleComponent()->GetScaledCapsuleHalfHeight() + 2.5 - FloorDrop;
		// Привежда се: очите минават през средата на отвора.
		const double Crawling = -(Player.GetCamera()->GetComponentLocation().Z - Player.GetActorLocation().Z);
		const bool bOut = IsInside(Player);
		Path = { Player.GetActorLocation(), At(bOut ? -24.0 : 24.0, Crawling), At(bOut ? 24.0 : -24.0, Crawling), At(bOut ? OuterStep : -InnerStep, Standing) };
		Passenger = &Player;
		Walked = 0.f;
		Player.GetCharacterMovement()->StopMovementImmediately();
		Player.GetCharacterMovement()->DisableMovement();
	}
}

void ATowerHatch::TurnWheel()
{
	ReachTime = -1.f;
	if (State != EState::Closed || IsShowingBlocked())
	{
		return;
	}
	if (IsRight())
	{
		UGameplayStatics::PlaySoundAtLocation(this, OpenSound, GetActorLocation());
		SetState(EState::Lid);
		return;
	}
	// Завърта се малко и опира. Без наказание.
	BlockedLeft = BlockedTime;
	UGameplayStatics::PlaySoundAtLocation(this, BlockedSound, GetActorLocation());
	UpdateStatus();
}

void ATowerHatch::PlaceHold(int32 Index, double Angle)
{
	// Оста на дръжката е по венеца. Средата му е там, където е колелото.
	const double Radians = FMath::DegreesToRadians(Angle), Radius = Index ? ValveRadius : HatchWheelRadius;
	const FVector Center = Index ? FVector(5.0, HatchRadius - 3.0, 0.0) : FVector(9.0, -HatchRadius, 0.0);
	Holds[Index]->SetRelativeLocationAndRotation(Center + FVector(0.0, -FMath::Sin(Radians), FMath::Cos(Radians)) * Radius, FRotator(0.0, 0.0, -Angle));
}

void ATowerHatch::UpdateHand(float DeltaTime)
{
	UWristWatchComponent* Hand = User.IsValid() ? User->GetWatch() : nullptr;
	if (ReachTime >= 0.f)
	{
		ReachTime += DeltaTime;
		if ((Hand && Hand->IsHolding(Holds[0])) || ReachTime >= HatchHandWait)
		{
			TurnWheel();
		}
		return;
	}
	if (!Hand || !Hand->IsReaching())
	{
		return;
	}
	const bool bWheelDone = State == EState::Closed ? BlockedTime - BlockedLeft > 0.9f || !IsShowingBlocked() : LidShown > 0.12f;
	if (Hand->IsHolding(Holds[0]) && bWheelDone)
	{
		Hand->Release();
	}
	if (Hand->IsHolding(Holds[1]) && (State != EState::Valve || !User->IsUseHeld()))
	{
		Hand->Release();
	}
}

void ATowerHatch::HoldValve(float DeltaTime)
{
	if (State != EState::Valve)
	{
		return;
	}
	Equalized = FMath::Min(EqualizeTime, Equalized + DeltaTime);
	ValveSoundTime -= DeltaTime;
	if (ValveSoundTime <= 0.f)
	{
		ValveSoundTime = 1.1f;
		UGameplayStatics::PlaySoundAtLocation(this, ValveSound, GetActorLocation(), 0.8f, FMath::FRandRange(0.92f, 1.05f));
	}
	if (Equalized >= EqualizeTime)
	{
		UGameplayStatics::PlaySoundAtLocation(this, EqualSound, GetActorLocation());
		SetState(EState::Inner);
	}
}

void ATowerHatch::PlaceOpen()
{
	Equalized = EqualizeTime;
	LidShown = InnerShown = 1.f;
	SetState(EState::Open);
}

void ATowerHatch::Shut()
{
	bShut = true;
	UpdateGrips();
	UGameplayStatics::PlaySoundAtLocation(this, OpenSound, GetActorLocation(), 0.8f);
}

void ATowerHatch::SetState(EState NewState)
{
	State = NewState;
	StateTime = 0.f;
	UpdateGrips();
	UpdateStatus();
}

void ATowerHatch::UpdateGrips()
{
	const auto Allow = [this](int32 Index, bool bOn) { Grips[Index]->SetCollisionEnabled(bOn ? ECollisionEnabled::QueryOnly : ECollisionEnabled::NoCollision); };
	Allow(0, State == EState::Closed);
	Allow(1, State == EState::Valve);
	Allow(2, State == EState::Open && !bShut);
}

void ATowerHatch::UpdateStatus()
{
	const auto Show = [this](const FText& Text, const FLinearColor& Color)
	{
		if (!Text.EqualTo(StatusPlate->Text) || !Color.Equals(StatusPlate->TextColor))
		{
			StatusPlate->TextColor = Color;
			StatusPlate->SetText(Text);
			StatusGlow->SetLightColor(Color);
			StatusGlow->SetVisibility(!Text.IsEmpty());
		}
	};
	if (IsShowingBlocked())
	{
		Show(LOCTEXT("HatchBlocked", "БЛОКИРАН"), HatchRed);
	}
	else if (State == EState::Valve)
	{
		Show(FText::Format(LOCTEXT("Equalizing", "ИЗРАВНЯВАНЕ {0}%"), FMath::RoundToInt32(GetPressureShare() * 100.f)), HatchAmber);
	}
	else
	{
		Show(State == EState::Inner || State == EState::Open ? LOCTEXT("Equal", "ИЗРАВНЕНО") : FText::GetEmpty(), HatchGreen);
	}
}

void ATowerHatch::UpdatePassage(float DeltaTime)
{
	ANereyCharacter* Player = Passenger.Get();
	if (!Player)
	{
		return;
	}
	Walked += CrawlSpeed * DeltaTime;
	float Left = Walked;
	for (int32 Index = 1; Index < Path.Num(); ++Index)
	{
		const float Length = FVector::Dist(Path[Index - 1], Path[Index]);
		if (Left < Length)
		{
			Player->SetActorLocation(FMath::Lerp(Path[Index - 1], Path[Index], FMath::SmoothStep(0.f, 1.f, Left / Length)), false, nullptr, ETeleportType::TeleportPhysics);
			return;
		}
		Left -= Length;
	}
	Player->SetActorLocation(Path.Last(), false, nullptr, ETeleportType::TeleportPhysics);
	Player->GetCharacterMovement()->SetMovementMode(MOVE_Falling);
	Passenger.Reset();
}

void ATowerHatch::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	StateTime += DeltaTime;
	BlockedLeft = FMath::Max(0.f, BlockedLeft - DeltaTime);
	if (State == EState::Lid && StateTime >= LidTime)
	{
		SetState(EState::Valve);
	}
	else if (State == EState::Inner && StateTime >= InnerTime)
	{
		SetState(EState::Open);
	}
	if (State == EState::Valve)
	{
		const ANereyCharacter* Player = User.Get();
		if (Player && Player->IsUseHeld() && Player->GetInteraction()->GetFocusedPart() == Grips[1])
		{
			HoldValve(DeltaTime);
			if (Player->GetWatch()->IsHolding(Holds[1]))
			{
				StrokeTime = FMath::Fmod(StrokeTime + DeltaTime, StrokeTurn + StrokeBack);
				const bool bTurning = StrokeTime < StrokeTurn;
				const float Share = bTurning ? FMath::SmoothStep(0.f, StrokeTurn, StrokeTime) : 1.f - FMath::SmoothStep(StrokeTurn, StrokeTurn + StrokeBack, StrokeTime);
				PlaceHold(1, HoldFrom + StrokeAngle * Share);
				ValveAngle += bTurning ? StrokeAngle / StrokeTurn * DeltaTime : 0.f;
			}
		}
		else
		{
			StrokeTime = 0.f;
			Equalized = FMath::Max(0.f, Equalized - DeltaTime * LeakShare);
			ValveSoundTime = 0.f;
		}
	}
	UpdateHand(DeltaTime);
	UpdatePassage(DeltaTime);
	UpdateStatus();

	LidShown = FMath::FInterpConstantTo(LidShown, State != EState::Closed ? 1.f : 0.f, DeltaTime, 1.f / LidTime);
	InnerShown = FMath::FInterpConstantTo(InnerShown, (State == EState::Inner || State == EState::Open) && !bShut ? 1.f : 0.f, DeltaTime, 1.f / InnerTime);
	LidHinge->SetRelativeRotation(FRotator(0.0, LidOpenAngle * FMath::SmoothStep(0.33f, 1.f, LidShown), 0.0));
	InnerHinge->SetRelativeRotation(FRotator(0.0, InnerOpenAngle * FMath::SmoothStep(0.f, 1.f, InnerShown), 0.0));
	// Блокираното колело само потрепва.
	const float Jam = IsShowingBlocked() ? 14.f * FMath::Exp(-(BlockedTime - BlockedLeft) * 5.f) * FMath::Sin((BlockedTime - BlockedLeft) * 14.f) : 0.f;
	const float Spin = 330.f * FMath::Min(1.f, LidShown * 3.f);
	WheelPivot->SetRelativeRotation(FRotator(0.0, 0.0, -Jam - Spin));
	if (State == EState::Closed && ReachTime < 0.f && IsShowingBlocked())
	{
		PlaceHold(0, HoldFrom + Jam);
	}
	else if (State == EState::Lid)
	{
		PlaceHold(0, HoldFrom + FMath::Min(Spin, 105.f));
	}
	ValvePivot->SetRelativeRotation(FRotator(0.0, 0.0, -ValveAngle));
}

#undef LOCTEXT_NAMESPACE
