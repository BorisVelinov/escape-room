#include "Player/WristWatchComponent.h"

#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextBlock.h"
#include "Components/WidgetComponent.h"
#include "Core/CountdownSubsystem.h"
#include "Core/HintSubsystem.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/Controller.h"
#include "World/AlarmSpeaker.h"

#define LOCTEXT_NAMESPACE "Nerey"

namespace
{
	const FVector2D ScreenPixels(600.0, 344.0);
	constexpr float ScreenWidthCm = 4.92f;
	/** Вдигането трае около 0.75 секунди, свалянето е малко по-бързо. */
	constexpr float RaiseSpeed = 1.35f;
	constexpr float LowerSpeed = 1.7f;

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
		UStaticMeshComponent* Part = NewObject<UStaticMeshComponent>(GetOwner());
		Part->SetupAttachment(this);
		Part->SetStaticMesh(Mesh);
		Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Part->SetCastShadow(false);
		// Рамката е до самия екран и той я огрява едва-едва, а ръката свети по-силно. Затова всяка е с нейна светлина.
		Part->SetLightingChannels(true, Mesh == Parts[0], Mesh != Parts[0]);
		Part->RegisterComponent();
	}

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
	CaseGlow = MakeGlow(GlowIntensity * 0.12f);
	CaseGlow->SetLightingChannels(false, false, true);

	SetRelativeScale3D(FVector(ViewShare));
	UpdatePose(0.f);
	SetPartsVisible(false);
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
	return Countdown && Countdown->GetRemainingSeconds() <= FAlarmRule::LastSeconds;
}

UWatchWidget* UWristWatchComponent::GetScreenWidget() const
{
	return Screen ? Cast<UWatchWidget>(Screen->GetUserWidgetObject()) : nullptr;
}

void UWristWatchComponent::UpdatePose(float DeltaTime)
{
	const float Raise = GetRaise();
	// Лекото люлеене е от дишането: гърдите вдигат и ръката, около 14 вдишвания в минута.
	SwayTime += DeltaTime;
	const float Breath = FMath::Sin(SwayTime * 1.47f);
	const float Drift = FMath::PerlinNoise1D(SwayTime * 0.35f);
	FVector Sway(0.10 * Breath, 0.14 * Drift, 0.20 * Breath + 0.06 * FMath::PerlinNoise1D(SwayTime * 0.6f + 40.f));

	const AActor* Owner = GetOwner();
	const float Speed = Owner->GetVelocity().Size2D();
	StepTime += DeltaTime * Speed / 78.f;
	const float Walk = FMath::Clamp(Speed / 210.f, 0.f, 1.f);
	Sway += FVector(0.0, 0.22 * FMath::Sin(StepTime * UE_PI), 0.16 * FMath::Cos(StepTime * UE_TWO_PI)) * Walk;

	const FRotator View = Owner->GetInstigatorController() ? Owner->GetInstigatorController()->GetControlRotation() : Owner->GetActorRotation();
	if (DeltaTime > 0.f)
	{
		const FRotator Turn = (View - LastView).GetNormalized();
		const FVector2D Push(FMath::Clamp(-Turn.Yaw / DeltaTime * 0.006, -1.2, 1.2), FMath::Clamp(-Turn.Pitch / DeltaTime * 0.006, -0.9, 0.9));
		Lag = FMath::Vector2DInterpTo(Lag, Push, DeltaTime, 7.f);
	}
	LastView = View;
	Sway += FVector(0.0, Lag.X, Lag.Y);

	// Ръката идва отдолу отляво по дъга, а китката се завърта към очите в края на движението.
	const float Wrist = FMath::SmoothStep(0.25f, 1.f, Raise);
	const FVector Arc = FVector(-1.5, -3.5, 1.0) * FMath::Sin(Raise * UE_PI);
	SetRelativeLocation((FMath::Lerp(LoweredLocation, RaisedLocation, Raise) + Arc + Sway * Raise) * ViewShare);
	const FRotator Tremble(0.35 * Breath, 0.25 * Drift, 0.4 * Drift + 0.25 * Lag.X);
	SetRelativeRotation(FQuat::Slerp(FRotator(-42.0, 16.0, 30.0).Quaternion(), (RaisedRotation + Tremble).Quaternion(), Wrist));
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

void UWristWatchComponent::SetPartsVisible(bool bShow)
{
	SetVisibility(bShow, true);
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

	const float Target = bRaised ? 1.f : 0.f;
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
	if (RaiseAlpha > 0.f && Countdown && Widget)
	{
		const bool bUrgent = Countdown->GetRemainingSeconds() <= FAlarmRule::LastSeconds;
		Widget->SetContent(Countdown->GetRemainingText(), GetShownMessage(), bUrgent);
		for (UPointLightComponent* Light : { Glow.Get(), CaseGlow.Get() })
		{
			Light->SetLightColor(bUrgent ? FLinearColor(1.f, 0.16f, 0.08f) : FLinearColor(1.f, 0.66f, 0.36f));
		}
	}
}

#undef LOCTEXT_NAMESPACE
