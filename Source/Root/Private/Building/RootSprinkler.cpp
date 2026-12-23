#include "Building/RootSprinkler.h"

#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Farming/RootFarmTile.h"
#include "UObject/ConstructorHelpers.h"

ARootSprinkler::ARootSprinkler()
{
	static ConstructorHelpers::FObjectFinder<UStaticMesh> SprinklerMesh(TEXT("/Game/Root/Art/Props/SM_Sprinkler.SM_Sprinkler"));
	Mesh->SetStaticMesh(SprinklerMesh.Object);
	Mesh->SetRelativeScale3D(FVector::OneVector);
	Mesh->SetRelativeLocation(FVector::ZeroVector);
}

void ARootSprinkler::WorkOnTile(ARootFarmTile& Tile)
{
	Tile.WaterIfNeeded();
}
