#include "Player/WristWatchComponent.h"

#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextBlock.h"
#include "Components/WidgetComponent.h"
#include "Core/CountdownSubsystem.h"
#include "Core/HintSubsystem.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Player/ArmRigComponent.h"
#include "Player/GripPose.h"
#include "World/AlarmSpeaker.h"

#define LOCTEXT_NAMESPACE "Nerey"

namespace
{
	const FVector2D ScreenPixels(600.0, 344.0);
	constexpr float ScreenWidthCm = 4.92f;
	/** Вдигането трае около 0.75 секунди, свалянето е малко по-бързо. */
	constexpr float RaiseSpeed = 1.35f;
	constexpr float LowerSpeed = 1.7f;

	/** Ръката посяга за 0.4 секунди и се прибира за половин. */
	constexpr float GrabSpeed = 2.5f;
	constexpr float LetGoSpeed = 2.f;
	/** Колко точки по височина остават за съобщението под времето. */
	constexpr float MessageWidth = 576.f;
	constexpr float MessageHeight = 150.f;
	/** Къс текст като кода е едър, дългите подсказки са по-дребни. */
	constexpr float MessageFonts[] = { 38.f, 32.f, 28.f, 25.f, 22.f, 19.f };

	const FLinearColor ScreenAmber(1.f, 0.56f, 0.16f);
	const FLinearColor ScreenPale(1.f, 0.72f, 0.36f);
	const FLinearColor ScreenRed(1.f, 0.045f, 0.02f);
	const FLinearColor ScreenPink(1.f, 0.30f, 0.17f);
}

void UWatchWidget::SetContent(const FText& Time, const FText& Message, bool bUrgent)
{
	TimeText->SetText(Time);
	if (!bReady || bUrgent != bShownUrgent)
	{
		TimeText->SetColorAndOpacity(bUrgent ? ScreenRed : ScreenAmber);
		MessageText->SetColorAndOpacity(bUrgent ? ScreenPink : ScreenPale);
		bShownUrgent = bUrgent;
	}
	if (!bReady || !Message.EqualTo(ShownMessage))
	{
		ShownMessage = Message;
		MessageText->SetText(Message);
		MessageText->SetAutoWrapText(false);
		MessageText->SetWrapTextAt(MessageWidth);
		// Най-едрият шрифт, при който целият текст се побира.
		for (const float Size : MessageFonts)
		{
			FSlateFontInfo Font = MessageText->GetFont();
			Font.Size = Size;
			MessageText->SetFont(Font);
			MessageText->ForceLayoutPrepass();
			if (DoesMessageFit())
			{
				break;
			}
		}
	}
	bReady = true;
}

bool UWatchWidget::DoesMessageFit() const
{
	return MessageText->GetDesiredSize().Y <= MessageHeight && MessageText->GetDesiredSize().X <= MessageWidth + 1.f;
}

UWristWatchComponent::UWristWatchComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	// На пауза ръката не мърда, но екранът показва последното време (00:00 при загуба).
	PrimaryComponentTick.bTickEvenWhenPaused = true;
}

void UWristWatchComponent::BeginPlay()
{
	Super::BeginPlay();

	for (UStaticMesh* Mesh : Parts)
	{
		UStaticMeshComponent* Part = MakePart(Mesh, Mesh == Parts[0]);
		ArmPart = ArmPart ? ArmPart.Get() : Part;
		OldParts.Add(Part);
	}
	if (GloveMesh)
	{
		Glove = NewObject<UArmRigComponent>(GetOwner());
		Glove->SetupAttachment(this);
		Glove->SetSkinnedAssetAndUpdate(GloveMesh);
		Glove->SetLightingChannels(true, true, false);
		Glove->RegisterComponent();
		GloveWatchPart = MakePart(GloveWatch, false);
	}
	GripHandPart = MakePart(GripHands.IsEmpty() ? nullptr : GripHands[0], true);
	GripSleevePart = MakePart(GripSleeve, true);

	// Лицето на Widget Component е по +X, а трябва да гледа към камерата.
	Screen = NewObject<UWidgetComponent>(GetOwner());
	Screen->SetupAttachment(this);
	Screen->SetRelativeTransform(FTransform(FRotator(0.0, 180.0, 0.0), FVector::ZeroVector, FVector(ScreenWidthCm / ScreenPixels.X)));
	Screen->SetDrawSize(ScreenPixels);
	Screen->SetBlendMode(EWidgetBlendMode::Opaque);
	Screen->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Screen->SetCastShadow(false);
	Screen->SetWidgetClass(ScreenClass);
	Screen->PrimaryComponentTick.bTickEvenWhenPaused = true;
	Screen->RegisterComponent();

	// Екранът огрява ръката и корпуса на часовника.
	Glow = MakeGlow(GlowIntensity);
	Glow->SetLightingChannels(false, true, false);
	if (Glove)
	{
		// Точка до самия екран прегаря кожата до него, а пръстите остават тъмни. Затова светлината е широка и по-далеч.
		Glow->SetIntensity(GlowIntensity * 0.12f);
		GloveGlow = MakeGlow(GloveGlowIntensity);
		GloveGlow->SetRelativeLocation(FVector(-15.0, 7.0, 7.0));
		GloveGlow->SetAttenuationRadius(60.f);
		GloveGlow->SetSourceRadius(4.f);
		GloveGlow->SetLightingChannels(false, true, false);
	}
	CaseGlow = MakeGlow(GlowIntensity * 0.12f);
	CaseGlow->SetLightingChannels(false, false, true);

	SetRelativeScale3D(FVector(ViewShare));
	UpdatePose(0.f);
	SetPartsVisible(false);
}

UStaticMeshComponent* UWristWatchComponent::MakePart(UStaticMesh* Mesh, bool bLit)
{
	UStaticMeshComponent* Part = NewObject<UStaticMeshComponent>(GetOwner());
	Part->SetupAttachment(this);
	Part->SetStaticMesh(Mesh);
	Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Part->SetCastShadow(false);
	// Рамката е до самия екран и той я огрява едва-едва, а ръката свети по-силно. Затова всяка е с нейна светлина.
	Part->SetLightingChannels(true, bLit, !bLit);
	Part->RegisterComponent();
	return Part;
}

void UWristWatchComponent::Grab(USceneComponent* Handle, const FVector& Offset)
{
	if (Handle && GripHandle != Handle)
	{
		// От един лост на друг ръката пуска и посяга наново, но без да се прибира цялата.
		GripAlpha = FMath::Min(GripAlpha, 0.45f);
		GripHandle = Handle;
		GripOffset = Offset;
		bRaised = false;
	}
}

FVector UWristWatchComponent::GetReachPoint(float Along) const
{
	const FTransform& Arm = GripSleevePart->GetComponentTransform();
	return Along < FGripPose::GetCenter().Y ? GetComponentTransform().TransformPosition(FGripPose::GetCenter() - FVector(3.0, Along, 0.0)) : Arm.TransformPosition(FVector(FGripPose::GetCenter().X - 3.5, FGripPose::GetCenter().Y - Along, 0.0));
}

void UWristWatchComponent::UpdateGrip(float DeltaTime)
{
	if (bRaised)
	{
		Release();
	}
	const bool bWanted = GripHandle.IsValid() && RaiseAlpha <= 0.f && !bOtherHandUp;
	const float Before = GripAlpha;
	GripAlpha = FMath::FInterpConstantTo(GripAlpha, bWanted ? 1.f : 0.f, DeltaTime, bWanted ? GrabSpeed : LetGoSpeed);
	if (GripAlpha <= 0.f)
	{
		if (Before > 0.f)
		{
			SetRelativeScale3D(FVector(ViewShare));
			SetPartsVisible(false);
		}
		return;
	}
	if (Before <= 0.f)
	{
		SetPartsVisible(true);
		SetWorldScale3D(FVector::OneVector);
	}
	if (const USceneComponent* Handle = GripHandle.Get())
	{
		const FVector Place = Handle->GetComponentTransform().TransformPosition(GripOffset);
		// При смяна на лоста ръката минава плавно до новия.
		GripPlace = Before <= 0.f || GripAlpha >= 1.f ? Place : FMath::VInterpTo(GripPlace, Place, DeltaTime, 16.f);
		GripAxis = Handle->GetRightVector();
	}

	const USceneComponent* Eyes = GetAttachParent();
	const FGripPose Pose = FGripPose::Hold(Eyes ? Eyes->GetComponentLocation() : GripPlace, Eyes ? Eyes->GetComponentRotation().Yaw : 0.0, GripPlace, GripAxis, GripAlpha);
	SetWorldLocationAndRotation(Pose.Location, Pose.Turn);
	if (!GripHands.IsEmpty())
	{
		GripHandPart->SetStaticMesh(GripHands[FMath::Clamp(FMath::RoundToInt32(Pose.Close * (GripHands.Num() - 1)), 0, GripHands.Num() - 1)]);
	}
	GripSleevePart->SetRelativeLocationAndRotation(Pose.SleevePlace, Pose.SleeveTurn);
}

UPointLightComponent* UWristWatchComponent::MakeGlow(float Intensity)
{
	UPointLightComponent* Light = NewObject<UPointLightComponent>(GetOwner());
	Light->SetupAttachment(this);
	Light->SetRelativeLocation(FVector(-5.0, 0.0, 1.0));
	Light->SetIntensityUnits(ELightUnits::Candelas);
	Light->SetIntensity(Intensity);
	Light->SetLightColor(FLinearColor(1.f, 0.62f, 0.42f));
	Light->SetAttenuationRadius(30.f);
	Light->SetSourceRadius(1.6f);
	Light->SetCastShadows(false);
	Light->SetVolumetricScatteringIntensity(0.f);
	Light->RegisterComponent();

	return Light;
}

float UWristWatchComponent::GetRaise() const
{
	// Тръгва меко и спира още по-меко.
	return 1.f - FMath::Pow(1.f - FMath::SmoothStep(0.f, 1.f, RaiseAlpha), 1.5f);
}

bool UWristWatchComponent::IsUrgent() const
{
	const UCountdownSubsystem* Countdown = GetWorld()->GetSubsystem<UCountdownSubsystem>();
	return Countdown && OwnTime.Get(Countdown->GetRemainingSeconds()) <= FAlarmRule::LastSeconds;
}

UWatchWidget* UWristWatchComponent::GetScreenWidget() const
{
	return Screen ? Cast<UWatchWidget>(Screen->GetUserWidgetObject()) : nullptr;
}

void UWristWatchComponent::UpdatePose(float DeltaTime)
{
	const float Raise = GetRaise();
	const FVector Offset = Sway.Update(*GetOwner(), DeltaTime);

	// Ръката идва отдолу отляво по дъга, а китката се завърта към очите в края на движението.
	const float Wrist = FMath::SmoothStep(0.25f, 1.f, Raise);
	const FVector Arc = FVector(-1.5, -3.5, 1.0) * FMath::Sin(Raise * UE_PI);
	SetRelativeLocation((FMath::Lerp(LoweredLocation, RaisedLocation, Raise) + Arc + Offset * Raise) * ViewShare);
	const FRotator Tremble(0.35 * Sway.Breath, 0.25 * Sway.Drift, 0.4 * Sway.Drift + 0.25 * Sway.Lag.X);
	SetRelativeRotation(FQuat::Slerp(FRotator(-42.0, 16.0, 30.0).Quaternion(), (RaisedRotation + Tremble).Quaternion(), Wrist));
	if (Glove)
	{
		// Дланта се свива чак когато ръката вече е пред очите.
		Glove->SetHand(EHandPose::Rest, EHandPose::Watch, FMath::SmoothStep(0.2f, 1.f, Raise), 1.f);
	}
}

void UWristWatchComponent::Toggle()
{
	bRaised = !bRaised;
	AutoLowerTime = 0.f;
	bHint = false;
}

void UWristWatchComponent::ShowMessage(const FText& NewMessage)
{
	Message = NewMessage;
	bRaised = true;
	bHint = false;
	AutoLowerTime = MessageDuration;
}

void UWristWatchComponent::ShowHint()
{
	bRaised = true;
	bHint = true;
	AutoLowerTime = HintDuration;
}

void UWristWatchComponent::RememberCode(const FString& Code)
{
	RememberedCode = Code;
}

FText UWristWatchComponent::GetShownMessage() const
{
	const UHintSubsystem* Hints = GetWorld()->GetSubsystem<UHintSubsystem>();
	if (bHint && Hints)
	{
		return Hints->GetText();
	}
	// Ново съобщение се вижда, докато ръката е вдигната заради него. После пак се чете кодът.
	const FText Text = RememberedCode.IsEmpty() || AutoLowerTime > 0.f ? Message : FText::Format(LOCTEXT("WatchCode", "КОД ЗА ЦЕРБЕР: {0}"), FText::FromString(RememberedCode));
	return Hints && Hints->HasNew() ? FText::Format(LOCTEXT("WatchHint", "{0}\nH: ПОДСКАЗКА"), Text) : Text;
}

FText UWristWatchComponent::GetShownTime() const
{
	return FText::FromString(FCountdown::Format(OwnTime.Get(GetWorld()->GetSubsystem<UCountdownSubsystem>()->GetRemainingSeconds())));
}

void UWristWatchComponent::SetPartsVisible(bool bShow)
{
	SetVisibility(bShow, true);
	// Двете ръце никога не се виждат заедно.
	const bool bGrip = bShow && GripAlpha > 0.f;
	for (UStaticMeshComponent* Part : OldParts)
	{
		Part->SetVisibility(bShow && (Glove ? bGrip && Part != ArmPart : Part != ArmPart || !bGrip));
	}
	if (Glove)
	{
		Glove->SetVisibility(bShow && !bGrip);
		GloveWatchPart->SetVisibility(bShow && !bGrip);
		// Старата ръка при лостовете е светла и няма нужда от нея.
		GloveGlow->SetVisibility(bShow && !bGrip);
	}
	GripHandPart->SetVisibility(bGrip);
	GripSleevePart->SetVisibility(bGrip);
}

void UWristWatchComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	if (GetWorld()->IsPaused())
	{
		DeltaTime = 0.f;
	}
	if (bRaised && AutoLowerTime > 0.f)
	{
		AutoLowerTime -= DeltaTime;
		bRaised = AutoLowerTime > 0.f;
	}

	UpdateGrip(DeltaTime);
	// Часовникът се вдига чак след като ръката пусне лоста.
	const float Target = bRaised && GripAlpha <= 0.f && !bOtherHandUp ? 1.f : 0.f;
	if (RaiseAlpha != Target)
	{
		RaiseAlpha = FMath::FInterpConstantTo(RaiseAlpha, Target, DeltaTime, bRaised ? RaiseSpeed : LowerSpeed);
		SetPartsVisible(RaiseAlpha > 0.f);
	}
	if (RaiseAlpha > 0.f)
	{
		UpdatePose(DeltaTime);
	}

	const UCountdownSubsystem* Countdown = GetWorld()->GetSubsystem<UCountdownSubsystem>();
	UWatchWidget* Widget = GetScreenWidget();
	if ((RaiseAlpha > 0.f || GripAlpha > 0.f) && Countdown && Widget)
	{
		const bool bUrgent = IsUrgent();
		Widget->SetContent(GetShownTime(), GetShownMessage(), bUrgent);
		for (UPointLightComponent* Light : { Glow.Get(), CaseGlow.Get(), GloveGlow.Get() })
		{
			if (!Light)
			{
				continue;
			}
			// Широкият отблясък е по-блед: ръкавицата трябва да остане черна, а не кафява.
			const FLinearColor Calm = Light == GloveGlow ? FLinearColor(1.f, 0.84f, 0.68f) : FLinearColor(1.f, 0.66f, 0.36f);
			Light->SetLightColor(bUrgent ? FLinearColor(1.f, 0.16f, 0.08f) : Calm);
		}
	}
}

#undef LOCTEXT_NAMESPACE
