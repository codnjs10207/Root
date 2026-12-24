#pragma once

#include "CoreMinimal.h"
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
