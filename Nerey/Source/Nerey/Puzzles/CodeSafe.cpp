#include "Puzzles/CodeSafe.h"

#include "Components/StaticMeshComponent.h"
#include "Puzzles/ShapeParts.h"

namespace
{
	constexpr float SafeOpenTime = 1.4f;
	constexpr float SafeOpenAngle = 115.f;
}

ACodeSafe::ACodeSafe()
{
	Code = TEXT("1409");
	PuzzleNumber = 2;
	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));

	// Сейфът гледа по +X, а нулата е средата на гърба му. Само корпусът спира играча.
	const auto MakeWall = [this](FName Name, const FVector& Center, const FVector& Size)
	{
		UStaticMeshComponent* Wall = ShapeParts::Make(*this, Name, RootComponent, Center, Size);
		Wall->SetCollisionResponseToChannel(ECC_Pawn, ECR_Block);
		Body.Add(Wall);
	};
	MakeWall(TEXT("Back"), FVector(1.5, 0.0, 0.0), FVector(3.0, 56.0, 50.0));
	MakeWall(TEXT("Top"), FVector(18.0, 0.0, 23.0), FVector(36.0, 56.0, 4.0));
	MakeWall(TEXT("Bottom"), FVector(18.0, 0.0, -23.0), FVector(36.0, 56.0, 4.0));
	MakeWall(TEXT("Left"), FVector(18.0, 26.0, 0.0), FVector(36.0, 4.0, 50.0));
	MakeWall(TEXT("Right"), FVector(18.0, -26.0, 0.0), FVector(36.0, 4.0, 50.0));

	// Гледано отпред, пантата е вляво. Частите на вратата са спрямо нея.
	Hinge = CreateDefaultSubobject<USceneComponent>(TEXT("Hinge"));
	Hinge->SetupAttachment(RootComponent);
	Hinge->SetRelativeLocation(FVector(36.0, 28.0, 0.0));
	Door = ShapeParts::Make(*this, TEXT("Door"), Hinge, FVector(2.0, -28.0, 0.0), FVector(4.0, 56.0, 50.0));
	BuildPad(Hinge, { FVector(4.2, -22.0, 17.0), FVector2D(28.0, 9.0), 62.f, FVector(4.75, -13.0, 6.0), FVector(5.0, -46.0, 17.0) });
}

void ACodeSafe::HandleRestored()
{
	Super::HandleRestored();
	OpenAlpha = 1.f;
	Hinge->SetRelativeRotation(FRotator(0.0, SafeOpenAngle, 0.0));
}

void ACodeSafe::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	if (IsAccepted() && OpenAlpha < 1.f)
	{
		OpenAlpha = FMath::Min(1.f, OpenAlpha + DeltaTime / SafeOpenTime);
		Hinge->SetRelativeRotation(FRotator(0.0, FMath::InterpEaseInOut(0.f, SafeOpenAngle, OpenAlpha, 2.f), 0.0));
	}
}
