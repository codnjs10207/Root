#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "RootLanternFlock.generated.h"

class UInstancedStaticMeshComponent;
class UStaticMesh;
class UStaticMeshComponent;

// 등불 축제의 밤하늘로 끝없이 떠오르는 등. 액터의 위치를 가운데로 둥글게 퍼져 있음
UCLASS()
class ROOT_API ARootLanternFlock : public AActor
{
	GENERATED_BODY()

public:
	ARootLanternFlock();

	virtual void Tick(float DeltaSeconds) override;

	// 플레이어가 띄우는 등 하나. 앞의 등이 아직 떠 있어도 새것으로 바뀜
	void Release(const FVector& Location, UStaticMesh* Mesh);

protected:
	virtual void BeginPlay() override;

	// 등의 모양. 고르게 섞어서 사용
	UPROPERTY(EditAnywhere, Category = "Lantern")
	TArray<TObjectPtr<UStaticMesh>> Meshes;

	UPROPERTY(EditAnywhere, Category = "Lantern", meta = (ClampMin = "1"))
	int32 Count = 60;

	// 등이 떠오르는 자리의 가장 안쪽과 바깥쪽 거리
	UPROPERTY(EditAnywhere, Category = "Lantern", meta = (Units = "cm"))
	FVector2D Radius = FVector2D(2200.0, 5200.0);

	UPROPERTY(EditAnywhere, Category = "Lantern", meta = (ClampMin = "100", Units = "cm"))
	float RiseHeight = 5200.0f;

	UPROPERTY(EditAnywhere, Category = "Lantern", meta = (ClampMin = "1", Units = "cm/s"))
	float RiseSpeed = 95.0f;

private:
	struct FLantern
	{
		FVector2D Start;
		float Phase = 0.0f;
		float Scale = 1.0f;

		// 떠오르기 시작한 뒤의 시간. 음수면 아직 기다리는 중
		float Age = 0.0f;
	};

	void SetFlying(bool bNewFlying, bool bAlreadyUp);
	void PickStart(FLantern& Lantern) const;

	// 떠오르며 바람에 흔들린 만큼
	FVector GetDrift(float Age, float Phase) const;

	// 켜질 때와 사라질 때 0이 되는 크기
	float GetFade(float Age) const;
	float GetLifetime() const { return RiseHeight / RiseSpeed; }

	UPROPERTY(Transient)
	TArray<TObjectPtr<UInstancedStaticMeshComponent>> Groups;

	UPROPERTY(VisibleAnywhere, Category = "Lantern")
	TObjectPtr<UStaticMeshComponent> OwnLantern;

	TArray<FLantern> Lanterns;
	FVector OwnStart = FVector::ZeroVector;
	float OwnAge = 0.0f;
	bool bFlying = false;
};
