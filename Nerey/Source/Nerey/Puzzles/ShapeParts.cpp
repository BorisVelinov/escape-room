#include "Puzzles/ShapeParts.h"

#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/Actor.h"
#include "UObject/ConstructorHelpers.h"

UStaticMeshComponent* ShapeParts::Make(AActor& Owner, FName Name, USceneComponent* Parent, const FVector& Center, const FVector& Size, EShape Shape, const FRotator& Rotation)
{
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cylinder(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Sphere(TEXT("/Engine/BasicShapes/Sphere.Sphere"));

	// Формите на Unreal са по 100 см.
	UStaticMeshComponent* Part = Owner.CreateDefaultSubobject<UStaticMeshComponent>(Name);
	Part->SetupAttachment(Parent);
	Part->SetStaticMesh(Shape == EShape::Cube ? Cube.Object : Shape == EShape::Cylinder ? Cylinder.Object : Sphere.Object);
	Part->SetRelativeLocationAndRotation(Center, Rotation);
	Part->SetRelativeScale3D(Size / 100.0);
	Part->SetMobility(EComponentMobility::Movable);
	Part->SetCollisionProfileName(TEXT("BlockAllDynamic"));
	Part->SetCollisionResponseToChannel(ECC_Pawn, ECR_Ignore);
	return Part;
}

UPointLightComponent* ShapeParts::MakeGlow(AActor& Owner, FName Name, USceneComponent* Parent, const FVector& Place, float Candelas, float Radius)
{
	UPointLightComponent* Light = Owner.CreateDefaultSubobject<UPointLightComponent>(Name);
	Light->SetupAttachment(Parent);
	Light->SetRelativeLocation(Place);
	Light->SetIntensityUnits(ELightUnits::Candelas);
	Light->SetIntensity(Candelas);
	Light->SetAttenuationRadius(Radius);
	Light->SetCastShadows(false);
	Light->SetVisibility(false);
	return Light;
}
