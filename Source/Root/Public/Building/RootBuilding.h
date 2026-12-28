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

	// 시설이 닿는 네모난 범위의 절반 크기. 놓을 자리를 고를 때 보여 줌. 0이면 범위가 없음
	virtual float GetRangeHalfSize() const { return 0.0f; }

	// Location이 Center에 놓은 시설의 범위 안인지 확인. 밭의 칸에 맞춰 네모로 재고, 높이는 보지 않음
	static bool IsInRange(const FVector& Center, const FVector& Location, float HalfSize);

	// 살수기의 분사구처럼 Mesh와 따로 움직이는 부분. 설치 미리보기에 함께 보여 줌
	virtual const UStaticMeshComponent* GetMovingMesh() const { return nullptr; }

	// Other와 같은 칸의 가운데에 함께 놓을 수 있으면 true. 서로 겹치지 않는 모양끼리만 허용
	virtual bool CanShareTile(const ARootBuilding& Other) const { return false; }

	// 시설의 중심에서 Offset만큼 떨어진 작물과 겹치지 않으면 true. 밑이 비어 있는 시설만 허용
	virtual bool LeavesRoomForCrop(const FVector& Offset) const { return false; }

	// 범위 안의 밭에 일하는 시설이면 true
	virtual bool WorksOnFarmTiles() const { return false; }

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
