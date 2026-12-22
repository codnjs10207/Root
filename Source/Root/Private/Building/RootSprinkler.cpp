#include "Building/RootSprinkler.h"

#include "Components/StaticMeshComponent.h"
#include "Farming/RootFarmTile.h"

ARootSprinkler::ARootSprinkler()
{
	Mesh->SetRelativeScale3D(FVector(0.3f, 0.3f, 0.8f));
	Mesh->SetRelativeLocation(FVector(0.0f, 0.0f, 40.0f));
}

void ARootSprinkler::WorkOnTile(ARootFarmTile& Tile)
{
	Tile.WaterIfNeeded();
}
