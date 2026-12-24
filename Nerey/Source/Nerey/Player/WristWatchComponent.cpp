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
	const FVector2D ScreenPixels(512.0, 340.0);
	constexpr float ScreenWidthCm = 11.f;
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

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeFinder(TEXT("/Engine/BasicShapes/Cube.Cube"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CylinderFinder(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));

	const auto SetupMesh = [this](UStaticMeshComponent* Mesh, UStaticMesh* Shape)
	{
		Mesh->SetupAttachment(this);
		Mesh->SetStaticMesh(Shape);
		Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Mesh->SetCastShadow(false);
	};

	// Предмишницата минава хоризонтално зад часовника.
	Forearm = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Forearm"));
	SetupMesh(Forearm, CylinderFinder.Object);
	Forearm->SetRelativeLocation(FVector(5.0, -9.0, -1.0));
	Forearm->SetRelativeRotation(FRotator(0.0, 0.0, 90.0));
	Forearm->SetRelativeScale3D(FVector(0.075, 0.075, 0.42));

	Casing = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Casing"));
	SetupMesh(Casing, CubeFinder.Object);
	Casing->SetRelativeLocation(FVector(0.9, 0.0, 0.0));
	Casing->SetRelativeScale3D(FVector(0.015, 0.124, 0.086));

	// Лицето на Widget Component е по +X, а трябва да гледа към камерата.
	Screen = CreateDefaultSubobject<UWidgetComponent>(TEXT("Screen"));
	Screen->SetupAttachment(this);
	Screen->SetRelativeRotation(FRotator(0.0, 180.0, 0.0));
	Screen->SetRelativeScale3D(FVector(ScreenWidthCm / ScreenPixels.X));
	Screen->SetDrawSize(ScreenPixels);
	Screen->SetBlendMode(EWidgetBlendMode::Opaque);
	Screen->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Screen->SetCastShadow(false);
}

void UWristWatchComponent::BeginPlay()
{
	Super::BeginPlay();
	Screen->SetWidgetClass(ScreenClass);
	Screen->InitWidget();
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
