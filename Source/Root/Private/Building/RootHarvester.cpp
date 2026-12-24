#include "Building/RootHarvester.h"

#include "Farming/RootFarmTile.h"
#include "Inventory/RootItemPickup.h"

ARootHarvester::ARootHarvester()
{
	SetBuildingArt(TEXT("SM_Harvester"), TEXT("M_Facility2"));
}

void ARootHarvester::WorkOnTile(ARootFarmTile& Tile)
{
	if (Tile.IsMature())
	{
		const FVector OutputLocation = GetActorLocation() + GetActorForwardVector() * GridSize;
		ARootItemPickup::SpawnDropAt(GetWorld(), Tile.TakeHarvest(), OutputLocation);
	}
}
