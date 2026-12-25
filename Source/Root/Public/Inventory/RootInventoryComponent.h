#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "RootInventoryComponent.generated.h"

class URootItemData;

USTRUCT(BlueprintType)
struct FRootItemStack
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Inventory")
	TObjectPtr<URootItemData> Item;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Inventory")
	int32 Count = 0;

	bool IsEmpty() const { return !Item || Count <= 0; }
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FRootInventoryChangedSignature);

UCLASS(ClassGroup = (Root), meta = (BlueprintSpawnableComponent))
class ROOT_API URootInventoryComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	URootInventoryComponent();

	// 실제로 들어간 개수를 반환. 가방이 가득 차면 요청한 개수보다 적을 수 있음
	UFUNCTION(BlueprintCallable, Category = "Inventory")
	int32 AddItem(URootItemData* Item, int32 Count);

	// 개수가 모자라면 하나도 빼지 않고 false 반환
	UFUNCTION(BlueprintCallable, Category = "Inventory")
	bool RemoveItem(const URootItemData* Item, int32 Count);

	// 한 칸에서만 뺌
	void TakeFromSlot(int32 SlotIndex, int32 Count);

	// 같은 아이템이면 합치고, 다르면 두 칸을 서로 바꿈
	void MoveSlot(int32 FromIndex, int32 ToIndex);

	// 같은 아이템을 한 묶음으로 모으고 종류와 이름 순서로 앞에서부터 채움
	void Sort();

	// Target에 이미 있는 아이템만 들어가는 만큼 옮기고, 옮긴 개수를 반환
	int32 MoveMatchingTo(URootInventoryComponent& Target);

	bool HasItems(const TArray<FRootItemStack>& Items) const;

	// 하나라도 모자라면 아무것도 빼지 않고 false 반환
	bool RemoveItems(const TArray<FRootItemStack>& Items);

	// 재료 목록을 "구리 5, 석영 2" 모양으로 표시
	static FText DescribeItems(const TArray<FRootItemStack>& Items);

	UFUNCTION(BlueprintPure, Category = "Inventory")
	int32 GetItemCount(const URootItemData* Item) const;

	// 요청한 개수가 전부 들어갈 수 있는지 확인
	UFUNCTION(BlueprintPure, Category = "Inventory")
	bool HasSpaceFor(const URootItemData* Item, int32 Count) const;

	// 고른 씨앗. 고른 적이 없거나 다 썼으면 첫 번째 씨앗, 씨앗이 없으면 nullptr
	UFUNCTION(BlueprintPure, Category = "Inventory")
	URootItemData* GetSelectedSeed() const;

	UFUNCTION(BlueprintCallable, Category = "Inventory")
	void SelectNextSeed();

	UFUNCTION(BlueprintPure, Category = "Inventory")
	const TArray<FRootItemStack>& GetSlots() const { return Slots; }

	// 최대 칸 수까지 여유가 있는지 확인
	bool CanAddSlots(int32 Count) const { return Slots.Num() + Count <= MaxSlotCount; }
	void AddSlots(int32 Count);

	void RestoreSlots(const TArray<FRootItemStack>& SavedSlots);

	UPROPERTY(BlueprintAssignable, Category = "Inventory")
	FRootInventoryChangedSignature OnInventoryChanged;

protected:
	virtual void BeginPlay() override;

	UPROPERTY(EditDefaultsOnly, Category = "Inventory", meta = (ClampMin = "1"))
	int32 SlotCount = 20;

	// 확장 팩으로 늘릴 수 있는 한계
	UPROPERTY(EditDefaultsOnly, Category = "Inventory", meta = (ClampMin = "1"))
	int32 MaxSlotCount = 30;

private:
	// 가방에 있는 심을 수 있는 씨앗을 종류별로 하나씩, 칸 순서대로 반환
	TArray<URootItemData*> GetPlantableSeeds() const;

	// 빈 칸도 포함하는 고정 길이 배열. 인덱스가 UI의 칸 번호
	UPROPERTY(Transient)
	TArray<FRootItemStack> Slots;

	UPROPERTY(Transient)
	TObjectPtr<URootItemData> SelectedSeed;
};
