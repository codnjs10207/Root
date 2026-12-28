#pragma once

#include "CoreMinimal.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "RootSprinklerSprayComponent.generated.h"

class UMaterialInterface;
class URootSpriteComponent;

// 살수기가 일하는 모습. 도는 분사구에서 나온 물줄기가 나선으로 휘며 퍼지고, 바닥에 닿으면 고리와 잔방울이 튐.
// 원점은 살수기의 바닥. 일하지 않고 남은 방울도 없으면 틱을 멈춤
UCLASS()
class ROOT_API URootSprinklerSprayComponent : public UInstancedStaticMeshComponent
{
	GENERATED_BODY()

public:
	URootSprinklerSprayComponent();

	// 분사구가 돌기 시작하고, 압력이 차면 SprayDuration 동안 뿜은 뒤 천천히 멈춤
	void Start(float SprayDuration);

	// Start를 부른 뒤 Distance만큼 떨어진 밭에 물이 닿기까지 걸리는 시간
	static float GetArrivalTime(float Distance);

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	// 세로축을 따라 돌릴 분사구 메시
	void SetRotor(USceneComponent* NewRotor) { Rotor = NewRotor; }

protected:
	virtual void BeginPlay() override;

private:
	// 힘을 받지 않고 떨어지므로 처음 값만으로 아무 때나 자리를 구할 수 있음
	struct FDrop
	{
		FVector Start = FVector::ZeroVector;
		FVector Velocity = FVector::ZeroVector;
		float BirthTime = 0.0f;
		float FallTime = 0.0f;
		float Width = 0.0f;
		bool bSplash = false;
	};

	struct FRipple
	{
		FVector Location = FVector::ZeroVector;
		float BirthTime = 0.0f;
	};

	float GetPressure(float Time) const;
	float GetSpinSpeed(float Time) const;

	void EmitStreams(float DeltaTime);
	void EmitDrips();
	void AddDrop(const FVector& Start, const FVector& Velocity, float BirthTime, float Width, bool bSplash);
	void Land(const FDrop& Drop);
	void UpdateDrops();
	void UpdateRipples();
	void PlayHaze(float SprayDuration);

	// 분사구 끝의 자리와 방향. Spin은 그때까지 돈 각도(라디안)
	FTransform GetNozzle(int32 NozzleIndex, float PitchOffset, float Spin) const;

	UPROPERTY(Transient)
	TObjectPtr<USceneComponent> Rotor;

	UPROPERTY(Transient)
	TObjectPtr<UInstancedStaticMeshComponent> RippleMesh;

	// 물안개, 바닥에서 피어오르는 안개, 달아오르는 윤활유 통
	UPROPERTY(Transient)
	TArray<TObjectPtr<URootSpriteComponent>> Hazes;

	UPROPERTY()
	TObjectPtr<UStaticMesh> PlaneMesh;

	UPROPERTY()
	TObjectPtr<UMaterialInterface> OilMaterial;

	UPROPERTY()
	TObjectPtr<UMaterialInterface> RippleMaterial;

	TArray<FDrop> Drops;
	TArray<FRipple> Ripples;
	TArray<FTransform> DropTransforms;
	TArray<FTransform> RippleTransforms;

	// 줄기마다 아직 만들지 못하고 쌓인 방울의 수
	TArray<float> PendingDrops;

	float ElapsedTime = 0.0f;
	float StopTime = 0.0f;
	float SpinAngle = 0.0f;

	// 멀리 있는 살수기는 방울을 적게 만듦
	float Density = 1.0f;
	int32 DripCount = 0;
	bool bRunning = false;
};
