#include "Puzzles/CerberusTerminal.h"

#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Player/NereyCharacter.h"
#include "Puzzles/ShapeParts.h"
#include "UI/LabelComponent.h"

#define LOCTEXT_NAMESPACE "Nerey"

namespace
{
	constexpr float AcceptedFont = 27.f;
}

ACerberusTerminal::ACerberusTerminal()
{
	Code = TEXT("725");
	PuzzleNumber = 4;
	ErrorTime = 5.f;

	// Гледа по +X, нулата е на стената, в средата на корпуса.
	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));
	Body = ShapeParts::Make(*this, TEXT("Body"), RootComponent, FVector(7.0, 0.0, 0.0), FVector(14.0, 60.0, 76.0));
	Body->SetCollisionResponseToChannel(ECC_Pawn, ECR_Block);
	BuildPad(RootComponent, { FVector(14.2, 0.0, 20.0), FVector2D(52.0, 28.0), 38.f, FVector(14.75, 9.0, -4.0), FVector(14.8, -22.0, -4.0) });
	// Играчът чете екрана отблизо: силна светлина би го заслепила.
	LampLight->SetIntensity(0.2f);
}

void ACerberusTerminal::Interact(ANereyCharacter& Player, UPrimitiveComponent* Part)
{
	User = &Player;
	Super::Interact(Player, Part);
}

void ACerberusTerminal::HandleAccepted()
{
	// Дългото съобщение е на шест реда.
	Display->FontSize = AcceptedFont;
	if (User.IsValid())
	{
		User->RememberCode(Code);
	}
}

void ACerberusTerminal::HandleRestored()
{
	Display->FontSize = AcceptedFont;
	Super::HandleRestored();
}

FText ACerberusTerminal::GetDisplayText() const
{
	if (IsAccepted())
	{
		return LOCTEXT("TerminalAccepted", "КОД ПРИЕТ.\nИЗСТРЕЛВАНЕТО СЕ СПИРА\nОТ РАКЕТНИЯ ОТСЕК,\nС ДВА КЛЮЧА.\nСАМОУНИЩОЖЕНИЕТО\nЕ НЕОБРАТИМО");
	}
	if (IsShowingError())
	{
		return FText::Format(LOCTEXT("TerminalWrong", "ГРЕШЕН КОД\nБЛОКИРАН: {0}"), FMath::CeilToInt32(GetErrorTimeLeft()));
	}
	return FText::Format(LOCTEXT("TerminalEnter", "ЦЕРБЕР\nВЪВЕДЕТЕ КОД\n{0}"), FText::FromString(GetDigitsText()));
}

#undef LOCTEXT_NAMESPACE
