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
class UStaticMeshComponent;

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

	// 천장에서 전체를 비추는 빛의 세기
	UPROPERTY(EditAnywhere, Category = "Dungeon|Light", meta = (ClampMin = "0.0", Units = "cd"))
	float FillIntensity = 370.0f;

	// 천장에 매달린 붉은 경고등의 세기
	UPROPERTY(EditAnywhere, Category = "Dungeon|Light", meta = (ClampMin = "0.0", Units = "cd"))
	float RedIntensity = 70.0f;

	// 벽에 붙은 주황색 등의 세기
	UPROPERTY(EditAnywhere, Category = "Dungeon|Light", meta = (ClampMin = "0.0", Units = "cd"))
	float AmberIntensity = 350.0f;

	// 회로 정비실의 초록빛 세기
	UPROPERTY(EditAnywhere, Category = "Dungeon|Light", meta = (ClampMin = "0.0", Units = "cd"))
	float CircuitIntensity = 68.0f;

	// 동력 제어실의 구덩이와 발전기에서 나오는 빛의 세기
	UPROPERTY(EditAnywhere, Category = "Dungeon|Light", meta = (ClampMin = "0.0", Units = "cd"))
	float TurbineIntensity = 95.0f;

	// 벽에서 튕긴 빛을 대신하는 주변광의 세기. 그늘이 까맣게 묻히지 않게 하고 금속에 비칠 것을 만듦
	UPROPERTY(EditAnywhere, Category = "Dungeon|Light", meta = (ClampMin = "0.0"))
	float AmbientIntensity = 0.6f;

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

	// 바깥 벽, 바닥, 천장, 구역을 나누는 벽
	void PlaceShell();

	// 구역마다 칠한 면의 색을 다르게 함
	void TintZones();

	// 녹슨 하역장: 컨테이너 골목과 양쪽 2층 발판, 가로지르는 다리
	void PlaceDock();

	// 회로 정비실: 천장이 낮고 캐비닛이 미로를 이루는 방
	void PlaceCircuitRoom();

	// 동력 제어실: 구덩이 위의 다리와 발전기 두 대, 벽을 따라 도는 위층
	void PlacePowerHall();

	void PlaceDecorations();

	// 정해진 자리에 놓는 큰 잔해. 지나갈 수 없도록 막음
	void PlaceWreckage();

	// 벽과 바닥이 만나는 곳에 쌓인 먼지
	void PlaceDirt();

	// 무작위로 흩어 놓는 작은 잔해. 밟고 지나갈 수 있음
	void ScatterClutter();

	void Scatter(UInstancedStaticMeshComponent* Part, FRandomStream& Random, int32 Count, bool bHanging, float Clearance, float MinScale, float MaxScale);

	// 보이지 않는 상자로 막음. 캐릭터가 장식에 걸리지 않도록 모든 충돌을 이 상자들이 맡음
	void AddBlocker(const FVector& Center, const FVector& Size, float Yaw = 0.0f);

	// 구역별 구조물 하나. Structure는 RootDungeonLayout::EStructure의 순서
	void AddStructure(int32 Structure, const FVector& Location, float Yaw = 0.0f, const FVector& Scale = FVector::OneVector);

	// 두 점 사이를 난간으로 막음
	void AddRailing(const FVector& Start, const FVector& End);

	// 아래 끝에서 Yaw 방향으로 올라가는 계단
	void AddStair(const FVector& Bottom, float Yaw);

	UPROPERTY()
	TObjectPtr<UInstancedStaticMeshComponent> Blockers;

	// 난간처럼 사람만 막고 카메라는 지나가는 상자
	UPROPERTY()
	TObjectPtr<UInstancedStaticMeshComponent> LowBlockers;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UInstancedStaticMeshComponent>> Structures;

	// 발전기 안에서 도는 날개
	UPROPERTY(Transient)
	TArray<TObjectPtr<UStaticMeshComponent>> Rotors;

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
	TObjectPtr<UInstancedStaticMeshComponent> HangingWires;

	UPROPERTY()
	TObjectPtr<UInstancedStaticMeshComponent> LoosePanels;

	// 맵에 저장된 예전 목록이 새 목록을 덮어쓰지 않도록 저장하지 않음
	UPROPERTY(Transient)
	TArray<TObjectPtr<UPointLightComponent>> FillLights;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UPointLightComponent>> RedLights;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UPointLightComponent>> AmberLights;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UPointLightComponent>> CircuitLights;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UPointLightComponent>> TurbineLights;

	// 플레이어 주변에 떠다니는 먼지
	UPROPERTY()
	TObjectPtr<URootWeatherParticleComponent> Dust;

	UPROPERTY()
	TObjectPtr<UBoxComponent> ExposureBounds;

	UPROPERTY()
	TObjectPtr<UPostProcessComponent> Exposure;

	float RotorSpeed = 0.0f;
};
