#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "RootArmoryComponent.generated.h"

class URootInventoryComponent;
class URootItemData;
class URootWeaponData;
struct FRootWeaponTier;

// 무기의 강화 단계와 퀵슬롯. 그대로 저장됨
USTRUCT()
struct FRootArmoryState
{
	GENERATED_BODY()

	// 강화한 적이 없는 무기는 들어 있지 않음
	UPROPERTY()
	TMap<TObjectPtr<URootItemData>, int32> Tiers;

	UPROPERTY()
	TArray<TObjectPtr<URootItemData>> QuickSlots;

	UPROPERTY()
	int32 ActiveSlot = 0;

	// 고른 칸의 무기를 넣고 맨손으로 있음
	UPROPERTY()
	bool bPutAway = false;
};

enum class ERootUpgradeResult : uint8
{
	NotAvailable,
	Failed,
	Succeeded
};

DECLARE_MULTICAST_DELEGATE(FRootArmoryChanged);

// 가방에 있는 무기를 퀵슬롯에 등록하고 강화함. PlayerState에 붙음
UCLASS(ClassGroup = (Root))
class ROOT_API URootArmoryComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	static constexpr int32 QuickSlotCount = 4;

	URootArmoryComponent();

	URootItemData* GetSlotWeapon(int32 SlotIndex) const;
	int32 GetActiveSlot() const { return State.ActiveSlot; }
	bool IsPutAway() const { return State.bPutAway; }

	// 지금 손에 든 무기. 고른 칸이 비었거나 무기를 넣었으면 nullptr
	URootItemData* GetActiveWeapon() const { return State.bPutAway ? nullptr : GetSlotWeapon(State.ActiveSlot); }

	// 등록하면서 바로 손에 듦. 다른 칸에 있던 같은 무기는 이 칸으로 옮겨짐
	void Equip(int32 SlotIndex, URootItemData* Weapon);

	// 이미 등록된 칸이나 첫 번째 빈칸에 등록. 빈칸이 없으면 지금 고른 칸을 바꿈
	void EquipAnywhere(URootItemData* Weapon);
	void Unequip(int32 SlotIndex);

	// 들고 있는 칸을 다시 고르면 무기를 넣고, 한 번 더 고르면 다시 듦. 바뀐 것이 없으면 false
	bool SelectSlot(int32 SlotIndex);

	// 강화하지 않은 무기는 0
	int32 GetTierIndex(const URootItemData* Weapon) const;

	// 무기가 아니면 nullptr
	const FRootWeaponTier* GetTier(const URootItemData* Weapon) const;

	// 마지막 단계까지 강화했으면 nullptr
	const FRootWeaponTier* GetNextTier(const URootItemData* Weapon) const;

	// 재료는 실패해도 사라짐
	ERootUpgradeResult Upgrade(URootItemData* Weapon);

	const FRootArmoryState& GetState() const { return State; }
	void RestoreState(const FRootArmoryState& SavedState);

	// 무기가 없던 때의 저장과 새 게임에서 처음 무기를 받을 때 사용
	void GrantStartingWeapon(URootItemData* Weapon, int32 TierIndex);

	FRootArmoryChanged OnArmoryChanged;

protected:
	virtual void BeginPlay() override;

private:
	URootInventoryComponent* GetInventory() const;

	// 버리거나 판 무기를 퀵슬롯에서 뺌
	UFUNCTION()
	void HandleInventoryChanged();

	UPROPERTY(Transient)
	FRootArmoryState State;
};
