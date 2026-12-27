#include "Puzzles/ReactorLock.h"

#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Core/NereySave.h"
#include "Inventory/InventoryComponent.h"
#include "Inventory/ItemDefinition.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Player/NereyCharacter.h"
#include "Puzzles/ShapeParts.h"
#include "UI/LabelComponent.h"

#define LOCTEXT_NAMESPACE "Nerey"

namespace
{
	/** Последната буква се вижда за малко, преди да дойде отговорът. */
	constexpr float LockCheckTime = 0.5f;
	/** Копчетата: същите мерки са в access_layout.py. */
	constexpr double KeyStep = 5.9;
	const FVector FirstKey(5.6, 17.7, 4.6);

	const FLinearColor LockRed(1.f, 0.03f, 0.016f);
	const FLinearColor LockAmber(1.f, 0.45f, 0.06f);
	const FLinearColor LockGreen(0.1f, 1.f, 0.25f);

	/** Буквите на копчетата 2 до 9. */
	const TCHAR* const PhoneKeys[] = { TEXT("ABC"), TEXT("DEF"), TEXT("GHI"), TEXT("JKL"), TEXT("MNO"), TEXT("PQRS"), TEXT("TUV"), TEXT("WXYZ") };
}

FString FPhoneCipher::Decode(const FString& Presses)
{
	const int32 Key = Presses.IsEmpty() ? INDEX_NONE : Presses[0] - TEXT('2');
	if (Key < 0 || Key >= UE_ARRAY_COUNT(PhoneKeys) || Presses.Len() > FCString::Strlen(PhoneKeys[Key]))
	{
		return FString();
	}
	for (const TCHAR Digit : Presses)
	{
		if (Digit != Presses[0])
		{
			return FString();
		}
	}
	return FString::Chr(PhoneKeys[Key][Presses.Len() - 1]);
}

FString FPhoneCipher::Encode(TCHAR Letter)
{
	for (int32 Key = 0; Key < UE_ARRAY_COUNT(PhoneKeys); ++Key)
	{
		if (const TCHAR* Found = FCString::Strchr(PhoneKeys[Key], Letter))
		{
			return FString::ChrN(static_cast<int32>(Found - PhoneKeys[Key]) + 1, TEXT('2') + Key);
		}
	}
	return FString();
}

AReactorLock::AReactorLock()
{
	PrimaryActorTick.bCanEverTick = true;

	// Гледа по +X, нулата е на стената, в средата на корпуса. Моделите се слагат в BP_ReactorLock.
	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));
	Body = ShapeParts::Make(*this, TEXT("Body"), RootComponent, FVector(2.5, 0.0, 0.0), FVector(5.0, 48.0, 60.0));

	Display = CreateDefaultSubobject<ULabelComponent>(TEXT("Display"));
	Display->SetupAttachment(RootComponent);
	Display->SetRelativeLocation(FVector(5.3, 0.0, 18.0));
	Display->Setup(FVector2D(38.0, 13.0), 46.f);
	Display->TextColor = FLinearColor(1.f, 0.55f, 0.12f);
	Display->BackColor = FLinearColor(0.01f, 0.01f, 0.01f);

	for (int32 Key = 0; Key <= LetterCount; ++Key)
	{
		// ABCDEFG / HIJKLMN / OPQRSTU / VWXYZ C. Изтриването е по-встрани.
		const int32 Column = Key == ClearKey ? Columns - 1 : Key % Columns;
		const FVector Center = FirstKey - FVector(0.0, Column * KeyStep, Key / Columns * KeyStep);
		UStaticMeshComponent* Button = ShapeParts::Make(*this, *FString::Printf(TEXT("Key%d"), Key), RootComponent, Center, FVector(1.4, 5.0, 5.0));
		Keys.Add(Button);

		ULabelComponent* Label = CreateDefaultSubobject<ULabelComponent>(*FString::Printf(TEXT("KeyLabel%d"), Key));
		Label->SetupAttachment(RootComponent);
		Label->SetRelativeLocation(Center + FVector(0.85, 0.0, 0.0));
		Label->Setup(FVector2D(4.0, 4.0), Key == ClearKey ? 16.f : 38.f);
		Label->Text = Key == ClearKey ? LOCTEXT("LockClear", "ИЗТР") : FText::FromString(FString::Chr(static_cast<TCHAR>(TEXT('A') + Key)));
		Label->TextColor = FLinearColor(0.75f, 0.74f, 0.68f);
		Label->BackColor = FLinearColor(0.018f, 0.018f, 0.018f);
		KeyLabels.Add(Label);
	}

	Reader = ShapeParts::Make(*this, TEXT("Reader"), RootComponent, FVector(7.0, 4.0, -23.4), FVector(5.0, 26.0, 8.0));
	Lamp = ShapeParts::Make(*this, TEXT("Lamp"), RootComponent, FVector(5.4, -16.5, -23.4), FVector(2.0, 3.6, 3.6), ShapeParts::EShape::Sphere);
	LampLight = ShapeParts::MakeGlow(*this, TEXT("LampLight"), RootComponent, FVector(12.0, -10.0, -14.0), 0.12f, 110.f);
}

void AReactorLock::BeginPlay()
{
	Super::BeginPlay();
	LampMaterial = Lamp->CreateDynamicMaterialInstance(0);
	LampLight->SetVisibility(true);
	UpdateLook();
}

UPrimitiveComponent* AReactorLock::GetKeyPart(int32 Key) const { return Keys[Key]; }
UPrimitiveComponent* AReactorLock::GetReaderPart() const { return Reader; }
FText AReactorLock::GetShownText() const { return Display->Text; }

FText AReactorLock::GetInteractionPrompt(const ANereyCharacter& Player, const UPrimitiveComponent* Part) const
{
	if (IsSolved())
	{
		return FText::GetEmpty();
	}
	if (!bCard)
	{
		return CardItem && Player.GetInventory()->Contains(CardItem)
			? FText::Format(LOCTEXT("LockUseCard", "Опри: {0}"), CardItem->DisplayName) : LOCTEXT("LockNeedsCard", "Първо трябва карта за реактора");
	}
	const int32 Key = Keys.IndexOfByKey(Part);
	if (Key == INDEX_NONE || Phase != EPhase::Typing)
	{
		return FText::GetEmpty();
	}
	return Key == ClearKey ? LOCTEXT("LockErase", "Изтрий") : FText::Format(LOCTEXT("LockLetter", "Натисни {0}"), KeyLabels[Key]->Text);
}

void AReactorLock::Interact(ANereyCharacter& Player, UPrimitiveComponent* Part)
{
	if (IsSolved())
	{
		return;
	}
	if (!bCard)
	{
		if (CardItem && Player.GetInventory()->Contains(CardItem))
		{
			// Картата остава у играча, както при вратата към парата.
			bCard = true;
			UGameplayStatics::PlaySoundAtLocation(this, CardSound, Reader->GetComponentLocation());
			UpdateLook();
		}
		else
		{
			UGameplayStatics::PlaySoundAtLocation(this, WrongSound, Reader->GetComponentLocation());
		}
		return;
	}
	if (const int32 Key = Keys.IndexOfByKey(Part); Key != INDEX_NONE)
	{
		PressKey(Key);
	}
}

bool AReactorLock::PressKey(int32 Key)
{
	if (!bCard || IsSolved() || Phase != EPhase::Typing || Key < 0 || Key > ClearKey)
	{
		return false;
	}
	UGameplayStatics::PlaySoundAtLocation(this, KeySound, Keys[Key]->GetComponentLocation());
	if (Key == ClearKey)
	{
		Entered.LeftChopInline(1);
	}
	else
	{
		Entered.AppendChar(static_cast<TCHAR>(TEXT('A') + Key));
		if (Entered.Len() >= Word.Len())
		{
			SetPhase(EPhase::Checking);
		}
	}
	UpdateLook();
	return true;
}

void AReactorLock::SetPhase(EPhase NewPhase)
{
	Phase = NewPhase;
	PhaseTime = 0.f;
}

void AReactorLock::SaveState(FActorRecord& Record) const
{
	Record.Numbers = { bCard ? 1 : 0, IsSolved() ? 1 : 0 };
}

void AReactorLock::LoadState(const FActorRecord& Record)
{
	if (Record.Numbers.Num() == 2)
	{
		bCard = Record.Numbers[0] != 0;
		// Самата врата има свой запис.
		if (Record.Numbers[1] != 0)
		{
			RestoreSolved();
		}
		UpdateLook();
	}
}

void AReactorLock::HandleRestored()
{
	bCard = true;
	Entered = Word;
	SetPhase(EPhase::Typing);
	UpdateLook();
}

void AReactorLock::UpdateLook()
{
	FText Text;
	if (IsSolved())
	{
		Text = LOCTEXT("LockOpen", "ОТКЛЮЧЕНО");
	}
	else if (!bCard)
	{
		Text = LOCTEXT("LockIdle", "РЕАКТОР\nКАРТА И ДУМА");
	}
	else if (Phase == EPhase::Error)
	{
		Text = LOCTEXT("LockWrong", "ГРЕШНА ДУМА");
	}
	else
	{
		FString Letters;
		for (int32 Index = 0; Index < Word.Len(); ++Index)
		{
			Letters += Index ? TEXT(" ") : TEXT("");
			Letters += Entered.IsValidIndex(Index) ? Entered.Mid(Index, 1) : TEXT("–");
		}
		Text = FText::Format(LOCTEXT("LockTyping", "ДУМА ОТ {0} БУКВИ\n{1}"), Word.Len(), FText::FromString(Letters));
	}
	if (!Text.EqualTo(Display->Text))
	{
		Display->SetText(Text);
	}
	const FLinearColor& Color = IsSolved() ? LockGreen : bCard && Phase != EPhase::Error ? LockAmber : LockRed;
	LampLight->SetLightColor(Color);
	if (LampMaterial)
	{
		LampMaterial->SetVectorParameterValue(TEXT("Color"), Color);
		LampMaterial->SetScalarParameterValue(TEXT("Glow"), 5.f);
	}
}

void AReactorLock::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	PhaseTime += DeltaTime;
	if (Phase == EPhase::Checking && PhaseTime >= LockCheckTime)
	{
		const bool bRight = Entered == Word;
		SetPhase(bRight ? EPhase::Typing : EPhase::Error);
		UGameplayStatics::PlaySoundAtLocation(this, bRight ? OpenSound : WrongSound, Display->GetComponentLocation());
		ReportResult(bRight ? EPuzzleResult::Solved : EPuzzleResult::Wrong);
		UpdateLook();
	}
	else if (Phase == EPhase::Error && PhaseTime >= ErrorTime)
	{
		Entered.Reset();
		SetPhase(EPhase::Typing);
		UpdateLook();
	}
}

#undef LOCTEXT_NAMESPACE
