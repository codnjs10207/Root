#pragma once

#include "CoreMinimal.h"
#include "Building/RootBuilding.h"
#include "Interaction/RootInteractable.h"
#include "RootTreasureChest.generated.h"

class ARootPlayerState;
class UPointLightComponent;
class URootChestData;
class URootEmitterComponent;
class URootInventoryComponent;
struct FRootChestGrade;

// 던전에서 캐거나 상점에서 산 낡은 보물 상자. 열쇠로 한 번 열면 그 뒤로는 물건을 넣어 두는 상자로 쓰고, 재배치도 할 수 있음
UCLASS()
class ROOT_API ARootTreasureChest : public ARootBuilding, public IRootInteractable
{
	GENERATED_BODY()

public:
	ARootTreasureChest();

	// 가방의 상자 하나를 플레이어 앞에 놓고 열쇠로 엶. 놓을 수 없거나 열쇠가 없으면 알림만 띄움
	static void OpenFromBag(APawn& Opener, URootItemData& ChestItem);

	virtual void Tick(float DeltaSeconds) override;

	virtual void Interact(APawn* Interactor) override;
	virtual FText GetInteractionText(const APawn* Interactor) const override;

	virtual TArray<FRootItemStack> GetStoredItems() const override;
	virtual void RestoreStoredItems(const TArray<FRootItemStack>& Items) override;
	virtual int32 GetSavedStage() const override { return GradeIndex; }
	virtual void RestoreSavedStage(int32 SavedStage) override;

protected:
	// 상자 안의 물건을 보관하는 칸
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Chest")
	TObjectPtr<URootInventoryComponent> Storage;

	// 원점이 뒤쪽 경첩에 있음
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Chest")
	TObjectPtr<UStaticMeshComponent> Lid;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Chest")
	TObjectPtr<UStaticMeshComponent> LootPile;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Chest")
	TObjectPtr<UStaticMeshComponent> Beam;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Chest")
	TObjectPtr<UPointLightComponent> Glow;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Chest")
	TObjectPtr<URootEmitterComponent> Glitter;

	UPROPERTY(EditDefaultsOnly, Category = "Chest")
	TObjectPtr<URootChestData> ChestData;

private:
	const FRootChestGrade* GetGrade() const;
	void Unlock(APawn& Opener, URootChestData& NewChestData);
	void FillLoot(ARootPlayerState& Opener);

	// 등급에 맞는 빛과 내용물의 모습을 입힘
	void ApplyGrade();
	void SetLidAngle(float Angle);
	void ShowContents();

	// 여는 장면이 끝나면 상자 창을 띄울 플레이어
	TWeakObjectPtr<APawn> Viewer;

	int32 GradeIndex = INDEX_NONE;
	float OpenTime = 0.0f;
};
