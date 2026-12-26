#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "RootHeartRoom.generated.h"

class UBoxComponent;
class UInstancedStaticMeshComponent;
class UPointLightComponent;
class UPostProcessComponent;
class UStaticMesh;
class UStaticMeshComponent;

// 던전 안쪽의 새 구역. 쇳물 가운데에 멈춘 심장 엔진이 있고, 지키는 보스가 쓰러지면 엔진이 다시 돎
UCLASS()
class ROOT_API ARootHeartRoom : public AActor
{
	GENERATED_BODY()

public:
	ARootHeartRoom();

	virtual void Tick(float DeltaSeconds) override;

	// 액터가 방의 벽 안에 있는지 확인
	bool Contains(const AActor& Actor) const;

	// 보스가 쓰러져 엔진이 다시 돌면 이름도 바뀜
	FText GetPlaceName() const;

	// 쇳물과 벽 사이 바닥의 아무 곳
	FVector PickFloorLocation() const;

	// 플레이어가 안에 있는 동안에만 톱니바퀴와 빛을 움직임
	void SetOccupied(bool bOccupied);

protected:
	virtual void BeginPlay() override;
	virtual void OnConstruction(const FTransform& Transform) override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Heart")
	TObjectPtr<USceneComponent> SceneRoot;

	UPROPERTY(EditAnywhere, Category = "Heart|Light", meta = (ClampMin = "0", Units = "cd"))
	float FillIntensity = 700.0f;

	UPROPERTY(EditAnywhere, Category = "Heart|Light", meta = (ClampMin = "0", Units = "cd"))
	float LavaIntensity = 130.0f;

	// 화면의 밝기 배율. 2면 두 배 밝고 0.5면 절반
	UPROPERTY(EditAnywhere, Category = "Heart|Light", meta = (ClampMin = "0.05", ClampMax = "20.0"))
	float Brightness = 1.0f;

	// 쇳물에 빠졌을 때의 피해. 가까운 바닥으로 건져 올림
	UPROPERTY(EditAnywhere, Category = "Heart", meta = (ClampMin = "0"))
	float LavaDamage = 15.0f;

private:
	UInstancedStaticMeshComponent* CreatePart(FName Name, UStaticMesh* PartMesh);
	void PlaceShell();
	void AddBlocker(const FVector& Center, const FVector& Size);
	bool IsGuarded() const;

	UFUNCTION()
	void HandleLavaOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp,
		int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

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
	TObjectPtr<UInstancedStaticMeshComponent> GearPiles;

	UPROPERTY()
	TObjectPtr<UInstancedStaticMeshComponent> Pipes;

	UPROPERTY()
	TObjectPtr<UInstancedStaticMeshComponent> Drums;

	UPROPERTY()
	TObjectPtr<UInstancedStaticMeshComponent> Bridges;

	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> Core;

	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> Lava;

	UPROPERTY()
	TArray<TObjectPtr<UStaticMeshComponent>> Gears;

	UPROPERTY()
	TArray<TObjectPtr<UPointLightComponent>> LavaLights;

	UPROPERTY()
	TArray<TObjectPtr<UPointLightComponent>> FillLights;

	// 심장이 다시 뛸 때 밝아지는 빛
	UPROPERTY()
	TObjectPtr<UPointLightComponent> HeartLight;

	UPROPERTY()
	TObjectPtr<UBoxComponent> LavaArea;

	UPROPERTY()
	TObjectPtr<UBoxComponent> RoomBounds;

	UPROPERTY()
	TObjectPtr<UPostProcessComponent> Exposure;

	FTimerHandle GuardTimerHandle;
	float ElapsedTime = 0.0f;

	// 엔진이 도는 정도. 멈추면 0, 완전히 돌면 1
	float Power = 0.0f;
	bool bGuarded = true;
};
