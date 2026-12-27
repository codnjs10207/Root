#include "Collection/RootCollectionComponent.h"

#include "Building/RootBuildableData.h"
#include "Building/RootBuilding.h"
#include "Building/RootCabinInterior.h"
#include "Collection/RootCollectionData.h"
#include "Core/RootGameState.h"
#include "Core/RootPlayerState.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Inventory/RootInventoryComponent.h"
#include "Inventory/RootItemData.h"
#include "Pet/RootPet.h"
#include "Pet/RootPetElementData.h"
#include "Quest/RootQuestComponent.h"
#include "UObject/ConstructorHelpers.h"

URootCollectionComponent::URootCollectionComponent()
{
	PrimaryComponentTick.bCanEverTick = false;

	static ConstructorHelpers::FObjectFinder<URootCollectionData> DataFinder(TEXT("/Game/Root/Data/DA_Collection"));
	Data = DataFinder.Object;
}

void URootCollectionComponent::BeginPlay()
{
	Super::BeginPlay();
	GetOwner<ARootPlayerState>()->GetInventory()->OnInventoryChanged.AddUniqueDynamic(this, &URootCollectionComponent::HandleInventoryChanged);
	HandleInventoryChanged();
}

void URootCollectionComponent::Add(const UPrimaryDataAsset* Subject)
{
	if (Subject)
	{
		State.Found.Add(Subject->GetFName());
	}
}

void URootCollectionComponent::AddEverythingOwned()
{
	HandleInventoryChanged();
	for (const TPair<TObjectPtr<URootBuildableData>, int32>& Owned : GetOwner<ARootPlayerState>()->GetFurniture())
	{
		Add(Owned.Key);
	}

	UWorld* World = GetWorld();
	for (const ARootBuilding* Building : TActorRange<ARootBuilding>(World))
	{
		Add(Building->GetData());
		for (const FRootItemStack& Stack : Building->GetStoredItems())
		{
			Add(Stack.Item);
		}
	}
	for (const ARootPet* Pet : TActorRange<ARootPet>(World))
	{
		Add(Pet->GetElement());
	}
	if (const ARootCabinInterior* Interior = ARootCabinInterior::Find(World))
	{
		Add(Interior->GetSurface(ERootRoomSurface::Wallpaper));
		Add(Interior->GetSurface(ERootRoomSurface::Flooring));
	}
	if (const ARootGameState* RootGameState = World->GetGameState<ARootGameState>())
	{
		for (const URootItemData* Relic : RootGameState->GetExhibits())
		{
			Add(Relic);
		}

		// 거두거나 캐거나 판 뒤 지금은 없는 것
		for (const FRootQuestRecord& Record : RootGameState->GetQuests()->GetState().Records)
		{
			Add(Record.Target);
		}
	}
}

FRootCollectionProgress URootCollectionComponent::Count() const
{
	FRootCollectionProgress Total;
	if (Data)
	{
		for (const FRootCollectionPage& Page : Data->Pages)
		{
			const FRootCollectionProgress Progress = Count(Page);
			Total.Count += Progress.Count;
			Total.Total += Progress.Total;
		}
	}
	return Total;
}

FRootCollectionProgress URootCollectionComponent::Count(const FRootCollectionPage& Page) const
{
	FRootCollectionProgress Progress;
	for (const FRootCollectionSection& Section : Page.Sections)
	{
		Progress.Total += Section.Entries.Num();
		for (const FRootCollectionEntry& Entry : Section.Entries)
		{
			Progress.Count += HasFound(Entry.GetId()) ? 1 : 0;
		}
	}
	return Progress;
}

void URootCollectionComponent::HandleInventoryChanged()
{
	for (const FRootItemStack& Stack : GetOwner<ARootPlayerState>()->GetInventory()->GetSlots())
	{
		if (!Stack.IsEmpty())
		{
			Add(Stack.Item);
		}
	}
}
