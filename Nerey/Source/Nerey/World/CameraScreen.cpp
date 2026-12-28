#include "World/CameraScreen.h"

#include "Components/StaticMeshComponent.h"
#include "Core/NereyUserSettings.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UI/LabelComponent.h"

#define LOCTEXT_NAMESPACE "Nerey"

ACameraScreen::ACameraScreen()
{
	PrimaryActorTick.bCanEverTick = true;
	Date = LOCTEXT("CameraDate", "24.12   ДЕН 71");

	Glass = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Glass"));
	SetRootComponent(Glass);
	Glass->SetMobility(EComponentMobility::Movable);
	Glass->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Glass->SetCastShadow(false);

	const auto MakeLabel = [this](const FName Name, const FVector& Place, const FVector2D& Size)
	{
		ULabelComponent* Label = CreateDefaultSubobject<ULabelComponent>(Name);
		Label->SetupAttachment(Glass);
		Label->SetRelativeLocation(Place);
		Label->Setup(Size, 30.f);
		Label->TextColor = FLinearColor(0.55f, 0.85f, 0.6f);
		Label->BackColor = FLinearColor(0.004f, 0.006f, 0.005f);
		return Label;
	};
	// За гледащия +Y е наляво.
	NameLabel = MakeLabel(TEXT("NameLabel"), FVector(0.4, 47.0, 30.5), FVector2D(30.0, 4.6));
	DateLabel = MakeLabel(TEXT("DateLabel"), FVector(0.4, -48.0, 30.5), FVector2D(28.0, 4.6));
	DepthLabel = MakeLabel(TEXT("DepthLabel"), FVector(0.4, 46.0, -30.5), FVector2D(32.0, 4.6));
	SpeedLabel = MakeLabel(TEXT("SpeedLabel"), FVector(0.4, -48.0, -30.5), FVector2D(28.0, 4.6));
	SpeedLabel->SetVisibility(false);
}

void ACameraScreen::BeginPlay()
{
	Super::BeginPlay();
	Material = Glass->GetStaticMesh() ? Glass->CreateDynamicMaterialInstance(0) : nullptr;
	DateLabel->SetText(Date);
	NextDrop = FMath::FRandRange(8.f, 20.f);
	SpeedLabel->SetVisibility(bShowSpeed);
}

bool ACameraScreen::IsPlayerNear() const
{
	const APawn* Player = UGameplayStatics::GetPlayerPawn(this, 0);
	if (!Player)
	{
		return false;
	}
	const FVector Offset = Player->GetPawnViewLocation() - GetActorLocation();
	// От същата палуба и откъм лицето на екрана.
	return Offset.Size() < LiveDistance && FMath::Abs(Offset.Z) < 160.0 && (Offset | GetActorForwardVector()) > 0.0;
}

void ACameraScreen::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	const bool bWasLive = bLive;
	bLive = Sea && IsPlayerNear();
	if (bLive)
	{
		Sea->Watch();
	}
	if (bLive != bWasLive)
	{
		for (ULabelComponent* Label : { NameLabel.Get(), DateLabel.Get(), DepthLabel.Get() })
		{
			Label->SetVisibility(bLive);
		}
		SpeedLabel->SetVisibility(bLive && bShowSpeed);
	}
	if (!Material)
	{
		return;
	}
	if (bLive)
	{
		if (Sea->GetPicture())
		{
			Material->SetTextureParameterValue(TEXT("Picture"), Sea->GetPicture());
		}
		const auto Show = [](ULabelComponent& Label, const FText& Text)
		{
			if (!Text.EqualTo(Label.Text))
			{
				Label.SetText(Text);
			}
		};
		Show(*NameLabel, AOuterSea::GetCameraName(Sea->GetCamera()));
		Show(*DepthLabel, FText::Format(LOCTEXT("CameraDepth", "ДЪЛБОЧИНА {0} м"), Sea->GetDepth()));
		if (bShowSpeed)
		{
			Show(*SpeedLabel, FText::Format(LOCTEXT("CameraSpeed", "СКОРОСТ {0} м/с"), FMath::RoundToInt32(Sea->GetSpeed())));
		}
		NextDrop -= DeltaTime;
		if (NextDrop <= 0.f)
		{
			NextDrop = FMath::FRandRange(14.f, 38.f);
			Disturb(FMath::FRandRange(0.12f, 0.4f));
		}
		DropTime = FMath::Max(0.f, DropTime - DeltaTime);
	}
	// „Намалено мигане“: сигналът само избледнява леко.
	const float Wanted = !bLive ? 0.f : DropTime > 0.f ? (UNereyUserSettings::IsCalm() ? 0.8f : 0.12f) : 1.f;
	Signal = FMath::FInterpConstantTo(Signal, Wanted, DeltaTime, bLive && DropTime > 0.f ? 14.f : 3.f);
	Material->SetScalarParameterValue(TEXT("Signal"), Signal);
}

#undef LOCTEXT_NAMESPACE
