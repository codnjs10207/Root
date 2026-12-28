#pragma once

#include "Components/ActorComponent.h"
#include "CoreMinimal.h"
#include "RootDungeonSpawnComponent.generated.h"

class ARootEnemySpawner;
class ARootMineral;
class URootItemData;

// 바닥보다 높거나 낮은 곳의 범위와 높이. 던전 액터 기준 좌표
struct FRootDungeonFloor
{
	FBox2D Area;
	double Height;
};

// 던전의 광석과 적을 날마다 무작위 자리에 무작위 개수로 다시 놓음. 플레이어가 던전 안에 있으면 나갈 때까지 미룸
UCLASS()
class ROOT_API URootDungeonSpawnComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	URootDungeonSpawnComponent();

	// 던전의 크기, 구역을 나누는 벽의 X 위치, 높이가 다른 바닥, 높이 0에 바닥이 없는 범위. 액터 기준 좌표
	void SetLayout(const FVector2D& NewHalfSize, TConstArrayView<float> NewDividers,
		TConstArrayView<FRootDungeonFloor> NewFloors, TConstArrayView<FBox2D> NewHoles);

	void SetOccupied(bool bNewOccupied);

	// 벽, 장식, 장치, 포털 둘레를 피한 빈자리를 고름. bReachableOnly면 아직 닫힌 문 너머는 고르지 않음
	bool FindFreeSpot(float Radius, bool bReachableOnly, FVector& OutLocation) const;

	// 그 자리에 디딜 바닥이 있고 막는 것이 없는지. 던전 구조가 바뀐 뒤 저장된 자리를 확인할 때 씀
	bool IsSpotFree(const FVector& Location, float Radius) const;

protected:
	virtual void BeginPlay() override;

	// 날씨 때문에 못 나오는 광석은 세지 않음
	UPROPERTY(EditAnywhere, Category = "Spawn", meta = (ClampMin = "0"))
	int32 MinMinerals = 4;

	UPROPERTY(EditAnywhere, Category = "Spawn", meta = (ClampMin = "0"))
	int32 MaxMinerals = 10;

	UPROPERTY(EditAnywhere, Category = "Spawn", meta = (ClampMin = "0"))
	int32 MinEnemies = 2;

	UPROPERTY(EditAnywhere, Category = "Spawn", meta = (ClampMin = "0"))
	int32 MaxEnemies = 6;

	// 가끔 광맥 하나로 나타나는 희귀한 광물 (예: 다이아몬드). 비워 두면 나오지 않음
	UPROPERTY(EditAnywhere, Category = "Spawn")
	TObjectPtr<URootItemData> RareMineralItem;

	// 하루에 희귀한 광맥이 나타날 확률
	UPROPERTY(EditAnywhere, Category = "Spawn", meta = (ClampMin = "0", ClampMax = "1"))
	float RareMineralChance = 0.2f;

	// 바닥 한 칸의 크기. 포털이 있는 칸과 그 둘레 여덟 칸을 비움
	UPROPERTY(EditAnywhere, Category = "Spawn", meta = (ClampMin = "0", Units = "cm"))
	float PortalTileSize = 400.0f;

private:
	void CollectActors();
	void Shuffle();
	void PlaceMinerals();
	void PlaceRareMineral();
	void PlaceEnemies();
	bool PickFloorHeight(const FVector2D& Spot, float Radius, double& OutHeight) const;
	bool IsSpotAllowed(const FVector& Location, float Radius) const;
	float GetReachableEnd() const;

	UFUNCTION()
	void HandleDayChanged(int32 NewDay);

	UPROPERTY(Transient)
	TArray<TObjectPtr<ARootMineral>> Minerals;

	UPROPERTY(Transient)
	TObjectPtr<ARootMineral> RareMineral;

	UPROPERTY(Transient)
	TArray<TObjectPtr<ARootEnemySpawner>> Enemies;

	FVector2D HalfSize = FVector2D::ZeroVector;
	TArray<float> Dividers;
	TArray<FRootDungeonFloor> Floors;
	// 바닥 높이(0)에 물건을 놓지 않는 곳. 구덩이처럼 바닥이 없거나, 선로와 계단 앞처럼 비워 두는 자리
	TArray<FBox2D> Holes;
	bool bOccupied = false;
	bool bShufflePending = false;
};
