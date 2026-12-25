#include "Inventory/RootInventoryComponent.h"

#include "Inventory/RootItemData.h"

URootInventoryComponent::URootInventoryComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void URootInventoryComponent::BeginPlay()
{
	Super::BeginPlay();

	Slots.SetNum(SlotCount);
}

int32 URootInventoryComponent::AddItem(URootItemData* Item, int32 Count)
{
	if (!Item || Count <= 0)
	{
		return 0;
	}

	const int32 MaxStack = FMath::Max(Item->MaxStack, 1);
	int32 Remaining = Count;

	// 이미 있는 묶음부터 채움
	for (FRootItemStack& Slot : Slots)
	{
		if (Remaining == 0)
		{
			break;
		}

		if (!Slot.IsEmpty() && Slot.Item.Get() == Item && Slot.Count < MaxStack)
		{
			const int32 Added = FMath::Min(Remaining, MaxStack - Slot.Count);
			Slot.Count += Added;
			Remaining -= Added;
		}
	}

	for (FRootItemStack& Slot : Slots)
	{
		if (Remaining == 0)
		{
			break;
		}

		if (Slot.IsEmpty())
		{
			Slot.Item = Item;
			Slot.Count = FMath::Min(Remaining, MaxStack);
			Remaining -= Slot.Count;
		}
	}

	const int32 TotalAdded = Count - Remaining;
	if (TotalAdded > 0)
	{
		OnInventoryChanged.Broadcast();
	}

	return TotalAdded;
}

bool URootInventoryComponent::RemoveItem(const URootItemData* Item, int32 Count)
{
	if (!Item || Count <= 0 || GetItemCount(Item) < Count)
	{
		return false;
	}

	int32 Remaining = Count;

	// 뒤쪽 칸부터 빼서 앞쪽 묶음을 유지
	for (int32 Index = Slots.Num() - 1; Index >= 0 && Remaining > 0; --Index)
	{
		FRootItemStack& Slot = Slots[Index];
		if (Slot.IsEmpty() || Slot.Item.Get() != Item)
		{
			continue;
		}

		const int32 Removed = FMath::Min(Remaining, Slot.Count);
		Slot.Count -= Removed;
		Remaining -= Removed;

		if (Slot.Count == 0)
		{
			Slot.Item = nullptr;
		}
	}

	OnInventoryChanged.Broadcast();
	return true;
}

void URootInventoryComponent::TakeFromSlot(int32 SlotIndex, int32 Count)
{
	if (!Slots.IsValidIndex(SlotIndex) || Slots[SlotIndex].IsEmpty() || Count <= 0)
	{
		return;
	}

	FRootItemStack& Slot = Slots[SlotIndex];
	Slot.Count -= FMath::Min(Count, Slot.Count);
	if (Slot.Count == 0)
	{
		Slot.Item = nullptr;
	}
	OnInventoryChanged.Broadcast();
}

void URootInventoryComponent::MoveSlot(int32 FromIndex, int32 ToIndex)
{
	if (FromIndex == ToIndex || !Slots.IsValidIndex(FromIndex) || !Slots.IsValidIndex(ToIndex) || Slots[FromIndex].IsEmpty())
	{
		return;
	}

	FRootItemStack& From = Slots[FromIndex];
	FRootItemStack& To = Slots[ToIndex];
	const int32 Moved = !To.IsEmpty() && To.Item == From.Item
		? FMath::Clamp(From.Item->MaxStack - To.Count, 0, From.Count)
		: 0;
	if (Moved > 0)
	{
		To.Count += Moved;
		From.Count -= Moved;
		if (From.Count == 0)
		{
			From.Item = nullptr;
		}
	}
	else
	{
		Swap(From, To);
	}
	OnInventoryChanged.Broadcast();
}

void URootInventoryComponent::Sort()
{
	TArray<FRootItemStack> Totals;
	for (const FRootItemStack& Slot : Slots)
	{
		if (Slot.IsEmpty())
		{
			continue;
		}

		FRootItemStack* Total = Totals.FindByPredicate([&Slot](const FRootItemStack& Other) { return Other.Item == Slot.Item; });
		if (Total)
		{
			Total->Count += Slot.Count;
		}
		else
		{
			Totals.Add(Slot);
		}
	}

	Totals.StableSort([](const FRootItemStack& A, const FRootItemStack& B)
	{
		return A.Item->ItemType != B.Item->ItemType
			? A.Item->ItemType < B.Item->ItemType
			: A.Item->DisplayName.CompareTo(B.Item->DisplayName) < 0;
	});

	TArray<FRootItemStack> Sorted;
	for (FRootItemStack& Total : Totals)
	{
		const int32 MaxStack = FMath::Max(Total.Item->MaxStack, 1);
		while (Total.Count > 0)
		{
			FRootItemStack& Stack = Sorted.Add_GetRef(Total);
			Stack.Count = FMath::Min(Total.Count, MaxStack);
			Total.Count -= Stack.Count;
		}
	}

	// 최대 묶음 수가 줄어든 뒤의 저장이라면 칸이 모자랄 수 있으므로 그대로 둠
	if (Sorted.Num() <= Slots.Num())
	{
		Sorted.SetNum(Slots.Num());
		Slots = MoveTemp(Sorted);
		OnInventoryChanged.Broadcast();
	}
}

int32 URootInventoryComponent::MoveMatchingTo(URootInventoryComponent& Target)
{
	TArray<URootItemData*> Items;
	for (const FRootItemStack& Slot : Slots)
	{
		if (!Slot.IsEmpty() && Target.GetItemCount(Slot.Item) > 0)
		{
			Items.AddUnique(Slot.Item.Get());
		}
	}

	int32 Moved = 0;
	for (URootItemData* Item : Items)
	{
		const int32 Added = Target.AddItem(Item, GetItemCount(Item));
		RemoveItem(Item, Added);
		Moved += Added;
	}

	return Moved;
}

int32 URootInventoryComponent::GetItemCount(const URootItemData* Item) const
{
	int32 Total = 0;
	for (const FRootItemStack& Slot : Slots)
	{
		if (!Slot.IsEmpty() && Slot.Item.Get() == Item)
		{
			Total += Slot.Count;
		}
	}

	return Total;
}

bool URootInventoryComponent::HasSpaceFor(const URootItemData* Item, int32 Count) const
{
	if (!Item)
	{
		return false;
	}

	const int32 MaxStack = FMath::Max(Item->MaxStack, 1);
	int32 Space = 0;
	for (const FRootItemStack& Slot : Slots)
	{
		if (Slot.IsEmpty())
		{
			Space += MaxStack;
		}
		else if (Slot.Item.Get() == Item)
		{
			Space += FMath::Max(MaxStack - Slot.Count, 0);
		}
	}

	return Space >= Count;
}

URootItemData* URootInventoryComponent::GetSelectedSeed() const
{
	const TArray<URootItemData*> Seeds = GetPlantableSeeds();
	if (Seeds.Contains(SelectedSeed.Get()))
	{
		return SelectedSeed;
	}

	return Seeds.IsEmpty() ? nullptr : Seeds[0];
}

void URootInventoryComponent::SelectNextSeed()
{
	const TArray<URootItemData*> Seeds = GetPlantableSeeds();
	if (Seeds.IsEmpty())
	{
		return;
	}

	const int32 CurrentIndex = Seeds.IndexOfByKey(GetSelectedSeed());
	SelectedSeed = Seeds[(CurrentIndex + 1) % Seeds.Num()];
	OnInventoryChanged.Broadcast();
}

TArray<URootItemData*> URootInventoryComponent::GetPlantableSeeds() const
{
	TArray<URootItemData*> Seeds;
	for (const FRootItemStack& Slot : Slots)
	{
		if (!Slot.IsEmpty() && Slot.Item->ItemType == ERootItemType::Seed && Slot.Item->CropToPlant)
		{
			Seeds.AddUnique(Slot.Item.Get());
		}
	}

	return Seeds;
}

void URootInventoryComponent::AddSlots(int32 Count)
{
	if (Count > 0 && CanAddSlots(Count))
	{
		Slots.SetNum(Slots.Num() + Count);
		OnInventoryChanged.Broadcast();
	}
}

void URootInventoryComponent::RestoreSlots(const TArray<FRootItemStack>& SavedSlots)
{
	Slots = SavedSlots;

	// 저장한 뒤 SlotCount를 줄였더라도 아이템은 버리지 않음
	Slots.SetNum(FMath::Max(SlotCount, SavedSlots.Num()));
	OnInventoryChanged.Broadcast();
}

bool URootInventoryComponent::HasItems(const TArray<FRootItemStack>& Items) const
{
	// 같은 아이템을 여러 줄로 나눠 적었을 수 있으므로 먼저 합침
	TMap<const URootItemData*, int32> RequiredCounts;
	for (const FRootItemStack& Stack : Items)
	{
		if (!Stack.IsEmpty())
		{
			RequiredCounts.FindOrAdd(Stack.Item.Get()) += Stack.Count;
		}
	}

	for (const TPair<const URootItemData*, int32>& Required : RequiredCounts)
	{
		if (GetItemCount(Required.Key) < Required.Value)
		{
			return false;
		}
	}

	return true;
}

bool URootInventoryComponent::RemoveItems(const TArray<FRootItemStack>& Items)
{
	if (!HasItems(Items))
	{
		return false;
	}

	for (const FRootItemStack& Stack : Items)
	{
		if (!Stack.IsEmpty())
		{
			RemoveItem(Stack.Item, Stack.Count);
		}
	}

	return true;
}

FText URootInventoryComponent::DescribeItems(const TArray<FRootItemStack>& Items)
{
	TArray<FText> Lines;
	for (const FRootItemStack& Stack : Items)
	{
		if (!Stack.IsEmpty())
		{
			Lines.Add(FText::Format(INVTEXT("{0} {1}"), Stack.Item->DisplayName, FText::AsNumber(Stack.Count)));
		}
	}

	return FText::Join(INVTEXT(", "), Lines);
}
