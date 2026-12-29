#include "Puzzles/CodePad.h"

#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Puzzles/ShapeParts.h"
#include "UI/LabelComponent.h"

#define LOCTEXT_NAMESPACE "Nerey"

namespace
{
	/** Последната цифра се вижда за малко, преди да дойде отговорът. */
	constexpr float PadCheckTime = 0.4f;
	const FLinearColor PadRed(1.f, 0.03f, 0.016f);
	const FLinearColor PadGreen(0.1f, 1.f, 0.25f);
}

ACodePad::ACodePad()
{
	PrimaryActorTick.bCanEverTick = true;
}

void ACodePad::BuildPad(USceneComponent* Parent, const FPadLayout& Layout)
{
	Display = CreateDefaultSubobject<ULabelComponent>(TEXT("Display"));
	Display->SetupAttachment(Parent);
	Display->SetRelativeLocation(Layout.Display);
	Display->Setup(Layout.DisplaySize, Layout.DisplayFont);
	Display->TextColor = FLinearColor(1.f, 0.55f, 0.12f);
	Display->BackColor = FLinearColor(0.01f, 0.01f, 0.01f);

	MaxDigits = Layout.MaxDigits;
	for (int32 Button = 0; Button < (MaxDigits > 0 ? ButtonCount + 1 : ButtonCount); ++Button)
	{
		// 1 2 3 / 4 5 6 / 7 8 9 / C 0 ОК
		const int32 Row = Button == 0 || Button >= ClearButton ? 3 : (Button - 1) / 3;
		const int32 Column = Button == 0 ? 1 : Button == ClearButton ? 0 : Button == EnterButton ? 2 : (Button - 1) % 3;
		const FVector Center = Layout.FirstButton + FVector(0.0, -Column * 9.0, -Row * 8.0);
		Buttons.Add(ShapeParts::Make(*this, *FString::Printf(TEXT("Button%d"), Button), Parent, Center, FVector(1.5, 7.5, 6.5)));

		ULabelComponent* Label = CreateDefaultSubobject<ULabelComponent>(*FString::Printf(TEXT("ButtonLabel%d"), Button));
		Label->SetupAttachment(Parent);
		Label->SetRelativeLocation(Center + FVector(0.9, 0.0, 0.0));
		Label->Setup(FVector2D(6.4, 5.4), 42.f);
		Label->Text = FText::FromString(Button == ClearButton ? TEXT("C") : Button == EnterButton ? TEXT("ОК") : FString::FromInt(Button));
		ButtonLabels.Add(Label);
	}

	Lamp = ShapeParts::Make(*this, TEXT("Lamp"), Parent, Layout.Lamp, FVector(2.0, 5.0, 5.0));
	LampLight = ShapeParts::MakeGlow(*this, TEXT("LampLight"), Parent, Layout.Lamp + FVector(9.0, 0.0, 0.0), 1.5f, 250.f);
}

void ACodePad::BeginPlay()
{
	Super::BeginPlay();
	LampMaterial = Lamp->CreateDynamicMaterialInstance(0);
	SetLamp(PadRed, false);
	UpdateDisplay();
}

UPrimitiveComponent* ACodePad::GetButtonPart(int32 Button) const { return Buttons[Button]; }

FText ACodePad::GetShownText() const { return Display->Text; }

FText ACodePad::GetInteractionPrompt(const ANereyCharacter& Player, const UPrimitiveComponent* Part) const
{
	const int32 Button = Buttons.IndexOfByKey(Part);
	if (Button == INDEX_NONE || Phase != EPhase::Typing || !CanType())
	{
		return FText::GetEmpty();
	}
	return Button == ClearButton ? LOCTEXT("SafeClear", "Изтрий") : Button == EnterButton ? LOCTEXT("PadEnter", "Потвърди") : FText::Format(LOCTEXT("SafeDigit", "Натисни {0}"), Button);
}

void ACodePad::Interact(ANereyCharacter& Player, UPrimitiveComponent* Part)
{
	if (const int32 Button = Buttons.IndexOfByKey(Part); Button != INDEX_NONE)
	{
		PressButton(Button);
	}
}

bool ACodePad::PressButton(int32 Button)
{
	if (Phase != EPhase::Typing || !CanType() || !Buttons.IsValidIndex(Button))
	{
		return false;
	}
	UGameplayStatics::PlaySoundAtLocation(this, ButtonSound, Buttons[Button]->GetComponentLocation());
	if (Button == ClearButton)
	{
		Entered.Reset();
	}
	else if (Button == EnterButton)
	{
		if (!Entered.IsEmpty())
		{
			SetPhase(EPhase::Checking);
		}
	}
	else if (MaxDigits == 0 || Entered.Len() < MaxDigits)
	{
		Entered += FString::FromInt(Button);
		if (MaxDigits == 0 && Entered.Len() >= Code.Len())
		{
			SetPhase(EPhase::Checking);
		}
	}
	UpdateDisplay();
	return true;
}

void ACodePad::HandleRestored()
{
	Entered = Code;
	SetPhase(EPhase::Accepted);
	SetLamp(PadGreen, true);
	UpdateDisplay();
}

void ACodePad::ClearEntered()
{
	if (Phase == EPhase::Typing)
	{
		Entered.Reset();
		UpdateDisplay();
	}
}

void ACodePad::SetPhase(EPhase NewPhase)
{
	Phase = NewPhase;
	PhaseTime = 0.f;
}

void ACodePad::SetLamp(const FLinearColor& Color, bool bOn)
{
	LampLight->SetLightColor(Color);
	LampLight->SetVisibility(bOn);
	if (LampMaterial)
	{
		LampMaterial->SetVectorParameterValue(TEXT("Color"), Color);
		LampMaterial->SetScalarParameterValue(TEXT("Glow"), bOn ? 5.f : 0.f);
	}
}

FString ACodePad::GetDigitsText() const
{
	FString Text;
	for (int32 Index = 0; Index < FMath::Max(MaxDigits, Code.Len()); ++Index)
	{
		Text += Index ? TEXT(" ") : TEXT("");
		Text += Entered.IsValidIndex(Index) ? Entered.Mid(Index, 1) : TEXT("–");
	}
	return Text;
}

FText ACodePad::GetDisplayText() const { return FText::FromString(GetDigitsText()); }

void ACodePad::UpdateDisplay()
{
	// Екранът се прерисува само при промяна.
	const FText Text = GetDisplayText();
	if (!Text.EqualTo(Display->Text))
	{
		Display->SetText(Text);
	}
}

void ACodePad::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	PhaseTime += DeltaTime;

	if (Phase == EPhase::Checking && PhaseTime >= PadCheckTime)
	{
		const bool bRight = IsRight();
		SetPhase(bRight ? EPhase::Accepted : EPhase::Error);
		SetLamp(bRight ? PadGreen : PadRed, true);
		UGameplayStatics::PlaySoundAtLocation(this, bRight ? OpenSound : WrongSound, Display->GetComponentLocation());
		if (bRight)
		{
			HandleAccepted();
		}
		HandleChecked(bRight);
	}
	else if (Phase == EPhase::Error && PhaseTime >= ErrorTime)
	{
		SetPhase(EPhase::Typing);
		SetLamp(PadRed, false);
		Entered.Reset();
	}
	UpdateDisplay();
}

#undef LOCTEXT_NAMESPACE
