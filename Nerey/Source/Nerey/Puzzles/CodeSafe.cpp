#include "Puzzles/CodeSafe.h"

#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UI/LabelComponent.h"
#include "UObject/ConstructorHelpers.h"

#define LOCTEXT_NAMESPACE "Nerey"

namespace
{
	/** Последната цифра се вижда за малко, преди да дойде отговорът. */
	constexpr float SafeCheckTime = 0.4f;
	constexpr float SafeErrorTime = 1.3f;
	constexpr float SafeOpenTime = 1.4f;
	constexpr float SafeOpenAngle = 115.f;
	const FLinearColor SafeRed(1.f, 0.03f, 0.016f);
	const FLinearColor SafeGreen(0.1f, 1.f, 0.25f);
}

ACodeSafe::ACodeSafe()
{
	PrimaryActorTick.bCanEverTick = true;
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeFinder(TEXT("/Engine/BasicShapes/Cube.Cube"));

	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));

	// Сейфът гледа по +X, а нулата е средата на гърба му. Кубът е 100 см.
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

	Body.Add(MakeBox(TEXT("Back"), RootComponent, FVector(1.5, 0.0, 0.0), FVector(3.0, 56.0, 50.0)));
	Body.Add(MakeBox(TEXT("Top"), RootComponent, FVector(18.0, 0.0, 23.0), FVector(36.0, 56.0, 4.0)));
	Body.Add(MakeBox(TEXT("Bottom"), RootComponent, FVector(18.0, 0.0, -23.0), FVector(36.0, 56.0, 4.0)));
	Body.Add(MakeBox(TEXT("Left"), RootComponent, FVector(18.0, 26.0, 0.0), FVector(36.0, 4.0, 50.0)));
	Body.Add(MakeBox(TEXT("Right"), RootComponent, FVector(18.0, -26.0, 0.0), FVector(36.0, 4.0, 50.0)));

	// Гледано отпред, пантата е вляво. Частите на вратата са спрямо нея.
	Hinge = CreateDefaultSubobject<USceneComponent>(TEXT("Hinge"));
	Hinge->SetupAttachment(RootComponent);
	Hinge->SetRelativeLocation(FVector(36.0, 28.0, 0.0));
	Door = MakeBox(TEXT("Door"), Hinge, FVector(2.0, -28.0, 0.0), FVector(4.0, 56.0, 50.0));

	Display = CreateDefaultSubobject<ULabelComponent>(TEXT("Display"));
	Display->SetupAttachment(Hinge);
	Display->SetRelativeLocation(FVector(4.2, -22.0, 17.0));
	Display->Setup(FVector2D(28.0, 9.0), 62.f);
	Display->TextColor = FLinearColor(1.f, 0.55f, 0.12f);
	Display->BackColor = FLinearColor(0.01f, 0.01f, 0.01f);

	for (int32 Button = 0; Button < ButtonCount; ++Button)
	{
		// 1 2 3 / 4 5 6 / 7 8 9 / C 0
		const int32 Row = Button == 0 || Button == ClearButton ? 3 : (Button - 1) / 3;
		const int32 Column = Button == 0 ? 1 : Button == ClearButton ? 0 : (Button - 1) % 3;
		const FVector Center(4.75, -13.0 - Column * 9.0, 6.0 - Row * 8.0);
		Buttons.Add(MakeBox(*FString::Printf(TEXT("Button%d"), Button), Hinge, Center, FVector(1.5, 7.5, 6.5)));

		ULabelComponent* Label = CreateDefaultSubobject<ULabelComponent>(*FString::Printf(TEXT("ButtonLabel%d"), Button));
		Label->SetupAttachment(Hinge);
		Label->SetRelativeLocation(Center + FVector(0.9, 0.0, 0.0));
		Label->Setup(FVector2D(6.4, 5.4), 42.f);
		Label->Text = FText::FromString(Button == ClearButton ? TEXT("C") : FString::FromInt(Button));
		ButtonLabels.Add(Label);
	}

	Lamp = MakeBox(TEXT("Lamp"), Hinge, FVector(5.0, -46.0, 17.0), FVector(2.0, 5.0, 5.0));
	LampLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("LampLight"));
	LampLight->SetupAttachment(Hinge);
	LampLight->SetRelativeLocation(FVector(14.0, -46.0, 17.0));
	LampLight->SetIntensityUnits(ELightUnits::Candelas);
	LampLight->SetIntensity(1.5f);
	LampLight->SetAttenuationRadius(250.f);
	LampLight->SetCastShadows(false);
	LampLight->SetVisibility(false);

	// Вратата не бута играча, който стои пред нея.
	for (UStaticMeshComponent* Part : { Door.Get(), Lamp.Get() })
	{
		Part->SetCollisionProfileName(TEXT("BlockAllDynamic"));
		Part->SetCollisionResponseToChannel(ECC_Pawn, ECR_Ignore);
	}
	for (UStaticMeshComponent* Part : Buttons)
	{
		Part->SetCollisionProfileName(TEXT("BlockAllDynamic"));
		Part->SetCollisionResponseToChannel(ECC_Pawn, ECR_Ignore);
	}
}

void ACodeSafe::BeginPlay()
{
	Super::BeginPlay();
	LampMaterial = Lamp->CreateDynamicMaterialInstance(0);
	SetLamp(SafeRed, false);
	UpdateDisplay();
}

UPrimitiveComponent* ACodeSafe::GetButtonPart(int32 Button) const { return Buttons[Button]; }

FText ACodeSafe::GetInteractionPrompt(const ANereyCharacter& Player, const UPrimitiveComponent* Part) const
{
	const int32 Button = Buttons.IndexOfByKey(Part);
	if (Button == INDEX_NONE || Phase != EPhase::Typing)
	{
		return FText::GetEmpty();
	}
	return Button == ClearButton ? LOCTEXT("SafeClear", "Изтрий") : FText::Format(LOCTEXT("SafeDigit", "Натисни {0}"), Button);
}

void ACodeSafe::Interact(ANereyCharacter& Player, UPrimitiveComponent* Part)
{
	if (const int32 Button = Buttons.IndexOfByKey(Part); Button != INDEX_NONE)
	{
		PressButton(Button);
	}
}

bool ACodeSafe::PressButton(int32 Button)
{
	if (Phase != EPhase::Typing || Button < 0 || Button >= ButtonCount)
	{
		return false;
	}
	UGameplayStatics::PlaySoundAtLocation(this, ButtonSound, Buttons[Button]->GetComponentLocation());
	if (Button == ClearButton)
	{
		Entered.Reset();
	}
	else
	{
		Entered += FString::FromInt(Button);
		if (Entered.Len() >= Code.Len())
		{
			SetPhase(EPhase::Checking);
		}
	}
	UpdateDisplay();
	return true;
}

void ACodeSafe::SetPhase(EPhase NewPhase)
{
	Phase = NewPhase;
	PhaseTime = 0.f;
}

void ACodeSafe::SetLamp(const FLinearColor& Color, bool bOn)
{
	LampLight->SetLightColor(Color);
	LampLight->SetVisibility(bOn);
	if (LampMaterial)
	{
		LampMaterial->SetVectorParameterValue(TEXT("Color"), Color);
		LampMaterial->SetScalarParameterValue(TEXT("Glow"), bOn ? 5.f : 0.f);
	}
}

void ACodeSafe::UpdateDisplay()
{
	FString Text;
	for (int32 Index = 0; Index < Code.Len(); ++Index)
	{
		Text += Index ? TEXT(" ") : TEXT("");
		Text += Entered.IsValidIndex(Index) ? Entered.Mid(Index, 1) : TEXT("–");
	}
	Display->SetText(FText::FromString(Text));
}

void ACodeSafe::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	PhaseTime += DeltaTime;

	if (Phase == EPhase::Checking && PhaseTime >= SafeCheckTime)
	{
		const bool bRight = Entered == Code;
		SetPhase(bRight ? EPhase::Open : EPhase::Error);
		SetLamp(bRight ? SafeGreen : SafeRed, true);
		UGameplayStatics::PlaySoundAtLocation(this, bRight ? OpenSound : WrongSound, Door->GetComponentLocation());
		ReportResult(bRight ? EPuzzleResult::Solved : EPuzzleResult::Wrong);
	}
	else if (Phase == EPhase::Error && PhaseTime >= SafeErrorTime)
	{
		SetPhase(EPhase::Typing);
		SetLamp(SafeRed, false);
		Entered.Reset();
		UpdateDisplay();
	}
	else if (Phase == EPhase::Open && OpenAlpha < 1.f)
	{
		OpenAlpha = FMath::Min(1.f, OpenAlpha + DeltaTime / SafeOpenTime);
		Hinge->SetRelativeRotation(FRotator(0.0, FMath::InterpEaseInOut(0.f, SafeOpenAngle, OpenAlpha, 2.f), 0.0));
	}
}

#undef LOCTEXT_NAMESPACE
