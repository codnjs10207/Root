#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "RootFarmGrid.generated.h"

class ARootFarmTile;
class UInstancedStaticMeshComponent;
class URootMapMarkerComponent;
struct FRootFarmGridSave;

// 맵에 하나 놓으면 게임 시작 시 Columns x Rows 만큼 농사 타일을 생성
UCLASS()
class ROOT_API ARootFarmGrid : public AActor
{
	GENERATED_BODY()

public:
	ARootFarmGrid();

	FRootFarmGridSave GetState() const;
	void RestoreState(const FRootFarmGridSave& State);

protected:
	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void BeginPlay() override;

	UPROPERTY(EditAnywhere, Category = "Farming", meta = (ClampMin = "1", ClampMax = "30"))
	int32 Columns = 5;

	UPROPERTY(EditAnywhere, Category = "Farming", meta = (ClampMin = "1", ClampMax = "30"))
	int32 Rows = 5;

	UPROPERTY(EditAnywhere, Category = "Farming")
	TSubclassOf<ARootFarmTile> TileClass;

	// 에디터에서 타일이 놓일 자리를 보여 줌. 게임에서는 숨김
	UPROPERTY(VisibleAnywhere, Category = "Farming")
	TObjectPtr<UInstancedStaticMeshComponent> Preview;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Map")
	TObjectPtr<URootMapMarkerComponent> MapMarker;

private:
	// 액터 위치를 농장 중앙으로 하는 타일의 상대 위치
	FVector GetTileOffset(int32 Column, int32 Row) const;

	// 행 우선 순서. Row * Columns + Column
	UPROPERTY(Transient)
	TArray<TObjectPtr<ARootFarmTile>> Tiles;
};
