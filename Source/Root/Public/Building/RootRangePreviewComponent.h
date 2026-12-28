#pragma once

#include "CoreMinimal.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "RootRangePreviewComponent.generated.h"

class ARootBuilding;
class UMaterialInstanceDynamic;
class UMaterialInterface;
struct FCollisionQueryParams;

// 시설을 놓을 자리를 고르는 동안 시설이 닿는 범위를 바닥에 초록 칸으로 보여 줌
UCLASS()
class ROOT_API URootRangePreviewComponent : public UInstancedStaticMeshComponent
{
	GENERATED_BODY()

public:
	URootRangePreviewComponent();

	void SetBuilding(const ARootBuilding& Building);

	// 시설이 Location에 놓였을 때 닿는 칸을 보여 줌. QueryParams에는 바닥을 찾을 때 지나칠 액터를 넣음
	void ShowAt(const FVector& Location, FCollisionQueryParams QueryParams);

private:
	// 일할 밭의 칸. 밭과 겹치는 바닥 칸을 빼는 데 쓸 가까운 밭의 자리도 함께 구함
	void AddFarmTiles(const FVector& Location, TArray<FTransform>& OutCells, TArray<FVector2D>& OutNearbyTiles) const;
	void AddFloorCells(const FVector& Location, FCollisionQueryParams& QueryParams, const TArray<FVector2D>& NearbyTiles,
		TArray<FTransform>& OutCells) const;

	// Center 아래의 바닥 높이. 거신의 머리 밖이라 바닥이 없으면 false
	bool FindFloor(const FVector& Center, FCollisionQueryParams& QueryParams, double& OutHeight) const;

	UPROPERTY()
	TObjectPtr<UMaterialInterface> CellMaterial;

	float HalfSize = 0.0f;
	bool bWorksOnFarmTiles = false;

	// 밑에 작물을 심을 수 있는 시설이면 가운데 칸도 보여 줌
	bool bShowCenter = false;

	// 자리가 바뀔 때만 칸을 다시 놓음
	TOptional<FVector> ShownLocation;
};
