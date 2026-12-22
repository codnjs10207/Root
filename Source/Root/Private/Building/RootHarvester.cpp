#include "Building/RootHarvester.h"

#include "Farming/RootFarmTile.h"
#include "Inventory/RootItemPickup.h"

void ARootHarvester::WorkOnTile(ARootFarmTile& Tile)
{
	if (Tile.IsMature())
	{
		const FVector OutputLocation = GetActorLocation() + GetActorForwardVector() * GridSize;
		ARootItemPickup::SpawnDropAt(GetWorld(), Tile.TakeHarvest(), OutputLocation);
	}
}
