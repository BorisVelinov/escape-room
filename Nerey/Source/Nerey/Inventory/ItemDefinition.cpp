#include "Inventory/ItemDefinition.h"

#include "Engine/StaticMesh.h"

double UItemDefinition::GetFrontOffset() const
{
	return LabelOffset > 0.f || !Mesh ? LabelOffset : Mesh->GetBoundingBox().Max.X * MeshScale.X + 0.1;
}
