#include "Puzzles/MorseCode.h"

#include "Math/RandomStream.h"

namespace
{
	constexpr int32 MarksPerDigit = 5;
	/** Чува ли се въобще нещо от записа. */
	constexpr float FaintClarity = 0.3f;
	/** Колко дълго трае едно смущение. */
	constexpr double DisturbTime = 0.19;
	/** Каква част от времето е смутена на частично ясните позиции. */
	constexpr float DisturbShare = 0.28f;
}

bool FMorseMessage::IsDash(int32 Digit, int32 Mark)
{
	// От 1 до 5 точките са отпред, от 6 до 9 отзад, а 0 е само тирета.
	return Digit == 0 || (Digit <= 5 ? Mark >= Digit : Mark < Digit - 5);
}

FString FMorseMessage::Describe(int32 Digit)
{
	TArray<FString> Signs;
	for (int32 Mark = 0; Mark < MarksPerDigit; ++Mark)
	{
		Signs.Add(IsDash(Digit, Mark) ? TEXT("−") : TEXT("·"));
	}
	return FString::Join(Signs, TEXT(" "));
}

FMorseMessage::FMorseMessage(const FString& Digits)
{
	double Time = 0.0;
	for (int32 Index = 0; Index < Digits.Len(); ++Index)
	{
		Time += Index ? DigitGap : 0.0;
		for (int32 Mark = 0; Mark < MarksPerDigit; ++Mark)
		{
			Time += Mark ? MarkGap : 0.0;
			const bool bDash = IsDash(Digits[Index] - TEXT('0'), Mark);
			const double End = Time + (bDash ? DashTime : DotTime);
			Marks.Add({ Time, End, bDash });
			Time = End;
		}
	}
	Period = Time + RepeatGap;
}

int32 FMorseMessage::FindMark(double Time) const
{
	if (Time < 0.0)
	{
		return INDEX_NONE;
	}
	const double Local = FMath::Fmod(Time, Period);
	return Marks.IndexOfByPredicate([Local](const FMark& Mark) { return Local >= Mark.Start && Local < Mark.End; });
}

float FTapeFilter::GetClarity(int32 Position)
{
	switch (Position)
	{
	case 4: return 1.f;
	case 3:
	case 5: return 0.55f;
	case 2: return 0.1f;
	default: return 0.f;
	}
}

bool FTapeFilter::IsDisturbed(double Time, int32 Position)
{
	const float Clarity = GetClarity(Position);
	if (Clarity >= 1.f)
	{
		return false;
	}
	// Едно и също за звука и за лампичката, затова идва от времето, а не от случайно число.
	const uint32 Cell = static_cast<uint32>(FMath::FloorToInt64(Time / DisturbTime));
	FRandomStream Noise(static_cast<int32>(HashCombineFast(GetTypeHash(Cell), GetTypeHash(Position))));
	Noise.GetFraction();
	return Noise.GetFraction() < (Clarity < FaintClarity ? 0.5f : DisturbShare);
}

bool FTapeFilter::IsLampOn(bool bTone, double Time, int32 Position)
{
	const bool bDisturbed = IsDisturbed(Time, Position);
	// Далеч от вярната позиция лампичката не казва нищо за кода.
	return GetClarity(Position) < FaintClarity ? bDisturbed : bTone != bDisturbed;
}
