#include "Player/NereyCharacter.h"

#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/SpotLightComponent.h"
#include "Core/HintSubsystem.h"
#include "Core/HullSubsystem.h"
#include "Core/NereyGameMode.h"
#include "Core/NereySave.h"
#include "Core/NereyUserSettings.h"
#include "EngineUtils.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "InputAction.h"
#include "InputMappingContext.h"
#include "InputModifiers.h"
#include "Interaction/InteractionComponent.h"
#include "Inventory/InventoryComponent.h"
#include "Inventory/ItemDefinition.h"
#include "Kismet/GameplayStatics.h"
#include "Player/HeldItemComponent.h"
#include "Player/NereyPlayerController.h"
#include "Player/OtherHandComponent.h"
#include "Player/WristWatchComponent.h"
#include "TimerManager.h"
#include "World/AlarmSpeaker.h"

#define LOCTEXT_NAMESPACE "Nerey"

namespace
{
	// Очите са на 165 см от пода: капсулата е висока 176 см.
	constexpr float CapsuleHalfHeight = 88.f;
	const FVector StandingEyes(0.0, 0.0, 77.0);
	constexpr float FlashlightPower = 14.f;
	/** По-дълбоко от една палуба: тук няма откъде да се падне нарочно. */
	constexpr double FallLimit = 450.0;
	/** Докато ръката е пред очите, лъчът е отклонен: иначе отблизо кожата прегаря. */
	constexpr float FlashlightWatchShare = 0.08f;
	/** Предмет отблизо е още по-близо до фенера. */
	constexpr float FlashlightCloseShare = 0.010f;
	/** Къде е фенерът спрямо очите: обикновено, когато дясната ръка носи предмет и когато го гледа отблизо. */
	const FVector FlashlightPlace(5.0, 9.0, -9.0);
	const FVector FlashlightHoldPlace(5.0, 0.0, -9.0);
	const FVector FlashlightClosePlace(5.0, 0.0, -4.0);

	/** Ключов кадър от събуждането: къде е главата и колко са отворени очите. */
	struct FWakeKey
	{
		float Time;
		FVector Head;
		FRotator Tilt;
		float Eyes;
	};

	// Времената са части от WakeUpDuration.
	const FWakeKey WakeKeys[] =
	{
		{ 0.00f, FVector(0.0, 0.0, -70.0), FRotator(12.0, 0.0, 78.0), 0.0f },
		{ 0.22f, FVector(0.0, 0.0, -70.0), FRotator(12.0, 0.0, 78.0), 0.0f },
		{ 0.28f, FVector(0.0, 0.0, -70.0), FRotator(12.0, 0.0, 78.0), 0.35f },
		{ 0.33f, FVector(0.0, 0.0, -70.0), FRotator(10.0, 2.0, 76.0), 0.0f },
		{ 0.42f, FVector(0.0, 0.0, -69.0), FRotator(8.0, 4.0, 74.0), 0.65f },
		{ 0.46f, FVector(0.0, 0.0, -69.0), FRotator(8.0, 4.0, 74.0), 0.1f },
		{ 0.54f, FVector(0.0, 0.0, -66.0), FRotator(4.0, 0.0, 62.0), 1.0f },
		{ 0.70f, FVector(5.0, 0.0, -30.0), FRotator(-28.0, -8.0, 22.0), 1.0f },
		{ 0.80f, FVector(8.0, 0.0, -18.0), FRotator(-22.0, 6.0, 8.0), 1.0f },
		{ 0.94f, FVector(2.0, 0.0, 70.0), FRotator(-6.0, 0.0, -3.0), 1.0f },
		{ 1.00f, StandingEyes, FRotator::ZeroRotator, 1.0f },
	};
}

ANereyCharacter::ANereyCharacter()
{
	PrimaryActorTick.bCanEverTick = true;
	GetCapsuleComponent()->InitCapsuleSize(28.f, CapsuleHalfHeight);
	bUseControllerRotationYaw = true;

	UCharacterMovementComponent* Movement = GetCharacterMovement();
	Movement->MaxWalkSpeed = 210.f;
	Movement->MaxAcceleration = 900.f;
	Movement->BrakingDecelerationWalking = 1100.f;
	Movement->MaxStepHeight = 25.f;
	// По стълба се върви със същата скорост, а не по-бързо.
	Movement->bMaintainHorizontalGroundVelocity = false;

	Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
	Camera->SetupAttachment(GetCapsuleComponent());
	Camera->SetRelativeLocation(StandingEyes);
	Camera->SetFieldOfView(ViewAngle);

	Flashlight = CreateDefaultSubobject<USpotLightComponent>(TEXT("Flashlight"));
	Flashlight->SetupAttachment(Camera);
	Flashlight->SetRelativeLocation(FlashlightPlace);
	Flashlight->SetIntensityUnits(ELightUnits::Candelas);
	Flashlight->SetIntensity(FlashlightPower);
	Flashlight->SetLightColor(FLinearColor(1.f, 0.95f, 0.85f));
	Flashlight->SetInnerConeAngle(1.f);
	Flashlight->SetOuterConeAngle(36.f);
	Flashlight->SetAttenuationRadius(1500.f);
	Flashlight->SetSourceRadius(1.5f);
	Flashlight->SetVolumetricScatteringIntensity(0.25f);
	Flashlight->SetVisibility(false);

	Watch = CreateDefaultSubobject<UWristWatchComponent>(TEXT("Watch"));
	Watch->SetupAttachment(Camera);

	HeldItem = CreateDefaultSubobject<UHeldItemComponent>(TEXT("HeldItem"));
	HeldItem->SetupAttachment(Camera);

	OtherHand = CreateDefaultSubobject<UOtherHandComponent>(TEXT("OtherHand"));
	OtherHand->SetupAttachment(Camera);

	Interaction = CreateDefaultSubobject<UInteractionComponent>(TEXT("Interaction"));
	Inventory = CreateDefaultSubobject<UInventoryComponent>(TEXT("Inventory"));
}

void ANereyCharacter::BeginPlay()
{
	Super::BeginPlay();
	Camera->bUsePawnControlRotation = false;
	Inventory->OnSelected.AddUObject(this, &ANereyCharacter::HandleSelected);
	UpdateWakeUp(0.f);
}

void ANereyCharacter::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	if (!bAwake)
	{
		UpdateWakeUp(DeltaTime);
	}
	else
	{
		UpdateSteps(DeltaTime);
		UpdateHands();
		UpdateGaze();
		UpdateNote(DeltaTime);
		UpdateShake(DeltaTime);
		UpdateSafePlace(DeltaTime);
	}
}

void ANereyCharacter::UpdateSafePlace(float DeltaTime)
{
	// Предпазна мрежа: ако играчът някак излезе от нивото, връща се там, където е стоял.
	const FVector Place = GetActorLocation();
	if (GetCharacterMovement()->IsMovingOnGround())
	{
		SafeTime -= DeltaTime;
		if (!bHasSafePlace || SafeTime <= 0.f)
		{
			SafePlaces[1] = bHasSafePlace ? SafePlaces[0] : Place;
			SafePlaces[0] = Place;
			SafeTime = 1.f;
			bHasSafePlace = true;
		}
	}
	else if (bHasSafePlace && Place.Z < SafePlaces[1].Z - FallLimit)
	{
		GetCharacterMovement()->StopMovementImmediately();
		SetActorLocation(SafePlaces[1], false, nullptr, ETeleportType::TeleportPhysics);
	}
}

void ANereyCharacter::Shake(float Seconds)
{
	ShakeTime = ShakeDuration = FMath::Max(Seconds, 0.1f);
}

void ANereyCharacter::UpdateShake(float DeltaTime)
{
	if (Rumble > 0.f)
	{
		// Толкова дребна, че мерникът не мърда забележимо. „Намалено тресене“ почти я спира.
		RumbleTime = FMath::Fmod(RumbleTime + DeltaTime, 100.f);
		const float Force = Rumble * RumbleAngle * UNereyUserSettings::GetFlashShare();
		Camera->AddLocalRotation(FRotator(FMath::PerlinNoise1D(RumbleTime * 17.f) * Force * 2.f, 0.f, FMath::PerlinNoise1D(RumbleTime * 13.f + 50.f) * Force * 2.f));
	}
	if (ShakeTime <= 0.f)
	{
		return;
	}
	ShakeTime = FMath::Max(0.f, ShakeTime - DeltaTime);
	// Само камерата: мерникът и ходенето остават там, където ги е насочил играчът.
	const float Power = FMath::Square(ShakeTime / ShakeDuration) * UNereyUserSettings::GetFlashShare();
	const float Time = (ShakeDuration - ShakeTime) * 14.f;
	const auto Noise = [Power, Time](float Row) { return FMath::PerlinNoise2D(FVector2D(Time, Row)) * Power; };
	Camera->AddLocalRotation(FRotator(Noise(3.7f) * ShakeAngle * 2.f, Noise(11.3f) * ShakeAngle * 1.5f, Noise(23.9f) * ShakeAngle * 2.f));
	Camera->SetRelativeLocation(StandingEyes + FVector(0.0, Noise(31.1f), Noise(47.7f)) * 3.0);
}

void ANereyCharacter::UpdateHands()
{
	Watch->SetOtherHandUp(HeldItem->GetRaise() > 0.3f);
}

void ANereyCharacter::ShowNote(const FText& Text, float Seconds)
{
	Note = Text;
	NoteTime = Seconds;
}

void ANereyCharacter::UpdateNote(float DeltaTime)
{
	if (NoteTime > 0.f && GetShownSubtitle().EqualTo(Note))
	{
		NoteTime -= DeltaTime;
		if (NoteTime <= 0.f)
		{
			Note = FText::GetEmpty();
		}
	}
}

const FText& ANereyCharacter::GetShownSubtitle() const
{
	if (!Subtitle.IsEmpty() && UNereyUserSettings::Get().bSubtitles)
	{
		return Subtitle;
	}
	// Бележката изчаква и докато предметът е отблизо, за да не закрива точно това, за което говори.
	return HeldItem->IsInspecting() ? FText::GetEmpty() : Note;
}

void ANereyCharacter::UpdateGaze()
{
	// Очите слизат към часовника и се съсредоточават върху него. После погледът се връща там, където е бил.
	const float Raise = Watch->GetRaise();
	const float Pitch = Controller ? FRotator::NormalizeAxis(Controller->GetControlRotation().Pitch) : 0.f;
	Camera->SetRelativeRotation(FRotator(FMath::Lerp(Pitch, FMath::Min(Pitch, 0.f) * 0.3f + WatchGazePitch, Raise), 0.f, 0.f));
	if (const UHullSubsystem* Hull = GetWorld()->GetSubsystem<UHullSubsystem>(); Hull && !Hull->GetTilt().IsNearlyZero())
	{
		// Героят стои по отвеса, а подводницата се накланя около него.
		Camera->SetWorldRotation(Hull->GetViewTurn() * Camera->GetComponentQuat());
	}
	const float Close = HeldItem->GetClose();
	Camera->SetFieldOfView(FMath::Lerp(FMath::Lerp(ViewAngle, WatchViewAngle, Raise), HeldItem->GetCloseViewAngle(), Close));
	Flashlight->SetIntensity(FlashlightPower * FMath::Lerp(FMath::Lerp(1.f, FlashlightWatchShare, Raise), FlashlightCloseShare, Close));
	Flashlight->SetRelativeLocation(FMath::Lerp(FMath::Lerp(FlashlightPlace, FlashlightHoldPlace, HeldItem->GetRaise()), FlashlightClosePlace, Close));
}

void ANereyCharacter::UpdateSteps(float DeltaTime)
{
	const float Speed = GetVelocity().Size2D();
	if (Speed < 20.f || !GetCharacterMovement()->IsMovingOnGround())
	{
		// След спиране първата крачка се чува по-скоро.
		StepDistance = StepLength * 0.6f;
		return;
	}
	StepDistance += Speed * DeltaTime;
	const AActor* Floor = GetCharacterMovement()->CurrentFloor.HitResult.GetActor();
	const TArray<TObjectPtr<USoundBase>>& Sounds = Floor && Floor->ActorHasTag(TEXT("SoftFloor")) && !SoftStepSounds.IsEmpty() ? SoftStepSounds : StepSounds;
	if (StepDistance >= StepLength && !Sounds.IsEmpty())
	{
		StepDistance -= StepLength;
		++StepCount;
		// Без два еднакви звука един след друг.
		LastStep = (LastStep + FMath::RandRange(1, FMath::Max(1, Sounds.Num() - 1)) + Sounds.Num()) % Sounds.Num();
		UGameplayStatics::PlaySound2D(this, Sounds[LastStep], FMath::FRandRange(0.7f, 0.95f), FMath::FRandRange(0.88f, 1.02f));
	}
}

void ANereyCharacter::UpdateWakeUp(float DeltaTime)
{
	WakeUpTime += DeltaTime;
	const float Alpha = FMath::Clamp(WakeUpTime / WakeUpDuration, 0.f, 1.f);

	int32 Next = 1;
	while (Next < UE_ARRAY_COUNT(WakeKeys) - 1 && WakeKeys[Next].Time < Alpha)
	{
		++Next;
	}
	const FWakeKey& From = WakeKeys[Next - 1];
	const FWakeKey& To = WakeKeys[Next];
	const float Step = FMath::SmoothStep(From.Time, To.Time, Alpha);

	Camera->SetRelativeLocation(FMath::Lerp(From.Head, To.Head, Step));
	Camera->SetRelativeRotation(FMath::Lerp(From.Tilt, To.Tilt, Step));
	EyeOpenness = FMath::Lerp(From.Eyes, To.Eyes, Step);

	for (AAlarmSpeaker* Alarm : TActorRange<AAlarmSpeaker>(GetWorld()))
	{
		Alarm->SetClarity(Alpha);
	}
	if (Alpha >= 1.f)
	{
		FinishWakeUp();
	}
}

void ANereyCharacter::FinishWakeUp()
{
	bAwake = true;
	if (Controller)
	{
		Controller->SetControlRotation(FRotator(0.0, GetActorRotation().Yaw, 0.0));
	}
	UpdateGaze();
	Interaction->SetInteractionEnabled(true);

	if (ANereyGameMode* GameMode = GetWorld()->GetAuthGameMode<ANereyGameMode>())
	{
		GameMode->BeginGame();
		Watch->ShowMessage(ANereyGameMode::GetCerberusMessage());
	}
	// След таймера: силата на алармата зависи от него.
	for (AAlarmSpeaker* Alarm : TActorRange<AAlarmSpeaker>(GetWorld()))
	{
		Alarm->SettleDown();
	}
	ShowHint(LOCTEXT("HintWatch", "Tab: часовник"), 8.f);
}

void ANereyCharacter::SaveTo(UNereySave& Save) const
{
	Save.Place = GetActorLocation();
	Save.View = GetControlRotation();
	Save.bHasFlashlight = bHasFlashlight;
	Save.bFlashlightOn = IsFlashlightOn();
	Save.RememberedCode = Watch->GetRememberedCode();
	Save.SelectedItem = Inventory->GetSelectedIndex();
	Save.HeldBefore = HeldItem->HeldBefore;
	for (const UItemDefinition* Item : Inventory->GetItems())
	{
		Save.Items.Add(FSoftObjectPath(Item));
	}
}

void ANereyCharacter::RestoreFrom(const UNereySave& Save)
{
	bAwake = true;
	EyeOpenness = 1.f;
	Camera->SetRelativeLocation(StandingEyes);
	SetActorLocation(Save.Place, false, nullptr, ETeleportType::TeleportPhysics);
	if (Controller)
	{
		Controller->SetControlRotation(Save.View);
	}
	bHasFlashlight = Save.bHasFlashlight;
	Flashlight->SetVisibility(Save.bFlashlightOn);
	for (const FSoftObjectPath& Path : Save.Items)
	{
		Inventory->Add(Cast<UItemDefinition>(Path.TryLoad()));
	}
	Inventory->Select(Save.SelectedItem);
	HeldItem->HeldBefore = Save.HeldBefore;
	// Играта продължава с празни ръце.
	HeldItem->PutAway();
	Watch->SetMessage(ANereyGameMode::GetCerberusMessage());
	Watch->RememberCode(Save.RememberedCode);
	UpdateGaze();
	Interaction->SetInteractionEnabled(true);
}

void ANereyCharacter::SetCinematic(bool bOn)
{
	bCinematic = bOn;
	Interaction->SetInteractionEnabled(!bOn);
	if (bOn)
	{
		HeldItem->PutAway();
		Flashlight->SetVisibility(false);
	}
}

void ANereyCharacter::AskForHint()
{
	if (bAwake && !bCinematic && !IsReading())
	{
		GetWorld()->GetSubsystem<UHintSubsystem>()->Ask(Watch->IsShowingHint());
		Watch->ShowHint();
	}
}

void ANereyCharacter::ReceiveItem(UItemDefinition* Item)
{
	if (!Item)
	{
		return;
	}
	if (Item->Kind == FlashlightKind)
	{
		bHasFlashlight = true;
		ShowHint(LOCTEXT("HintFlashlight", "F: фенер"), 6.f);
		return;
	}
	Inventory->Add(Item);
	if (UHeldItemComponent::CanHold(Item))
	{
		Inventory->Select(Inventory->GetItems().Num() - 1);
		HeldItem->Hold(Item);
		return;
	}
	if (ANereyPlayerController* Reader = GetController<ANereyPlayerController>(); Reader && !Item->Document.IsEmpty())
	{
		Inventory->Select(Inventory->GetItems().Num() - 1);
		Reader->ReadSelected();
		ShowHint(LOCTEXT("HintRead", "I: инвентар. Там бележката може да се прочете пак."), 12.f);
		return;
	}
	if (Inventory->GetItems().Num() == 1)
	{
		ShowHint(LOCTEXT("HintInventory", "I: инвентар"), 6.f);
	}
	if (Inventory->GetItems().Num() == 2)
	{
		ShowHint(LOCTEXT("HintWheel", "Колелце на мишката: избор на предмет"), 6.f);
	}
}

void ANereyCharacter::RememberCode(const FString& Code)
{
	Watch->RememberCode(Code);
	ShowHint(FText::Format(LOCTEXT("HintCode", "Tab: часовникът запомни кода {0}"), FText::FromString(Code)), 10.f);
}

bool ANereyCharacter::IsFlashlightOn() const
{
	return Flashlight->IsVisible();
}

void ANereyCharacter::ShowHint(const FText& Text, float Seconds)
{
	Hint = Text;
	GetWorldTimerManager().SetTimer(HintTimer, FTimerDelegate::CreateWeakLambda(this, [this] { Hint = FText::GetEmpty(); }), Seconds, false);
}

void ANereyCharacter::CreateInput()
{
	if (InputMapping)
	{
		return;
	}
	InputMapping = NewObject<UInputMappingContext>(this);

	const auto MakeAction = [this](FName Name, EInputActionValueType Type)
	{
		// Собственик е InputMapping: в героя вече има части със същите имена.
		UInputAction* Action = NewObject<UInputAction>(InputMapping, Name);
		Action->ValueType = Type;
		InputActions.Add(Name, Action);
		return Action;
	};

	// X е надясно, Y е напред.
	UInputAction* MoveAction = MakeAction(TEXT("Move"), EInputActionValueType::Axis2D);
	const auto MapMove = [this, MoveAction](const FKey& Key, bool bForwardAxis, bool bNegative)
	{
		FEnhancedActionKeyMapping& Mapping = InputMapping->MapKey(MoveAction, Key);
		if (bForwardAxis)
		{
			Mapping.Modifiers.Add(NewObject<UInputModifierSwizzleAxis>(InputMapping));
		}
		if (bNegative)
		{
			Mapping.Modifiers.Add(NewObject<UInputModifierNegate>(InputMapping));
		}
	};
	MapMove(EKeys::W, true, false);
	MapMove(EKeys::S, true, true);
	MapMove(EKeys::D, false, false);
	MapMove(EKeys::A, false, true);

	InputMapping->MapKey(MakeAction(TEXT("Look"), EInputActionValueType::Axis2D), EKeys::Mouse2D);
	InputMapping->MapKey(MakeAction(TEXT("Scroll"), EInputActionValueType::Axis1D), EKeys::MouseWheelAxis);
	InputMapping->MapKey(MakeAction(TEXT("Use"), EInputActionValueType::Boolean), EKeys::E);
	InputMapping->MapKey(MakeAction(TEXT("Flashlight"), EInputActionValueType::Boolean), EKeys::F);
	InputMapping->MapKey(MakeAction(TEXT("Watch"), EInputActionValueType::Boolean), EKeys::Tab);
	InputMapping->MapKey(MakeAction(TEXT("AskHint"), EInputActionValueType::Boolean), EKeys::H);
	InputMapping->MapKey(MakeAction(TEXT("Read"), EInputActionValueType::Boolean), EKeys::R);
	InputMapping->MapKey(MakeAction(TEXT("Inspect"), EInputActionValueType::Boolean), EKeys::RightMouseButton);
}

void ANereyCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);
	CreateInput();

	const APlayerController* PlayerController = GetController<APlayerController>();
	if (auto* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(PlayerController ? PlayerController->GetLocalPlayer() : nullptr))
	{
		Subsystem->AddMappingContext(InputMapping, 0);
	}

	UEnhancedInputComponent* Input = CastChecked<UEnhancedInputComponent>(PlayerInputComponent);
	Input->BindAction(InputActions[TEXT("Move")], ETriggerEvent::Triggered, this, &ANereyCharacter::Move);
	Input->BindAction(InputActions[TEXT("Look")], ETriggerEvent::Triggered, this, &ANereyCharacter::Look);
	Input->BindAction(InputActions[TEXT("Scroll")], ETriggerEvent::Triggered, this, &ANereyCharacter::ScrollInventory);
	Input->BindAction(InputActions[TEXT("Use")], ETriggerEvent::Started, this, &ANereyCharacter::Interact);
	// Ключовете на ракетния пулт се държат: както при десния бутон, няма какво да заседне.
	Input->BindAction(InputActions[TEXT("Use")], ETriggerEvent::Triggered, this, &ANereyCharacter::HoldUse);
	Input->BindAction(InputActions[TEXT("Flashlight")], ETriggerEvent::Started, this, &ANereyCharacter::ToggleFlashlight);
	Input->BindAction(InputActions[TEXT("Watch")], ETriggerEvent::Started, this, &ANereyCharacter::ToggleWatch);
	Input->BindAction(InputActions[TEXT("AskHint")], ETriggerEvent::Started, this, &ANereyCharacter::AskForHint);
	Input->BindAction(InputActions[TEXT("Read")], ETriggerEvent::Started, this, &ANereyCharacter::ReadSelected);
	// Triggered идва на всеки кадър, докато бутонът е натиснат: няма какво да заседне при пауза.
	Input->BindAction(InputActions[TEXT("Inspect")], ETriggerEvent::Triggered, this, &ANereyCharacter::Inspect);
}

void ANereyCharacter::Move(const FInputActionValue& Value)
{
	if (bAwake)
	{
		const FVector2D Direction = Value.Get<FVector2D>();
		AddMovementInput(GetActorForwardVector(), Direction.Y);
		AddMovementInput(GetActorRightVector(), Direction.X);
	}
}

void ANereyCharacter::Look(const FInputActionValue& Value)
{
	APlayerController* PlayerController = GetController<APlayerController>();
	if (bAwake && PlayerController && !PlayerController->IsLookInputIgnored())
	{
		const FVector2D Delta = Value.Get<FVector2D>() * MouseSensitivity * UNereyUserSettings::Get().MouseSpeed;
		if (HeldItem->IsInspecting())
		{
			HeldItem->AddTilt(Delta);
			return;
		}
		FRotator Rotation = PlayerController->GetControlRotation();
		Rotation.Yaw += Delta.X;
		Rotation.Pitch = FMath::Clamp(FRotator::NormalizeAxis(Rotation.Pitch + Delta.Y), -80.0, 80.0);
		PlayerController->SetControlRotation(Rotation);
	}
}

void ANereyCharacter::ScrollInventory(const FInputActionValue& Value)
{
	const float Direction = Value.Get<float>();
	if (bAwake && !bCinematic && !IsReading() && Direction != 0.f)
	{
		Inventory->CycleSelection(Direction > 0.f ? -1 : 1);
	}
}

void ANereyCharacter::Interact()
{
	if (bCinematic)
	{
		return;
	}
	if (IsReading())
	{
		GetController<ANereyPlayerController>()->CloseDocument();
		return;
	}
	if (ANereyPlayerController* Reader = GetController<ANereyPlayerController>(); Reader && Reader->GetInventoryPanel())
	{
		Reader->ReadSelected();
		return;
	}
	// Предметът се прибира само ако E не е за нещо друго: терминалът и таблото се ползват и с него в ръка.
	if (HeldItem->IsHolding() && !Interaction->GetFocusedPart())
	{
		HeldItem->PutAway();
		return;
	}
	Interaction->TryInteract();
}

void ANereyCharacter::Inspect()
{
	HeldItem->Inspect();
}

void ANereyCharacter::HandleSelected()
{
	HeldItem->Hold(Inventory->GetSelected());
}

bool ANereyCharacter::IsReading() const
{
	const ANereyPlayerController* Reader = GetController<ANereyPlayerController>();
	return Reader && Reader->GetDocument();
}

void ANereyCharacter::ReadSelected()
{
	ANereyPlayerController* Reader = GetController<ANereyPlayerController>();
	if (!bAwake || bCinematic || !Reader)
	{
		return;
	}
	if (IsReading())
	{
		Reader->CloseDocument();
		return;
	}
	if (HeldItem->IsHolding() && !Reader->GetInventoryPanel())
	{
		HeldItem->PutAway();
		return;
	}
	Reader->ReadSelected();
}

void ANereyCharacter::ToggleFlashlight()
{
	if (bAwake && !bCinematic && bHasFlashlight)
	{
		Flashlight->ToggleVisibility();
		UGameplayStatics::PlaySound2D(this, FlashlightSound);
	}
}

void ANereyCharacter::ToggleWatch()
{
	if (bAwake && !bCinematic)
	{
		Watch->Toggle();
	}
}

#undef LOCTEXT_NAMESPACE
