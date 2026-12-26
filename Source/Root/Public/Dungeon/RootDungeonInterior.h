#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "RootDungeonInterior.generated.h"

class UBoxComponent;
class UInstancedStaticMeshComponent;
class UPointLightComponent;
class UPostProcessComponent;
class URootWeatherParticleComponent;
class URootDungeonSpawnComponent;
class UStaticMesh;

// 던전의 벽, 바닥, 천장, 장식, 조명을 한꺼번에 배치하는 액터. 던전 바닥의 한가운데에 하나만 놓고 사용
UCLASS()
class ROOT_API ARootDungeonInterior : public AActor
{
	GENERATED_BODY()

public:
	ARootDungeonInterior();

	virtual void Tick(float DeltaSeconds) override;

	// 액터가 던전의 벽 안에 있는지 확인
	bool Contains(const AActor& Actor) const;

	// 액터가 있는 구역의 이름. 문턱에서 이름이 오락가락하지 않도록 구역을 나누는 문 근처에서는 비어 있음
	FText GetPlaceName(const AActor& Actor) const;

	// 플레이어가 안에 있는 동안에만 먼지를 움직임
	void SetOccupied(bool bOccupied);

	const URootDungeonSpawnComponent* GetSpawner() const { return Spawner; }

protected:
	virtual void BeginPlay() override;
	virtual void OnConstruction(const FTransform& Transform) override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Dungeon")
	TObjectPtr<USceneComponent> SceneRoot;

	// 광석과 적의 무작위 배치
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Dungeon")
	TObjectPtr<URootDungeonSpawnComponent> Spawner;

	// 전체를 고르게 비추는 차가운 빛의 세기
	UPROPERTY(EditAnywhere, Category = "Dungeon|Light", meta = (ClampMin = "0.0", Units = "cd"))
	float FillIntensity = 170.0f;

	// 천장에 매달린 붉은 경고등의 세기
	UPROPERTY(EditAnywhere, Category = "Dungeon|Light", meta = (ClampMin = "0.0", Units = "cd"))
	float RedIntensity = 110.0f;

	// 벽에 붙은 주황색 등의 세기
	UPROPERTY(EditAnywhere, Category = "Dungeon|Light", meta = (ClampMin = "0.0", Units = "cd"))
	float AmberIntensity = 170.0f;

	// 던전 화면의 밝기 배율. 2면 두 배 밝고 0.5면 절반
	UPROPERTY(EditAnywhere, Category = "Dungeon|Light", meta = (ClampMin = "0.05", ClampMax = "20.0"))
	float Brightness = 1.0f;

	// 바닥과 천장에 흩어진 잔해의 양. 0이면 큰 잔해만 남음
	UPROPERTY(EditAnywhere, Category = "Dungeon|Clutter", meta = (ClampMin = "0.0", ClampMax = "3.0"))
	float ClutterAmount = 1.0f;

	// 흩어진 잔해의 배치. 숫자를 바꾸면 다른 모양으로 어질러짐
	UPROPERTY(EditAnywhere, Category = "Dungeon|Clutter")
	int32 ClutterSeed = 7;

private:
	UInstancedStaticMeshComponent* CreatePart(FName Name, UStaticMesh* PartMesh);
	UPointLightComponent* CreateLight(FName Name, const FVector& Location, const FLinearColor& Color, float Radius);

	void PlaceShell();
	void PlaceDecorations();

	// 정해진 자리에 놓는 큰 잔해. 지나갈 수 없도록 막음
	void PlaceWreckage();

	// 무작위로 흩어 놓는 작은 잔해. 밟고 지나갈 수 있음
	void ScatterClutter();

	void Scatter(UInstancedStaticMeshComponent* Part, FRandomStream& Random, int32 Count, float Z, float Clearance, float MinScale, float MaxScale);

	// 보이지 않는 상자로 막음. 캐릭터가 장식에 걸리지 않도록 모든 충돌을 이 상자들이 맡음
	void AddBlocker(const FVector& Center, const FVector& Size, float Yaw = 0.0f);

	UPROPERTY()
	TObjectPtr<UInstancedStaticMeshComponent> Blockers;

	UPROPERTY()
	TObjectPtr<UInstancedStaticMeshComponent> PlainWalls;

	UPROPERTY()
	TObjectPtr<UInstancedStaticMeshComponent> GearWalls;

	UPROPERTY()
	TObjectPtr<UInstancedStaticMeshComponent> PlainFloors;

	UPROPERTY()
	TObjectPtr<UInstancedStaticMeshComponent> GrateFloors;

	UPROPERTY()
	TObjectPtr<UInstancedStaticMeshComponent> Ceilings;

	UPROPERTY()
	TObjectPtr<UInstancedStaticMeshComponent> Pillars;

	UPROPERTY()
	TObjectPtr<UInstancedStaticMeshComponent> GateFrames;

	UPROPERTY()
	TObjectPtr<UInstancedStaticMeshComponent> Cables;

	UPROPERTY()
	TObjectPtr<UInstancedStaticMeshComponent> RedLamps;

	UPROPERTY()
	TObjectPtr<UInstancedStaticMeshComponent> AmberLamps;

	UPROPERTY()
	TObjectPtr<UInstancedStaticMeshComponent> GearPiles;

	UPROPERTY()
	TObjectPtr<UInstancedStaticMeshComponent> Consoles;

	UPROPERTY()
	TObjectPtr<UInstancedStaticMeshComponent> Heaps;

	UPROPERTY()
	TObjectPtr<UInstancedStaticMeshComponent> FallenBeams;

	UPROPERTY()
	TObjectPtr<UInstancedStaticMeshComponent> BigPipes;

	UPROPERTY()
	TObjectPtr<UInstancedStaticMeshComponent> Drums;

	UPROPERTY()
	TObjectPtr<UInstancedStaticMeshComponent> DirtEdges;

	UPROPERTY()
	TObjectPtr<UInstancedStaticMeshComponent> MetalScraps;

	UPROPERTY()
	TObjectPtr<UInstancedStaticMeshComponent> Rubble;

	UPROPERTY()
	TObjectPtr<UInstancedStaticMeshComponent> FloorCables;

	UPROPERTY()
	TObjectPtr<UInstancedStaticMeshComponent> OilPuddles;

	UPROPERTY()
	TObjectPtr<UInstancedStaticMeshComponent> HangingWires;

	UPROPERTY()
	TObjectPtr<UInstancedStaticMeshComponent> LoosePanels;

	UPROPERTY()
	TArray<TObjectPtr<UPointLightComponent>> FillLights;

	UPROPERTY()
	TArray<TObjectPtr<UPointLightComponent>> RedLights;

	UPROPERTY()
	TArray<TObjectPtr<UPointLightComponent>> AmberLights;

	// 플레이어 주변에 떠다니는 먼지
	UPROPERTY()
	TObjectPtr<URootWeatherParticleComponent> Dust;

	UPROPERTY()
	TObjectPtr<UBoxComponent> ExposureBounds;

	UPROPERTY()
	TObjectPtr<UPostProcessComponent> Exposure;
};
