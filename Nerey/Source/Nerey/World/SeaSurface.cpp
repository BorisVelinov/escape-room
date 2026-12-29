#include "World/SeaSurface.h"

#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UObject/ConstructorHelpers.h"

ASeaSurface::ASeaSurface()
{
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Sphere(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Plane(TEXT("/Engine/BasicShapes/Plane.Plane"));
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
	// Куполът е с радиус 400 метра, водата стига до него.
	Sky = Make(TEXT("Sky"), Sphere.Object, FVector(800.0));
	Water = Make(TEXT("Water"), Plane.Object, FVector(800.0, 800.0, 1.0));
	SetHidden(true);
}

void ASeaSurface::BeginPlay()
{
	Super::BeginPlay();
	for (UStaticMeshComponent* Part : { Sky.Get(), Water.Get() })
	{
		Looks.Add(Part->CreateDynamicMaterialInstance(0));
	}
}

void ASeaSurface::Show(bool bShown, bool bGrey)
{
	SetActorHiddenInGame(!bShown);
	for (UMaterialInstanceDynamic* Look : Looks)
	{
		if (Look)
		{
			Look->SetScalarParameterValue(TEXT("Grey"), bGrey ? 1.f : 0.f);
		}
	}
}
