#include "Leisure/RootRumorMap.h"

#include "Dungeon/RootChestSpawner.h"
#include "Dungeon/RootDungeonInterior.h"
#include "Dungeon/RootMineral.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Inventory/RootItemData.h"
#include "Player/RootCharacter.h"

#define LOCTEXT_NAMESPACE "RootRumorMap"

void ARootRumorMap::Perform(ARootCharacter& Visitor)
{
	Finish(Visitor, DescribeDungeon());
}

FText ARootRumorMap::DescribeDungeon() const
{
	bool bHasChest = false;
	for (const ARootChestSpawner* Spawner : TActorRange<ARootChestSpawner>(GetWorld()))
	{
		FVector Location;
		bHasChest |= Spawner->GetChestLocation(Location);
	}

	TMap<const URootItemData*, int32> Counts;
	const TActorIterator<ARootDungeonInterior> Dungeon(GetWorld());
	for (const ARootMineral* Mineral : TActorRange<ARootMineral>(GetWorld()))
	{
		if (!Mineral->IsMined() && Mineral->GetMainDrop() && Dungeon && Dungeon->Contains(*Mineral))
		{
			++Counts.FindOrAdd(Mineral->GetMainDrop());
		}
	}

	TArray<FText> Lines;
	Lines.Add(bHasChest ? LOCTEXT("Chest", "안쪽에서 보물 상자를 봤다는 대원이 있습니다.")
		: LOCTEXT("NoChest", "보물 상자를 봤다는 소식은 없습니다."));
	if (Counts.IsEmpty())
	{
		Lines.Add(LOCTEXT("NoMineral", "캘 만한 광석은 남아 있지 않습니다."));
	}
	else
	{
		TArray<FText> Minerals;
		for (const TPair<const URootItemData*, int32>& Count : Counts)
		{
			Minerals.Add(FText::Format(LOCTEXT("Mineral", "{0} {1}곳"), Count.Key->DisplayName, FText::AsNumber(Count.Value)));
		}
		Lines.Add(FText::Format(LOCTEXT("Minerals", "표시된 광맥: {0}"), FText::Join(LOCTEXT("Comma", ", "), Minerals)));
	}
	return FText::Join(FText::FromString(TEXT("\n")), Lines);
}

#undef LOCTEXT_NAMESPACE
