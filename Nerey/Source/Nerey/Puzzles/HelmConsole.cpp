#include "Puzzles/HelmConsole.h"

#include "Components/AudioComponent.h"
#include "Components/BoxComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Core/HintSubsystem.h"
#include "Core/HullSubsystem.h"
#include "Core/NereySave.h"
#include "Core/StorySubsystem.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Player/NereyCharacter.h"
#include "Player/WristWatchComponent.h"
#include "Puzzles/ShapeParts.h"
#include "TextureResource.h"
#include "UI/LabelComponent.h"
#include "World/CameraScreen.h"

#define LOCTEXT_NAMESPACE "Nerey"

namespace
{
	// Местата са същите като в Tools/models/bridge_layout.py: сменят се заедно.
	constexpr double HelmDesk = 84.0;
	constexpr double HelmWallX = 24.0;
	constexpr double HelmTop = 206.0;
	const FVector WheelPlace(56.0, -4.0, 103.0);
	constexpr double WheelRadius = 19.0;
	const FVector SpeedPlace(46.0, -62.0, HelmDesk);
	const FVector LockPlace(46.0, -116.0, HelmDesk);
	const FVector HelmCameraPlace(46.0, 78.0, HelmDesk + 1.5);
	const FVector SonarPlace(HelmWallX + 1.6, -42.0, 150.0);

	constexpr float WheelStep = 55.f;
	constexpr float LockAngle = 50.f;
	/** Лостът е назад на СТОП и напред на ПЪЛЕН. */
	constexpr float SpeedAngle = 17.f;
	/** Сонарът се рисува само докато играчът е на мостика. */
	constexpr double SonarWatchDistance = 520.0;
	constexpr float SonarDrawStep = 0.08f;

	const FLinearColor HelmAmber(1.f, 0.55f, 0.12f);
	const FLinearColor HelmRed(1.f, 0.12f, 0.06f);
	const FLinearColor HelmGreen(0.2f, 1.f, 0.4f);

	void ShowHelmText(ULabelComponent& Label, const FText& Text, const FLinearColor& Color)
	{
		if (!Text.EqualTo(Label.Text) || !Color.Equals(Label.TextColor))
		{
			Label.TextColor = Color;
			Label.SetText(Text);
		}
	}
}

AHelmConsole::AHelmConsole()
{
	PrimaryActorTick.bCanEverTick = true;
	PuzzleNumber = 8;

	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));
	Desk = ShapeParts::Make(*this, TEXT("Desk"), RootComponent, FVector(33.0, 0.0, HelmDesk / 2.0), FVector(66.0, 310.0, HelmDesk));
	Back = ShapeParts::Make(*this, TEXT("Back"), RootComponent, FVector(HelmWallX / 2.0, 0.0, HelmTop / 2.0), FVector(HelmWallX, 310.0, HelmTop));
	for (UStaticMeshComponent* Part : { Desk.Get(), Back.Get() })
	{
		Part->SetCollisionResponseToChannel(ECC_Pawn, ECR_Block);
	}

	const auto MakePart = [this](const FName Name, USceneComponent* Parent, const FVector& Center, const FVector& Size, ShapeParts::EShape Shape = ShapeParts::EShape::Cube, const FRotator& Turn = FRotator::ZeroRotator)
	{
		UStaticMeshComponent* Part = ShapeParts::Make(*this, Name, Parent, Center, Size, Shape, Turn);
		Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		return Part;
	};
	const auto MakePivot = [this](const FName Name, const FVector& Place)
	{
		USceneComponent* Pivot = CreateDefaultSubobject<USceneComponent>(Name);
		Pivot->SetupAttachment(RootComponent);
		Pivot->SetRelativeLocation(Place);
		return Pivot;
	};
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
	const auto MakeLabel = [this](const FName Name, const FVector& Place, const FRotator& Turn, const FVector2D& Size, float Font)
	{
		ULabelComponent* Label = CreateDefaultSubobject<ULabelComponent>(Name);
		Label->SetupAttachment(RootComponent);
		Label->SetRelativeLocationAndRotation(Place, Turn);
		Label->Setup(Size, Font);
		return Label;
	};
	const auto MakePlate = [this, &MakeLabel](const FVector& Place, const FRotator& Turn, const FVector2D& Size, float Font, const FText& Text)
	{
		ULabelComponent* Plate = MakeLabel(*FString::Printf(TEXT("Plate%d"), Plates.Num()), Place, Turn, Size, Font);
		Plate->Text = Text;
		Plates.Add(Plate);
	};
	const FRotator Up = FRotator::ZeroRotator;

	// Щурвалът стои изправен с лице към играча.
	WheelPivot = MakePivot(TEXT("WheelPivot"), WheelPlace);
	for (int32 Index = 0; Index < 3; ++Index)
	{
		// Три спици през средата, с дръжки накрая.
		const FRotator Turn(0.0, 0.0, 60.0 * Index);
		WheelParts.Add(MakePart(*FString::Printf(TEXT("WheelSpoke%d"), Index), WheelPivot, FVector::ZeroVector, FVector(2.4, 2.4, WheelRadius * 2.0 + 7.0), ShapeParts::EShape::Cube, Turn));
	}
	for (int32 Index = 0; Index < 12; ++Index)
	{
		const double Angle = 30.0 * Index + 15.0;
		const FVector Place(0.0, FMath::Sin(FMath::DegreesToRadians(Angle)) * -WheelRadius, FMath::Cos(FMath::DegreesToRadians(Angle)) * WheelRadius);
		WheelParts.Add(MakePart(*FString::Printf(TEXT("WheelRim%d"), Index), WheelPivot, Place, FVector(3.0, 10.4, 3.0), ShapeParts::EShape::Cube, FRotator(0.0, 0.0, -Angle)));
	}
	WheelParts.Add(MakePart(TEXT("WheelHub"), WheelPivot, FVector::ZeroVector, FVector(6.0, 7.0, 7.0)));

	SpeedPivot = MakePivot(TEXT("SpeedPivot"), SpeedPlace);
	SpeedLever = MakePart(TEXT("SpeedLever"), SpeedPivot, FVector(0.0, 0.0, 12.0), FVector(3.0, 3.0, 24.0));
	LockPivot = MakePivot(TEXT("LockPivot"), LockPlace);
	LockLever = MakePart(TEXT("LockLever"), LockPivot, FVector(0.0, 0.0, 12.0), FVector(4.0, 4.0, 24.0));

	// За гледащия +Y е наляво. Далечната половина на лоста е напред: по-бързо.
	MakeGrip(TEXT("GripWheelLeft"), WheelPlace + FVector(0.0, 12.0, 0.0), FVector(4.0, 11.5, 22.0));
	MakeGrip(TEXT("GripWheelRight"), WheelPlace + FVector(0.0, -12.0, 0.0), FVector(4.0, 11.5, 22.0));
	MakeGrip(TEXT("GripSpeedUp"), SpeedPlace + FVector(-11.0, 0.0, 6.0), FVector(10.0, 12.0, 6.0));
	MakeGrip(TEXT("GripSpeedDown"), SpeedPlace + FVector(11.0, 0.0, 6.0), FVector(9.0, 12.0, 6.0));
	MakeGrip(TEXT("GripLock"), LockPlace + FVector(0.0, 0.0, 12.0), FVector(16.0, 13.0, 13.0));

	CameraButton = ShapeParts::Make(*this, TEXT("CameraButton"), RootComponent, HelmCameraPlace, FVector(9.0, 9.0, 3.0));

	SonarGlass = MakePart(TEXT("SonarGlass"), RootComponent, SonarPlace, FVector(1.0, 72.0, 72.0));

	MakePlate(FVector(67.0, WheelPlace.Y, HelmDesk - 5.0), Up, FVector2D(40.0, 6.0), 40.f, LOCTEXT("PlateWheel", "◄  ЩУРВАЛ  ►"));
	MakePlate(FVector(67.0, SpeedPlace.Y, HelmDesk - 5.0), Up, FVector2D(44.0, 6.0), 36.f, LOCTEXT("PlateSpeed", "СКОРОСТ"));
	MakePlate(FVector(67.0, LockPlace.Y, HelmDesk - 7.0), Up, FVector2D(50.0, 10.0), 34.f, LOCTEXT("PlateLock", "СПРИ И ЗАКЛЮЧИ\nКУРСА"));
	MakePlate(FVector(67.0, HelmCameraPlace.Y, HelmDesk - 5.0), Up, FVector2D(40.0, 6.0), 36.f, LOCTEXT("PlateHelmCamera", "КАМ 1 – 2 – 3"));
	MakePlate(FVector(HelmWallX + 0.6, SonarPlace.Y, SonarPlace.Z + 40.0), Up, FVector2D(60.0, 5.0), 34.f, LOCTEXT("PlateSonar", "СОНАР   200 – 400 – 600 м"));
	MakePlate(FVector(HelmWallX + 0.6, -118.0, 180.0), Up, FVector2D(68.0, 6.0), 32.f, LOCTEXT("PlateDistance", "РАЗСТОЯНИЕ ДО РАКЕТИТЕ"));

	DistanceScreen = MakeLabel(TEXT("DistanceScreen"), FVector(HelmWallX + 0.8, -118.0, 168.0), Up, FVector2D(62.0, 15.0), 84.f);
	SpeedScreen = MakeLabel(TEXT("SpeedScreen"), FVector(HelmWallX + 0.8, -118.0, 147.0), Up, FVector2D(62.0, 15.0), 42.f);
	WheelScreen = MakeLabel(TEXT("WheelScreen"), FVector(HelmWallX + 0.8, -118.0, 126.0), Up, FVector2D(62.0, 15.0), 42.f);
	StatusScreen = MakeLabel(TEXT("StatusScreen"), FVector(HelmWallX + 0.8, 0.0, 198.0), Up, FVector2D(200.0, 12.0), 46.f);
	for (ULabelComponent* Label : { DistanceScreen.Get(), SpeedScreen.Get(), WheelScreen.Get(), StatusScreen.Get() })
	{
		Label->TextColor = HelmAmber;
		Label->BackColor = FLinearColor(0.01f, 0.01f, 0.01f);
	}

	DeskLight = ShapeParts::MakeGlow(*this, TEXT("DeskLight"), RootComponent, FVector(92.0, -30.0, 176.0), 0.55f, 170.f);
	DeskLight->SetVolumetricScatteringIntensity(0.f);
	DeskLight->SetSpecularScale(0.2f);
	DeskLight->SetLightColor(FLinearColor(1.f, 0.72f, 0.5f));
	DeskLight->SetVisibility(true);

	EngineLoop = CreateDefaultSubobject<UAudioComponent>(TEXT("EngineLoop"));
	EngineLoop->SetupAttachment(RootComponent);
	EngineLoop->SetRelativeLocation(FVector(260.0, 0.0, 30.0));
	EngineLoop->bAutoActivate = false;
}

void AHelmConsole::BeginPlay()
{
	Super::BeginPlay();
	SonarTexture = UTexture2D::CreateTransient(FSonarPicture::Size, FSonarPicture::Size, PF_B8G8R8A8);
	if (SonarTexture)
	{
		SonarTexture->AddressX = SonarTexture->AddressY = TA_Clamp;
		SonarTexture->UpdateResource();
	}
	SonarMaterial = SonarGlass->GetStaticMesh() ? SonarGlass->CreateDynamicMaterialInstance(0) : nullptr;
	if (SonarMaterial)
	{
		SonarMaterial->SetTextureParameterValue(TEXT("SlateUI"), SonarTexture);
	}
	Sonar.Ping(Voyage);
	UpdateLook(0.f);
}

AOuterSea* AHelmConsole::GetSea() const { return Screen ? Screen->GetSea() : nullptr; }
ANereyCharacter* AHelmConsole::GetHero() const { return Operator.IsValid() ? Operator.Get() : Cast<ANereyCharacter>(UGameplayStatics::GetPlayerPawn(this, 0)); }

UPrimitiveComponent* AHelmConsole::GetGrip(EHelmGrip Grip) const
{
	return Grip == EHelmGrip::Camera ? static_cast<UPrimitiveComponent*>(CameraButton) : Grips[static_cast<int32>(Grip)].Get();
}

FText AHelmConsole::GetDoneText() { return LOCTEXT("HelmDone", "НАМЕРИ СПАСИТЕЛНАТА КАПСУЛА"); }

FText AHelmConsole::GetSpeedName(EBoatSpeed Speed)
{
	switch (Speed)
	{
	case EBoatSpeed::Slow: return LOCTEXT("SpeedSlow", "БАВЕН");
	case EBoatSpeed::Medium: return LOCTEXT("SpeedMedium", "СРЕДЕН");
	case EBoatSpeed::Full: return LOCTEXT("SpeedFull", "ПЪЛЕН");
	default: return LOCTEXT("SpeedStop", "СТОП");
	}
}

FText AHelmConsole::GetWheelName(int32 Wheel)
{
	switch (Wheel)
	{
	case -2: return LOCTEXT("WheelHardLeft", "СИЛНО ЛЯВО");
	case -1: return LOCTEXT("WheelLeft", "ЛЯВО");
	case 1: return LOCTEXT("WheelRight", "ДЯСНО");
	case 2: return LOCTEXT("WheelHardRight", "СИЛНО ДЯСНО");
	default: return LOCTEXT("WheelStraight", "НАПРАВО");
	}
}

double AHelmConsole::GetDistanceKm() const
{
	if (Voyage.GetState() == EVoyageState::Locked)
	{
		return LockedKm;
	}
	const AOuterSea* Sea = GetSea();
	return Sea ? Sea->GetDistanceToMissilesKm() : Voyage.Boat.Place.Size() / 1000.0;
}

bool AHelmConsole::IsSafe() const
{
	return IsSolved() && FStoryRules::ChooseEscapeEnding(LockedKm) == EEnding::Good;
}

bool AHelmConsole::TurnWheel(int32 Way)
{
	if (!Voyage.CanSteer() || FMath::Abs(Voyage.Wheel + Way) > FBoatMotion::RudderSteps)
	{
		return false;
	}
	Voyage.Wheel += Way;
	return true;
}

bool AHelmConsole::MoveSpeed(int32 Way)
{
	const int32 Next = static_cast<int32>(Voyage.Lever) + Way;
	if (!Voyage.CanSteer() || Next < 0 || Next >= static_cast<int32>(EBoatSpeed::Count))
	{
		return false;
	}
	Voyage.Lever = static_cast<EBoatSpeed>(Next);
	return true;
}

bool AHelmConsole::PullLock()
{
	if (IsSolved())
	{
		return false;
	}
	const double Distance = GetDistanceKm();
	if (Distance < FStoryRules::SafeDistanceKm && !IsConfirming())
	{
		ConfirmLeft = ConfirmTime;
		UGameplayStatics::PlaySoundAtLocation(this, WarningSound, StatusScreen->GetComponentLocation());
		return false;
	}
	ConfirmLeft = 0.f;
	LockedKm = Distance;
	Voyage.Lock();
	UGameplayStatics::PlaySoundAtLocation(this, DoneSound, StatusScreen->GetComponentLocation());
	if (const ANereyCharacter* Hero = GetHero())
	{
		// Преди записа: на часовника остава новото съобщение.
		Hero->GetWatch()->ShowMessage(GetDoneText());
	}
	ReportResult(EPuzzleResult::Solved);
	return true;
}

void AHelmConsole::NextCamera()
{
	if (AOuterSea* Sea = GetSea())
	{
		const EOuterCamera Now = Sea->GetCamera();
		Sea->SetCamera(Now == EOuterCamera::Bow ? EOuterCamera::Stern : Now == EOuterCamera::Stern ? EOuterCamera::Tower : EOuterCamera::Bow);
	}
}

FText AHelmConsole::GetInteractionPrompt(const ANereyCharacter& Player, const UPrimitiveComponent* Part) const
{
	if (Part == CameraButton)
	{
		return LOCTEXT("NextCamera", "Смени камерата");
	}
	const int32 Index = Grips.IndexOfByKey(Part);
	if (Index == INDEX_NONE || IsSolved())
	{
		return FText::GetEmpty();
	}
	const EHelmGrip Grip = static_cast<EHelmGrip>(Index);
	if (Grip == EHelmGrip::Lock)
	{
		return IsConfirming() ? LOCTEXT("ConfirmLock", "ПОТВЪРДИ: спри тук завинаги") : LOCTEXT("PullLock", "Спри и заключи курса");
	}
	if (!Voyage.CanSteer())
	{
		return Voyage.GetState() == EVoyageState::Hit ? LOCTEXT("WaitHit", "Изчакай: подводницата се връща в канала") : LOCTEXT("WaitReturn", "Изчакай: връща се до разклонението");
	}
	const int32 Lever = static_cast<int32>(Voyage.Lever);
	switch (Grip)
	{
	case EHelmGrip::WheelLeft: return Voyage.Wheel <= -FBoatMotion::RudderSteps ? LOCTEXT("WheelEnd", "Щурвалът е докрай") : FText::Format(LOCTEXT("WheelTo", "Щурвал: {0}"), GetWheelName(Voyage.Wheel - 1));
	case EHelmGrip::WheelRight: return Voyage.Wheel >= FBoatMotion::RudderSteps ? LOCTEXT("WheelEnd", "Щурвалът е докрай") : FText::Format(LOCTEXT("WheelTo", "Щурвал: {0}"), GetWheelName(Voyage.Wheel + 1));
	case EHelmGrip::SpeedUp: return Lever + 1 >= static_cast<int32>(EBoatSpeed::Count) ? LOCTEXT("SpeedEnd", "Това е най-бързото") : FText::Format(LOCTEXT("SpeedTo", "Ход: {0}"), GetSpeedName(static_cast<EBoatSpeed>(Lever + 1)));
	default: return Lever == 0 ? LOCTEXT("SpeedZero", "Двигателите са спрени") : FText::Format(LOCTEXT("SpeedTo", "Ход: {0}"), GetSpeedName(static_cast<EBoatSpeed>(Lever - 1)));
	}
}

void AHelmConsole::Interact(ANereyCharacter& Player, UPrimitiveComponent* Part)
{
	Operator = &Player;
	const auto Click = [this, Part](USoundBase* Sound) { UGameplayStatics::PlaySoundAtLocation(this, Sound, Part->GetComponentLocation()); };
	if (Part == CameraButton)
	{
		NextCamera();
		Click(ButtonSound);
		return;
	}
	const int32 Index = Grips.IndexOfByKey(Part);
	if (Index == INDEX_NONE || IsSolved())
	{
		return;
	}
	switch (static_cast<EHelmGrip>(Index))
	{
	case EHelmGrip::WheelLeft: Click(TurnWheel(-1) ? WheelSound : WrongSound); break;
	case EHelmGrip::WheelRight: Click(TurnWheel(1) ? WheelSound : WrongSound); break;
	case EHelmGrip::SpeedUp: Click(MoveSpeed(1) ? LeverSound : WrongSound); break;
	case EHelmGrip::SpeedDown: Click(MoveSpeed(-1) ? LeverSound : WrongSound); break;
	default: Click(LeverSound); PullLock(); break;
	}
}

FText AHelmConsole::GetDistanceText() const
{
	// Надолу, а не закръглено: 2.996 да не се покаже като 3.00.
	return FText::FromString(FString::Printf(TEXT("%.2f КМ"), FMath::FloorToDouble(GetDistanceKm() * 100.0 + 1e-6) / 100.0));
}

FText AHelmConsole::GetStatusText() const
{
	if (Voyage.GetState() == EVoyageState::Locked)
	{
		return FStoryRules::ChooseEscapeEnding(LockedKm) == EEnding::Good ? LOCTEXT("StatusSafe", "БЕЗОПАСНО РАЗСТОЯНИЕ. КУРСЪТ Е ЗАКЛЮЧЕН") : LOCTEXT("StatusNear", "ОПАСНО БЛИЗО ДО РАКЕТИТЕ. КУРСЪТ Е ЗАКЛЮЧЕН");
	}
	if (IsConfirming())
	{
		return LOCTEXT("StatusConfirm", "ОПАСНО БЛИЗО ДО РАКЕТИТЕ. ПОТВЪРДИ?");
	}
	if (Voyage.GetState() == EVoyageState::Hit)
	{
		return FText::Format(LOCTEXT("StatusHit", "УДАР В СКАЛА. ВРЪЩАНЕ В КАНАЛА: {0}"), FMath::CeilToInt32(Voyage.GetHitLeft()));
	}
	if (Voyage.GetState() == EVoyageState::Returning)
	{
		return LOCTEXT("StatusReturn", "ЗАДЪНЕН КАНАЛ. ВРЪЩАНЕ ДО РАЗКЛОНЕНИЕТО");
	}
	return GetDistanceKm() >= FStoryRules::SafeDistanceKm ? LOCTEXT("StatusFar", "БЕЗОПАСНО РАЗСТОЯНИЕ. СПРИ И ЗАКЛЮЧИ КУРСА") : LOCTEXT("StatusGo", "ОТДАЛЕЧИ СЕ НА ПОНЕ 3 КМ ОТ РАКЕТИТЕ");
}

void AHelmConsole::PlaceBoat(const FVector2D& Place, double Yaw)
{
	Voyage.PlaceAt(Place, Yaw);
	SendBoat();
}

void AHelmConsole::SendBoat()
{
	if (AOuterSea* Sea = GetSea())
	{
		// Сцената е в сантиметри. Дълбочината се държи сама.
		Sea->SetBoat(FTransform(FRotator(0.0, Voyage.Boat.Yaw, 0.0), FVector(Voyage.Boat.Place * 100.0, 0.0)));
		Sea->SetSpeed(Voyage.Boat.Speed);
	}
}

void AHelmConsole::UpdateVoyage(float DeltaTime)
{
	const int32 Hits = Voyage.GetHits(), Returns = Voyage.GetReturns();
	Voyage.Step(DeltaTime);
	ConfirmLeft = FMath::Max(0.f, ConfirmLeft - DeltaTime);
	SendBoat();
	if (Voyage.GetHits() != Hits)
	{
		const FVector Way = GetActorForwardVector() * -900.0;
		UGameplayStatics::PlaySoundAtLocation(this, HitSound, GetActorLocation() + Way, 2.f);
		if (ANereyCharacter* Hero = GetHero())
		{
			Hero->Shake(4.f);
		}
		if (AOuterSea* Sea = GetSea())
		{
			Sea->StrikeRock(Voyage.GetHitPlace() * 100.0);
		}
		if (Screen)
		{
			Screen->Disturb(0.35f);
		}
		ReportResult(EPuzzleResult::Wrong);
	}
	if (Voyage.GetReturns() != Returns)
	{
		UGameplayStatics::PlaySoundAtLocation(this, WarningSound, StatusScreen->GetComponentLocation());
	}
}

void AHelmConsole::UpdateHull(float DeltaTime)
{
	const double Share = Voyage.Boat.Speed / FBoatMotion::Speeds[static_cast<int32>(EBoatSpeed::Full)];
	if (ANereyCharacter* Hero = GetHero())
	{
		Hero->SetRumble(Share);
	}
	const double Turn = Voyage.Boat.GetTurnShare();
	if (UHullSubsystem* Hull = GetWorld()->GetSubsystem<UHullSubsystem>())
	{
		// Преди загадка 8 наклонът е на баластния пулт.
		if (IsSolved() || GetWorld()->GetSubsystem<UStorySubsystem>()->GetProgress() >= PuzzleNumber - 1)
		{
			// Навътре в завоя: при десен завой десният борд слиза.
			Hull->SetTarget(FVector2D(0.0, -LeanAngle * Turn));
		}
	}
	CreakTime -= DeltaTime;
	if (FMath::Abs(Turn) > 0.35 && CreakTime <= 0.f && !CreakSounds.IsEmpty())
	{
		CreakTime = FMath::FRandRange(3.5f, 7.f);
		UGameplayStatics::PlaySoundAtLocation(this, CreakSounds[FMath::RandRange(0, CreakSounds.Num() - 1)], GetActorLocation() + FVector(FMath::FRandRange(-500.0, 0.0), FMath::FRandRange(-240.0, 240.0), 200.0), 0.7f, FMath::FRandRange(0.9f, 1.05f));
	}
	if (EngineLoop->GetSound())
	{
		if (Voyage.IsMoving() != EngineLoop->IsPlaying())
		{
			Voyage.IsMoving() ? EngineLoop->Play() : EngineLoop->Stop();
		}
		EngineLoop->SetVolumeMultiplier(0.15f + 0.85f * Share);
		EngineLoop->SetPitchMultiplier(0.6f + 0.55f * Share);
	}
}

void AHelmConsole::UpdateSonar(float DeltaTime)
{
	const UHintSubsystem* Hints = GetWorld()->GetSubsystem<UHintSubsystem>();
	bPathShown |= Hints && Hints->GetStep() == UHintSubsystem::EStep::SteerAway && Hints->GetShown() == FHintRule::LevelCount;

	PingAge += DeltaTime;
	DrawTime += DeltaTime;
	const ANereyCharacter* Hero = GetHero();
	const bool bNear = Hero && FVector::Dist(Hero->GetActorLocation(), GetActorLocation()) < SonarWatchDistance && FMath::Abs(Hero->GetActorLocation().Z - GetActorLocation().Z) < 160.0;
	if (PingAge >= FVoyage::PingTime)
	{
		PingAge = FMath::Fmod(PingAge, static_cast<float>(FVoyage::PingTime));
		Sonar.Ping(Voyage);
		if (bNear)
		{
			UGameplayStatics::PlaySoundAtLocation(this, PingSound, SonarGlass->GetComponentLocation(), 0.35f, 0.8f);
		}
	}
	if (DrawTime >= SonarDrawStep && (bNear || Sonar.Pixels.IsEmpty()))
	{
		DrawTime = 0.f;
		Sonar.Draw(PingAge, bPathShown);
		UploadSonar();
	}
}

void AHelmConsole::UploadSonar()
{
	if (!SonarTexture || !SonarTexture->GetResource())
	{
		return;
	}
	// Рисуващата нишка чете по-късно, затова получава свое копие и сама го изтрива.
	constexpr int32 Bytes = FSonarPicture::Size * FSonarPicture::Size * sizeof(FColor);
	uint8* Copy = new uint8[Bytes];
	FMemory::Memcpy(Copy, Sonar.Pixels.GetData(), Bytes);
	FUpdateTextureRegion2D* Region = new FUpdateTextureRegion2D(0, 0, 0, 0, FSonarPicture::Size, FSonarPicture::Size);
	SonarTexture->UpdateTextureRegions(0, 1, Region, FSonarPicture::Size * sizeof(FColor), sizeof(FColor), Copy, [](uint8* Data, const FUpdateTextureRegion2D* Regions)
	{
		delete[] Data;
		delete Regions;
	});
}

void AHelmConsole::UpdateLook(float DeltaTime)
{
	const bool bLocked = Voyage.GetState() == EVoyageState::Locked;
	const bool bFar = GetDistanceKm() >= FStoryRules::SafeDistanceKm;
	ShowHelmText(*DistanceScreen, GetDistanceText(), bFar ? HelmGreen : HelmAmber);
	ShowHelmText(*SpeedScreen, FText::Format(LOCTEXT("SpeedShown", "ХОД: {0}\n{1} м/с"), GetSpeedName(Voyage.Lever), FMath::RoundToInt32(Voyage.Boat.Speed)), HelmAmber);
	ShowHelmText(*WheelScreen, FText::Format(LOCTEXT("WheelShown", "ЩУРВАЛ:\n{0}"), GetWheelName(Voyage.Wheel)), HelmAmber);
	ShowHelmText(*StatusScreen, GetStatusText(), Voyage.CanSteer() && !IsConfirming() ? (bFar ? HelmGreen : HelmAmber) : bLocked && bFar ? HelmGreen : HelmRed);

	WheelShown = FMath::FInterpTo(WheelShown, static_cast<float>(Voyage.Wheel), DeltaTime, 5.f);
	SpeedShown = FMath::FInterpTo(SpeedShown, static_cast<float>(Voyage.Lever), DeltaTime, 7.f);
	LockShown = FMath::FInterpConstantTo(LockShown, bLocked ? 1.f : IsConfirming() ? 0.35f : 0.f, DeltaTime, 2.f);
	// Надясно за гледащия е по часовниковата стрелка.
	WheelPivot->SetRelativeRotation(FRotator(0.0, 0.0, -WheelStep * WheelShown));
	SpeedPivot->SetRelativeRotation(FRotator(SpeedAngle * (SpeedShown - 1.5f), 0.0, 0.0));
	LockPivot->SetRelativeRotation(FRotator(-LockAngle * LockShown, 0.0, 0.0));
	if (AOuterSea* Sea = GetSea(); Sea && Screen->IsLive() && (Sea->GetCamera() == EOuterCamera::Deck || Sea->GetCamera() == EOuterCamera::Sea))
	{
		// Долу последно е гледана камера от загадка 7.
		Sea->SetCamera(EOuterCamera::Bow);
	}
}

void AHelmConsole::SaveState(FActorRecord& Record) const
{
	const FBoatMotion& Boat = Voyage.Boat;
	Record.Numbers = { Voyage.GetState() == EVoyageState::Locked ? 1 : 0, FMath::FloorToInt32(LockedKm * 100000.0), FMath::RoundToInt32(Boat.Place.X * 100.0), FMath::RoundToInt32(Boat.Place.Y * 100.0),
		FMath::RoundToInt32(Boat.Yaw * 100.0), bPathShown ? 1 : 0 };
}

void AHelmConsole::LoadState(const FActorRecord& Record)
{
	const TArray<int32>& N = Record.Numbers;
	if (N.Num() != 6)
	{
		return;
	}
	Voyage = FVoyage();
	LockedKm = N[1] / 100000.0;
	bPathShown = N[5] != 0;
	PlaceBoat(FVector2D(N[2], N[3]) / 100.0, N[4] / 100.0);
	if (N[0] != 0)
	{
		Voyage.Lock();
	}
	Sonar.Ping(Voyage);
	UpdateLook(0.f);
}

void AHelmConsole::HandleRestored()
{
	Voyage.Lock();
	ConfirmLeft = 0.f;
	LockShown = 1.f;
	if (const ANereyCharacter* Hero = GetHero())
	{
		Hero->GetWatch()->SetMessage(GetDoneText());
	}
	UpdateLook(0.f);
}

void AHelmConsole::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	UpdateVoyage(DeltaTime);
	UpdateHull(DeltaTime);
	UpdateSonar(DeltaTime);
	UpdateLook(DeltaTime);
}

#undef LOCTEXT_NAMESPACE
