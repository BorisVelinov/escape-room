#include "World/SeaSurface.h"

#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UObject/ConstructorHelpers.h"

ASeaSurface::ASeaSurface()
{
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Sphere(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));
	const auto Make = [this](const FName Name, UStaticMesh* Mesh, const FVector& Scale)
	{
		UStaticMeshComponent* Part = CreateDefaultSubobject<UStaticMeshComponent>(Name);
		Part->SetupAttachment(RootComponent);
		Part->SetStaticMesh(Mesh);
		Part->SetRelativeScale3D(Scale);
		Part->SetMobility(EComponentMobility::Movable);
		Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Part->SetCastShadow(false);
		Part->bAffectDistanceFieldLighting = false;
		Part->bAffectDynamicIndirectLighting = false;
		return Part;
	};
	// Окото винаги е почти в средата на купола.
	Sky = Make(TEXT("Sky"), Sphere.Object, FVector(800.0));
	SetHidden(true);
}

void ASeaSurface::BeginPlay()
{
	Super::BeginPlay();
	Look = Sky->CreateDynamicMaterialInstance(0);
}

void ASeaSurface::Show(bool bShown, bool bGrey)
{
	SetActorHiddenInGame(!bShown);
	if (Look)
	{
		Look->SetScalarParameterValue(TEXT("Grey"), bGrey ? 1.f : 0.f);
	}
}

void ASeaSurface::SetEyes(double Meters)
{
	if (Look)
	{
		Look->SetScalarParameterValue(TEXT("High"), Meters);
	}
}
