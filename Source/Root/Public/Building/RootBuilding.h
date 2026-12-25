#pragma once

#include "CoreMinimal.h"
#include "Farming/RootFarmTile.h"
#include "GameFramework/Actor.h"
#include "Inventory/RootInventoryComponent.h"
#include "RootBuilding.generated.h"

class URootBuildableData;
class UStaticMeshComponent;

// 플레이어가 그리드에 짓는 건물. 그대로 쓰면 기능 없는 장식이나 벽
UCLASS()
class ROOT_API ARootBuilding : public AActor
{
	GENERATED_BODY()

public:
	static constexpr float GridSize = 100.0f;

	ARootBuilding();

	static ARootBuilding* Spawn(UWorld* World, URootBuildableData* BuildingData, const FTransform& Transform);

	// 맵에 직접 놓은 건물이면 nullptr
	URootBuildableData* GetData() const { return Data; }
	const UStaticMeshComponent* GetMesh() const { return Mesh; }

	virtual float GetPowerSupply() const { return 0.0f; }
	float GetPowerDemand() const { return PowerDemand; }

	// 안에 든 아이템. 저장하거나 철거할 때 사용
	virtual TArray<FRootItemStack> GetStoredItems() const { return {}; }
	virtual void RestoreStoredItems(const TArray<FRootItemStack>& Items) {}

	// 건물마다 뜻이 다른 단계(상자의 등급, 온실의 크기 등). INDEX_NONE이면 저장할 것이 없음
	virtual int32 GetSavedStage() const { return INDEX_NONE; }
	virtual void RestoreSavedStage(int32 SavedStage) {}

	// 건물에 딸린 밭의 상태
	virtual TArray<FRootFarmTileState> GetTileStates() const { return {}; }
	virtual void RestoreTileStates(const TArray<FRootFarmTileState>& States) {}

	// 철거하면 돌려받는 재료. 안에 든 아이템은 빼고 셈
	virtual TArray<FRootItemStack> GetRefund() const;

	// 차지하는 칸 수. 데이터가 없으면 0
	virtual FIntPoint GetSizeInTiles() const;

protected:
	// 생성자에서 Art/Props의 메시와 머티리얼을 이름으로 찾아 지정. 메시는 원점이 바닥에 있어야 함
	void SetBuildingArt(const TCHAR* MeshName, const TCHAR* MaterialName);

	// 전력을 쓰지 않거나, 맵 전체의 공급이 수요보다 크거나 같으면 true
	bool IsPowered() const;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Building")
	TObjectPtr<USceneComponent> SceneRoot;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Building")
	TObjectPtr<UStaticMeshComponent> Mesh;

	UPROPERTY(EditDefaultsOnly, Category = "Power", meta = (ClampMin = "0"))
	float PowerDemand = 0.0f;

private:
	UPROPERTY(Transient)
	TObjectPtr<URootBuildableData> Data;
};
