#include "Combat/RootArmoryComponent.h"

#include "Combat/RootWeaponData.h"
#include "Core/RootPlayerState.h"
#include "Inventory/RootInventoryComponent.h"
#include "Inventory/RootItemData.h"
#include "Quest/RootQuestComponent.h"

URootArmoryComponent::URootArmoryComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
	State.QuickSlots.SetNum(QuickSlotCount);
}

void URootArmoryComponent::BeginPlay()
{
	Super::BeginPlay();

	GetInventory()->OnInventoryChanged.AddDynamic(this, &URootArmoryComponent::HandleInventoryChanged);
}

URootInventoryComponent* URootArmoryComponent::GetInventory() const
{
	return CastChecked<ARootPlayerState>(GetOwner())->GetInventory();
}

URootItemData* URootArmoryComponent::GetSlotWeapon(int32 SlotIndex) const
{
	return State.QuickSlots.IsValidIndex(SlotIndex) ? State.QuickSlots[SlotIndex].Get() : nullptr;
}

void URootArmoryComponent::Equip(int32 SlotIndex, URootItemData* Weapon)
{
	if (!State.QuickSlots.IsValidIndex(SlotIndex) || !Weapon || !Weapon->WeaponData || GetInventory()->GetItemCount(Weapon) <= 0)
	{
		return;
	}

	for (TObjectPtr<URootItemData>& Registered : State.QuickSlots)
	{
		if (Registered == Weapon)
		{
			Registered = nullptr;
		}
	}
	State.QuickSlots[SlotIndex] = Weapon;
	State.ActiveSlot = SlotIndex;
	State.bPutAway = false;
	OnArmoryChanged.Broadcast();
}

void URootArmoryComponent::EquipAnywhere(URootItemData* Weapon)
{
	int32 SlotIndex = State.QuickSlots.IndexOfByKey(Weapon);
	if (SlotIndex == INDEX_NONE)
	{
		SlotIndex = State.QuickSlots.IndexOfByKey(nullptr);
	}
	Equip(SlotIndex == INDEX_NONE ? State.ActiveSlot : SlotIndex, Weapon);
}

void URootArmoryComponent::Unequip(int32 SlotIndex)
{
	if (GetSlotWeapon(SlotIndex))
	{
		State.QuickSlots[SlotIndex] = nullptr;
		OnArmoryChanged.Broadcast();
	}
}

bool URootArmoryComponent::SelectSlot(int32 SlotIndex)
{
	const bool bSameSlot = SlotIndex == State.ActiveSlot;
	if (!State.QuickSlots.IsValidIndex(SlotIndex) || (bSameSlot && !GetSlotWeapon(SlotIndex)))
	{
		return false;
	}

	State.ActiveSlot = SlotIndex;
	State.bPutAway = bSameSlot && !State.bPutAway;
	OnArmoryChanged.Broadcast();
	return true;
}

int32 URootArmoryComponent::GetTierIndex(const URootItemData* Weapon) const
{
	const int32* TierIndex = State.Tiers.Find(Weapon);
	return TierIndex ? *TierIndex : 0;
}

const FRootWeaponTier* URootArmoryComponent::GetTier(const URootItemData* Weapon) const
{
	if (!Weapon || !Weapon->WeaponData || Weapon->WeaponData->Tiers.IsEmpty())
	{
		return nullptr;
	}

	// 데이터에서 단계를 줄여도 마지막 단계로 읽음
	const TArray<FRootWeaponTier>& Tiers = Weapon->WeaponData->Tiers;
	return &Tiers[FMath::Clamp(GetTierIndex(Weapon), 0, Tiers.Num() - 1)];
}

const FRootWeaponTier* URootArmoryComponent::GetNextTier(const URootItemData* Weapon) const
{
	const int32 NextIndex = GetTierIndex(Weapon) + 1;
	return Weapon && Weapon->WeaponData && Weapon->WeaponData->Tiers.IsValidIndex(NextIndex)
		? &Weapon->WeaponData->Tiers[NextIndex]
		: nullptr;
}

ERootUpgradeResult URootArmoryComponent::Upgrade(URootItemData* Weapon)
{
	const FRootWeaponTier* NextTier = GetNextTier(Weapon);
	if (!NextTier || !GetInventory()->RemoveItems(NextTier->Cost))
	{
		return ERootUpgradeResult::NotAvailable;
	}

	if (FMath::FRand() < NextTier->FailChance)
	{
		return ERootUpgradeResult::Failed;
	}

	State.Tiers.Add(Weapon, GetTierIndex(Weapon) + 1);
	OnArmoryChanged.Broadcast();
	URootQuestComponent::Report(this, ERootQuestGoal::Upgrade);
	return ERootUpgradeResult::Succeeded;
}

void URootArmoryComponent::RestoreState(const FRootArmoryState& SavedState)
{
	State = SavedState;
	State.QuickSlots.SetNum(QuickSlotCount);
	State.ActiveSlot = FMath::Clamp(State.ActiveSlot, 0, QuickSlotCount - 1);
	HandleInventoryChanged();
	OnArmoryChanged.Broadcast();
}

void URootArmoryComponent::GrantStartingWeapon(URootItemData* Weapon, int32 TierIndex)
{
	if (!Weapon || !Weapon->WeaponData || GetInventory()->AddItem(Weapon, 1) == 0)
	{
		return;
	}

	if (TierIndex > 0)
	{
		State.Tiers.Add(Weapon, TierIndex);
	}
	Equip(0, Weapon);
}

void URootArmoryComponent::HandleInventoryChanged()
{
	bool bRemoved = false;
	for (TObjectPtr<URootItemData>& Registered : State.QuickSlots)
	{
		if (Registered && GetInventory()->GetItemCount(Registered) <= 0)
		{
			Registered = nullptr;
			bRemoved = true;
		}
	}
	if (bRemoved)
	{
		OnArmoryChanged.Broadcast();
	}
}
