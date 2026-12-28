#include "Building/RootHarvester.h"

#include "Building/RootSprinkler.h"
#include "Farming/RootFarmTile.h"
#include "Inventory/RootItemPickup.h"

ARootHarvester::ARootHarvester()
{
	SetBuildingArt(TEXT("SM_Harvester"), TEXT("M_Facility2"));
}

bool ARootHarvester::CanShareTile(const ARootBuilding& Other) const
{
	return Other.IsA<ARootSprinkler>();
}

void ARootHarvester::WorkOnTile(ARootFarmTile& Tile)
{
	if (Tile.IsMature())
	{
		const FVector OutputLocation = GetActorLocation() + GetActorForwardVector() * GridSize;
		FRootItemStack MutantStack;
		MutantStack.Item = Tile.GetMutantItem();
		MutantStack.Count = MutantStack.Item ? 1 : 0;

		ARootItemPickup::SpawnDropAt(GetWorld(), Tile.TakeHarvest(), OutputLocation);
		if (!MutantStack.IsEmpty())
		{
			ARootItemPickup::SpawnDropAt(GetWorld(), MutantStack, OutputLocation);
		}
	}
}
