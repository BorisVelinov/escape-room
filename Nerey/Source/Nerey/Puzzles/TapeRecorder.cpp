#include "Puzzles/TapeRecorder.h"

#include "Components/AudioComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Core/NereySave.h"
#include "Inventory/InventoryComponent.h"
#include "Inventory/ItemDefinition.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Player/NereyCharacter.h"
#include "Puzzles/ShapeParts.h"
#include "Sound/SoundBase.h"
#include "UI/LabelComponent.h"

#define LOCTEXT_NAMESPACE "Nerey"

namespace
{
	/** Празна лента преди първата дума и преди кода. */
	constexpr double TapeLeadIn = 1.0;
	/** Тишина, преди втората лента да се повтори. */
	constexpr double TapeRepeatPause = 4.0;
	/** Копчето сочи нагоре на позиция 3. */
	constexpr float KnobStepAngle = 50.f;
	/** Градуси в секунда. Почти празната ролка се върти по-бързо. */
	constexpr float ReelSpeeds[] = { 62.f, 100.f };
	/** Колко хлътва натиснатият клавиш, в сантиметри. */
	constexpr double ButtonTravel = 0.8;
	constexpr float VoiceVolume = 2.2f;
	/** Каква част от шума остава, докато капитанът говори. */
	constexpr float SpeechNoiseShare = 0.15f;
	const FVector KnobPlace(22.0, -11.0, 9.5);
	const FLinearColor TapeAmber(1.f, 0.5f, 0.08f);

	/** Завъртане по часовниковата стрелка за гледащия отпред. */
	float KnobAngle(int32 Position) { return (Position - 3) * KnobStepAngle; }
}

double FTapeLine::GetLength() const
{
	return FMath::Max<double>(Duration, Sound ? Sound->GetDuration() : 0.f);
}

ATapeRecorder::ATapeRecorder()
{
	PrimaryActorTick.bCanEverTick = true;
	using ShapeParts::EShape;

	Lines.SetNum(2);
	Lines[0].Text = LOCTEXT("TapeLine1", "ЦЕРБЕР слуша гласовете ни.");
	Lines[1].Text = LOCTEXT("TapeLine2", "Затова ще го кажа на стария език.");
	Lines[1].Duration = 3.5f;

	// Групите са думата от ReactorLock, набрана на телефон с копчета. Между тях има време да се запишат.
	const struct { FText Text; float Duration; } Cipher[] = {
		{ LOCTEXT("TapeCipher1", "Кодът за вратата на реактора е:"), 3.2f }, { INVTEXT("6"), 3.f }, { INVTEXT("6 6 6"), 4.f }, { INVTEXT("7 7 7"), 4.f }, { INVTEXT("3 3"), 4.f },
		{ LOCTEXT("TapeCipher6", "Кодът не са точно тези числа, а шифър."), 3.8f }, { LOCTEXT("TapeCipher7", "Може да бъде разгадан с всеки телефон с копчета."), 4.5f } };
	for (const auto& One : Cipher)
	{
		FTapeLine& Line = SecondLines.AddDefaulted_GetRef();
		Line.Text = One.Text;
		Line.Duration = One.Duration;
	}

	// Стои на бюрото и гледа по +X. Нулата е средата на гърба му долу.
	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));
	Body = ShapeParts::Make(*this, TEXT("Body"), RootComponent, FVector(11.0, 0.0, 22.0), FVector(22.0, 48.0, 44.0));
	for (const double Side : { 1.0, -1.0 })
	{
		const FString Suffix = Side > 0.0 ? TEXT("Left") : TEXT("Right");
		const FVector Center(23.0, Side * 11.5, 31.0);
		const FRotator Facing(-90.0, 0.0, 0.0);
		Spindles.Add(ShapeParts::Make(*this, *(TEXT("Spindle") + Suffix), RootComponent, Center, FVector(2.0, 2.0, 3.0), EShape::Cylinder, Facing));
		UStaticMeshComponent* Reel = ShapeParts::Make(*this, *(TEXT("Reel") + Suffix), RootComponent, Center, FVector(20.0, 20.0, 1.2), EShape::Cylinder, Facing);
		Reel->SetVisibility(false);
		Reel->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Reels.Add(Reel);
	}
	TapePath = ShapeParts::Make(*this, TEXT("TapePath"), RootComponent, FVector(23.0, 0.0, 19.5), FVector(0.6, 15.0, 0.3));
	TapePath->SetVisibility(false);
	TapePath->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	PlayButton = ShapeParts::Make(*this, TEXT("PlayButton"), RootComponent, FVector(23.0, 16.0, 9.5), FVector(2.4, 7.0, 5.0));

	KnobAxis = CreateDefaultSubobject<USceneComponent>(TEXT("KnobAxis"));
	KnobAxis->SetupAttachment(RootComponent);
	KnobAxis->SetRelativeLocation(KnobPlace);
	KnobAxis->SetRelativeRotation(FRotator(0.0, 0.0, -KnobAngle(Filter)));
	Knob = ShapeParts::Make(*this, TEXT("Knob"), KnobAxis, FVector(1.5, 0.0, 0.0), FVector(7.0, 7.0, 3.0), EShape::Cylinder, FRotator(-90.0, 0.0, 0.0));
	KnobPointer = ShapeParts::Make(*this, TEXT("KnobPointer"), KnobAxis, FVector(3.1, 0.0, 1.9), FVector(0.5, 0.9, 3.2));
	KnobPointer->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	Lamp = ShapeParts::Make(*this, TEXT("Lamp"), RootComponent, FVector(22.4, 4.5, 10.0), FVector(3.0, 3.6, 3.6), EShape::Sphere);
	LampLight = ShapeParts::MakeGlow(*this, TEXT("LampLight"), RootComponent, FVector(27.0, 4.5, 10.0), 0.05f, 70.f);
	LampLight->SetLightColor(TapeAmber);

	AddLabel(TEXT("PlayLabel"), LOCTEXT("TapePlayLabel", "ПУСК / СТОП"), FVector(22.2, 16.0, 14.4), FVector2D(12.0, 2.6), 20.f);
	AddLabel(TEXT("FilterLabel"), LOCTEXT("TapeFilterLabel", "ФИЛТЪР"), FVector(22.2, -11.0, 2.2), FVector2D(12.0, 2.6), 20.f);
	for (int32 Position = 1; Position <= FTapeFilter::Positions; ++Position)
	{
		const float Angle = FMath::DegreesToRadians(KnobAngle(Position));
		AddLabel(*FString::Printf(TEXT("Filter%d"), Position), FText::AsNumber(Position),
			FVector(22.2, KnobPlace.Y - FMath::Sin(Angle) * 6.6, KnobPlace.Z + FMath::Cos(Angle) * 6.0), FVector2D(2.6, 2.8), 25.f);
	}

	const auto MakeAudio = [this](FName Name)
	{
		UAudioComponent* Audio = CreateDefaultSubobject<UAudioComponent>(Name);
		Audio->SetupAttachment(RootComponent);
		Audio->SetRelativeLocation(FVector(24.0, 0.0, 20.0));
		Audio->bAutoActivate = false;
		return Audio;
	};
	Voice = MakeAudio(TEXT("Voice"));
	Tone = MakeAudio(TEXT("Tone"));
	Noise = MakeAudio(TEXT("Noise"));
}

void ATapeRecorder::AddLabel(const TCHAR* Name, const FText& Text, const FVector& Place, const FVector2D& Size, float Font)
{
	ULabelComponent* Label = CreateDefaultSubobject<ULabelComponent>(Name);
	Label->SetupAttachment(RootComponent);
	Label->SetRelativeLocation(Place);
	Label->Setup(Size, Font);
	Label->Text = Text;
	Labels.Add(Label);
}

void ATapeRecorder::BeginPlay()
{
	Super::BeginPlay();
	LampMaterial = Lamp->CreateDynamicMaterialInstance(0);
	if (LampMaterial)
	{
		LampMaterial->SetVectorParameterValue(TEXT("Color"), TapeAmber);
	}
	SetLamp(false);
	ButtonPlace = PlayButton->GetRelativeLocation();

	Message = FMorseMessage(Digits);
	SetTape(Loaded);
}

UPrimitiveComponent* ATapeRecorder::GetBodyPart() const { return Body; }
UPrimitiveComponent* ATapeRecorder::GetPlayPart() const { return PlayButton; }
UPrimitiveComponent* ATapeRecorder::GetKnobPart() const { return Knob; }

FText ATapeRecorder::GetInteractionPrompt(const ANereyCharacter& Player, const UPrimitiveComponent* Part) const
{
	if (Part == Knob)
	{
		return FText::Format(LOCTEXT("TapeFilter", "Филтър {0} от {1}: завърти"), Filter, FTapeFilter::Positions);
	}
	const UItemDefinition* Next = GetTapeItem(FindTape(Player));
	if (!HasTape())
	{
		return Next ? FText::Format(LOCTEXT("TapeInsert", "Сложи: {0}"), Next->DisplayName) : LOCTEXT("TapeEmpty", "Магнетофонът е празен");
	}
	if (Part != PlayButton && Next)
	{
		return FText::Format(LOCTEXT("TapeSwap", "Смени лентата с: {0}"), Next->DisplayName);
	}
	if (Part == PlayButton)
	{
		return bPlaying ? LOCTEXT("TapeStop", "Спри записа") : LOCTEXT("TapePlay", "Пусни записа");
	}
	return FText::GetEmpty();
}

void ATapeRecorder::Interact(ANereyCharacter& Player, UPrimitiveComponent* Part)
{
	if (Part == Knob)
	{
		TurnFilter();
	}
	else if (HasTape() && Part == PlayButton)
	{
		SetPlaying(!bPlaying);
	}
	else
	{
		InsertTape(Player);
	}
}

void ATapeRecorder::InsertTape(ANereyCharacter& Player)
{
	const int32 Tape = FindTape(Player);
	if (Tape > 0 && Player.GetInventory()->Remove(GetTapeItem(Tape)))
	{
		if (bPlaying)
		{
			SetPlaying(false);
		}
		// Старата лента се връща у играча: нищо не се губи.
		Player.GetInventory()->Add(GetTapeItem(Loaded));
		SetTape(Tape);
		UGameplayStatics::PlaySoundAtLocation(this, TapeSound, Body->GetComponentLocation());
	}
}

int32 ATapeRecorder::FindTape(const ANereyCharacter& Player) const
{
	const UInventoryComponent* Inventory = Player.GetInventory();
	int32 Found = 0;
	for (const int32 Tape : { 2, 1 })
	{
		const UItemDefinition* Item = GetTapeItem(Tape);
		if (Item && Tape != Loaded && Inventory->Contains(Item))
		{
			Found = Tape;
			if (Inventory->GetSelected() == Item)
			{
				break;
			}
		}
	}
	return Found;
}

void ATapeRecorder::SetTape(int32 Tape)
{
	Loaded = Tape;
	MorseStart = 2.0 * TapeLeadIn;
	for (const FTapeLine& Line : GetLines())
	{
		MorseStart += Line.GetLength();
	}
	const bool bInserted = HasTape();
	for (UStaticMeshComponent* Reel : Reels)
	{
		Reel->SetVisibility(bInserted);
	}
	TapePath->SetVisibility(bInserted);
}

void ATapeRecorder::SaveState(FActorRecord& Record) const
{
	Record.Numbers = { Loaded, Filter };
}

void ATapeRecorder::LoadState(const FActorRecord& Record)
{
	if (Record.Numbers.Num() == 2)
	{
		SetTape(FMath::Clamp(Record.Numbers[0], 0, 2));
		Filter = FMath::Clamp(Record.Numbers[1], 1, FTapeFilter::Positions);
		KnobAxis->SetRelativeRotation(FRotator(0.0, 0.0, -KnobAngle(Filter)));
	}
}

void ATapeRecorder::SetPlaying(bool bPlay)
{
	// Всяко пускане е от началото на лентата.
	bPlaying = bPlay;
	PlayTime = 0.0;
	PlayButton->SetRelativeLocation(ButtonPlace - FVector(bPlaying ? ButtonTravel : 0.0, 0.0, 0.0));
	LastLine = LastMark = INDEX_NONE;
	UGameplayStatics::PlaySoundAtLocation(this, ButtonSound, PlayButton->GetComponentLocation());
	if (bPlaying)
	{
		Speech = 1.f;
		UpdateSound(0.f);
		Noise->Play();
		return;
	}
	for (UAudioComponent* Audio : { Voice.Get(), Tone.Get(), Noise.Get() })
	{
		Audio->Stop();
	}
	SetLamp(false);
	ShowSubtitle(FText::GetEmpty());
}

void ATapeRecorder::TurnFilter()
{
	Filter = Filter % FTapeFilter::Positions + 1;
	KnobAxis->SetRelativeRotation(FRotator(0.0, 0.0, -KnobAngle(Filter)));
	UGameplayStatics::PlaySoundAtLocation(this, KnobSound, Knob->GetComponentLocation());
}

int32 ATapeRecorder::FindLine(double Time) const
{
	double Start = TapeLeadIn;
	for (int32 Index = 0; Index < GetLines().Num(); ++Index)
	{
		const double End = Start + GetLines()[Index].GetLength();
		if (Time >= Start && Time < End)
		{
			return Index;
		}
		Start = End;
	}
	return INDEX_NONE;
}

FText ATapeRecorder::GetSpokenLine() const
{
	const int32 Line = bPlaying ? FindLine(PlayTime) : INDEX_NONE;
	return Line == INDEX_NONE ? FText::GetEmpty() : GetLines()[Line].Text;
}

void ATapeRecorder::UpdateSound(float DeltaTime)
{
	const float Clarity = FTapeFilter::GetClarity(Filter);
	const bool bDisturbed = FTapeFilter::IsDisturbed(PlayTime, Filter);
	// Гласът се чува на всяка позиция: филтърът крие само кода.
	Speech = FMath::FInterpConstantTo(Speech, PlayTime < MorseStart - TapeLeadIn * 0.5 ? 1.f : 0.f, DeltaTime, 3.f);
	// Тихото никога не е точно нула: иначе Unreal спира звука и той не се връща.
	Voice->SetVolumeMultiplier(VoiceVolume);
	Tone->SetVolumeMultiplier(FMath::Max(0.001f, bDisturbed ? Clarity * 0.15f : Clarity));
	Noise->SetVolumeMultiplier(FMath::Lerp(0.8f, 0.05f, Clarity) * (bDisturbed ? 1.35f : 1.f) * FMath::Lerp(1.f, SpeechNoiseShare, Speech));
}

void ATapeRecorder::SpinReels(float DeltaTime)
{
	// Моторът набира ход за половин секунда. Лентата минава отляво надясно, ролките се въртят обратно на часовника.
	const float Pace = FMath::Min(1.f, static_cast<float>(PlayTime) * 2.f);
	for (int32 Index = 0; Index < Reels.Num(); ++Index)
	{
		Reels[Index]->AddRelativeRotation(FRotator(0.0, 0.0, ReelSpeeds[Index] * Pace * DeltaTime));
	}
}

void ATapeRecorder::SetLamp(bool bOn)
{
	bLampOn = bOn;
	LampLight->SetVisibility(bOn);
	if (LampMaterial)
	{
		LampMaterial->SetScalarParameterValue(TEXT("Glow"), bOn ? 9.f : 0.f);
	}
}

void ATapeRecorder::ShowSubtitle(const FText& Text) const
{
	if (ANereyCharacter* Player = Cast<ANereyCharacter>(UGameplayStatics::GetPlayerPawn(this, 0)))
	{
		const bool bNear = FVector::Dist(Player->GetActorLocation(), GetActorLocation()) < SubtitleDistance;
		Player->SetSubtitle(bNear ? Text : FText::GetEmpty());
	}
}

void ATapeRecorder::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	if (!bPlaying)
	{
		return;
	}
	PlayTime += DeltaTime;
	if (HasSecondTape() && PlayTime > MorseStart + TapeRepeatPause)
	{
		PlayTime = 0.0;
		LastLine = INDEX_NONE;
	}
	UpdateSound(DeltaTime);
	SpinReels(DeltaTime);

	const int32 Line = FindLine(PlayTime);
	if (Line != LastLine)
	{
		LastLine = Line;
		if (Line != INDEX_NONE && GetLines()[Line].Sound)
		{
			Voice->SetSound(GetLines()[Line].Sound);
			Voice->Play();
		}
	}
	const FText Spoken = GetSpokenLine();
	ShowSubtitle(Spoken.IsEmpty() ? Spoken : FText::Format(LOCTEXT("TapeSubtitle", "Капитанът: {0}"), Spoken));

	if (HasSecondTape())
	{
		return;
	}
	const double MorseTime = GetMorseTime();
	const int32 Mark = Message.FindMark(MorseTime);
	if (Mark != LastMark)
	{
		LastMark = Mark;
		if (Mark != INDEX_NONE)
		{
			Tone->SetSound(Message.GetMarks()[Mark].bDash ? DashSound : DotSound);
			Tone->Play();
		}
	}
	const bool bOn = MorseTime >= 0.0 && FTapeFilter::IsLampOn(Mark != INDEX_NONE, PlayTime, Filter);
	if (bOn != bLampOn)
	{
		SetLamp(bOn);
	}
}

#undef LOCTEXT_NAMESPACE
