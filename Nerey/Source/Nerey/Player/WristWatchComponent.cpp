#include "Player/WristWatchComponent.h"

#include "Components/StaticMeshComponent.h"
#include "Components/TextBlock.h"
#include "Components/WidgetComponent.h"
#include "Core/CountdownSubsystem.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Materials/MaterialInterface.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	const FVector2D ScreenPixels(600.0, 330.0);
	constexpr float ScreenWidthCm = 12.5f;
	constexpr float RaiseSpeed = 2.6f;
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

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeFinder(TEXT("/Engine/BasicShapes/Cube.Cube"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CylinderFinder(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));

	ForearmMesh = CylinderFinder.Object;
	CasingMesh = CubeFinder.Object;
}

void UWristWatchComponent::AddMesh(UStaticMesh* Mesh, UMaterialInterface* Material, const FTransform& Placement)
{
	UStaticMeshComponent* Part = NewObject<UStaticMeshComponent>(GetOwner());
	Part->SetupAttachment(this);
	Part->SetStaticMesh(Mesh);
	Part->SetMaterial(0, Material);
	Part->SetRelativeTransform(Placement);
	Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Part->SetCastShadow(false);
	Part->RegisterComponent();
}

void UWristWatchComponent::BeginPlay()
{
	Super::BeginPlay();

	// Предмишницата минава хоризонтално зад часовника.
	AddMesh(ForearmMesh, ForearmMaterial, FTransform(FRotator(0.0, 0.0, 90.0), FVector(5.0, -9.0, -1.0), FVector(0.075, 0.075, 0.42)));
	AddMesh(CasingMesh, CasingMaterial, FTransform(FRotator::ZeroRotator, FVector(0.9, 0.0, 0.0), FVector(0.015, 0.138, 0.082)));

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

	SetRelativeLocation(LoweredLocation);
	SetPartsVisible(false);
}

void UWristWatchComponent::Toggle()
{
	bRaised = !bRaised;
	AutoLowerTime = 0.f;
}

void UWristWatchComponent::ShowMessage(const FText& NewMessage)
{
	Message = NewMessage;
	bRaised = true;
	AutoLowerTime = MessageDuration;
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
		const float Smooth = FMath::SmoothStep(0.f, 1.f, RaiseAlpha);
		SetRelativeLocation(FMath::Lerp(LoweredLocation, RaisedLocation, Smooth));
		SetRelativeRotation(FRotator(FMath::Lerp(-40.f, 0.f, Smooth), 0.0, FMath::Lerp(25.f, 0.f, Smooth)));
		SetPartsVisible(RaiseAlpha > 0.f);
	}

	const UCountdownSubsystem* Countdown = GetWorld()->GetSubsystem<UCountdownSubsystem>();
	UWatchWidget* Widget = Cast<UWatchWidget>(Screen->GetUserWidgetObject());
	if (RaiseAlpha > 0.f && Countdown && Widget)
	{
		Widget->SetContent(Countdown->GetRemainingText(), Message);
	}
}
