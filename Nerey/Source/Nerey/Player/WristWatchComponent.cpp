#include "Player/WristWatchComponent.h"

#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextBlock.h"
#include "Components/WidgetComponent.h"
#include "Core/CountdownSubsystem.h"
#include "Core/HintSubsystem.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"

#define LOCTEXT_NAMESPACE "Nerey"

namespace
{
	const FVector2D ScreenPixels(600.0, 344.0);
	constexpr float ScreenWidthCm = 4.92f;
	constexpr float RaiseSpeed = 1.9f;
}

void UWatchWidget::SetContent(const FText& Time, const FText& Message)
{
	TimeText->SetText(Time);
	MessageText->SetText(Message);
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
	UPointLightComponent* Glow = NewObject<UPointLightComponent>(GetOwner());
	Glow->SetupAttachment(this);
	Glow->SetRelativeLocation(FVector(-5.0, 0.0, 1.0));
	Glow->SetIntensityUnits(ELightUnits::Candelas);
	Glow->SetIntensity(GlowIntensity);
	Glow->SetLightColor(FLinearColor(1.f, 0.62f, 0.42f));
	Glow->SetAttenuationRadius(30.f);
	Glow->SetSourceRadius(1.6f);
	Glow->SetCastShadows(false);
	Glow->SetVolumetricScatteringIntensity(0.f);
	Glow->RegisterComponent();

	SetRelativeLocation(LoweredLocation);
	SetPartsVisible(false);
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
		RaiseAlpha = FMath::FInterpConstantTo(RaiseAlpha, Target, DeltaTime, RaiseSpeed);
		SetPartsVisible(RaiseAlpha > 0.f);
	}
	if (RaiseAlpha > 0.f)
	{
		// Лекото люлеене е от дишането.
		SwayTime += DeltaTime;
		const float Smooth = GetRaise();
		const FVector Sway(0.0, 0.10 * FMath::Sin(SwayTime * 0.9), 0.16 * FMath::Sin(SwayTime * 1.5));
		SetRelativeLocation(FMath::Lerp(LoweredLocation, RaisedLocation, Smooth) + Sway * Smooth);
		SetRelativeRotation(FMath::Lerp(FRotator(-38.0, 12.0, 24.0), RaisedRotation + FRotator(0.25 * FMath::Sin(SwayTime * 1.1), 0.0, 0.3 * FMath::Sin(SwayTime * 0.8)), Smooth));
	}

	const UCountdownSubsystem* Countdown = GetWorld()->GetSubsystem<UCountdownSubsystem>();
	UWatchWidget* Widget = Cast<UWatchWidget>(Screen->GetUserWidgetObject());
	if (RaiseAlpha > 0.f && Countdown && Widget)
	{
		Widget->SetContent(Countdown->GetRemainingText(), GetShownMessage());
	}
}

#undef LOCTEXT_NAMESPACE
