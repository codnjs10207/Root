#pragma once

#include "CoreMinimal.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "RootEmitterComponent.generated.h"

class UMaterialInterface;

// 뿜어져 나오는 입자 한 종류의 모양과 움직임
USTRUCT(BlueprintType)
struct FRootEmitterSettings
{
	GENERATED_BODY()

	// 동시에 보이는 최대 개수
	UPROPERTY(EditAnywhere, Category = "Emitter", meta = (ClampMin = "0", ClampMax = "500"))
	int32 Count = 40;

	// 입자가 나오는 자리와 방향. X축 쪽으로 나옴. 비어 있으면 컴포넌트의 원점과 방향을 사용
	UPROPERTY(EditAnywhere, Category = "Emitter")
	TArray<FTransform> Nozzles;

	UPROPERTY(EditAnywhere, Category = "Emitter", meta = (ClampMin = "0", Units = "cm/s"))
	float MinSpeed = 50.0f;

	UPROPERTY(EditAnywhere, Category = "Emitter", meta = (ClampMin = "0", Units = "cm/s"))
	float MaxSpeed = 80.0f;

	// 노즐의 위쪽(Z)을 축으로 좌우로 퍼지는 각도
	UPROPERTY(EditAnywhere, Category = "Emitter", meta = (ClampMin = "0", ClampMax = "180", Units = "deg"))
	float YawSpread = 10.0f;

	UPROPERTY(EditAnywhere, Category = "Emitter", meta = (ClampMin = "0", ClampMax = "90", Units = "deg"))
	float PitchSpread = 10.0f;

	// 아래로 당기는 가속도. 음수면 떠오름
	UPROPERTY(EditAnywhere, Category = "Emitter")
	float Gravity = 980.0f;

	UPROPERTY(EditAnywhere, Category = "Emitter", meta = (ClampMin = "0.05", Units = "s"))
	float Life = 1.0f;

	UPROPERTY(EditAnywhere, Category = "Emitter")
	FVector StartScale = FVector(0.1f);

	UPROPERTY(EditAnywhere, Category = "Emitter")
	FVector EndScale = FVector(0.1f);

	// 날아가는 방향에 맞출 메시의 축. 0이면 돌리지 않음
	UPROPERTY(EditAnywhere, Category = "Emitter")
	FVector AlignAxis = FVector::ZeroVector;

	// 0보다 크면 같은 노즐에서 이 시간 안에 앞서 나온 입자까지 이어진 줄기가 됨. AlignAxis가 위(Z)이고 높이 100cm인 메시에만 씀
	UPROPERTY(EditAnywhere, Category = "Emitter", meta = (ClampMin = "0", Units = "s"))
	float StretchTime = 0.0f;

	// 1초에 도는 각도. AlignAxis가 0일 때 입자마다 다른 축으로 돎
	UPROPERTY(EditAnywhere, Category = "Emitter", meta = (Units = "deg"))
	float SpinSpeed = 0.0f;

	// 비워 두면 빛나는 반투명 머티리얼. Color 파라미터가 있으면 색을 맞춤
	UPROPERTY(EditAnywhere, Category = "Emitter")
	TObjectPtr<UMaterialInterface> Material;

	// 주인 액터의 원점(에 FloorOffset을 더한 높이)보다 낮아지면 사라짐
	UPROPERTY(EditAnywhere, Category = "Emitter")
	bool bStopAtFloor = false;

	UPROPERTY(EditAnywhere, Category = "Emitter", meta = (Units = "cm"))
	float FloorOffset = 0.0f;

	// 0보다 크면 바닥에서 이 비율의 속도로 튀어 오르고, 느려지면 그 자리에 멈춤
	UPROPERTY(EditAnywhere, Category = "Emitter", meta = (ClampMin = "0", ClampMax = "1"))
	float Bounciness = 0.0f;

	UPROPERTY(EditAnywhere, Category = "Emitter")
	FLinearColor Color = FLinearColor::White;

	UPROPERTY(EditAnywhere, Category = "Emitter", meta = (ClampMin = "0"))
	float Glow = 1.0f;

	UPROPERTY(EditAnywhere, Category = "Emitter", meta = (ClampMin = "0", ClampMax = "1"))
	float Opacity = 1.0f;
};

// 정해진 자리에서 입자를 뿜는 컴포넌트. 켜져 있거나 남은 입자가 있을 때만 틱을 돌림
UCLASS()
class ROOT_API URootEmitterComponent : public UInstancedStaticMeshComponent
{
	GENERATED_BODY()

public:
	URootEmitterComponent();

	void SetEmitting(bool bNewEmitting);

	// 최대 개수만큼 한꺼번에 뿜음
	void Burst();

	// 정해 둔 노즐 대신 Location에서 하나를 뿜음. 남은 자리가 없으면 무시함
	void EmitAt(const FVector& Location);

	// bStopAtFloor인 입자가 바닥에 닿아 사라질 때마다 그 자리를 알림
	TFunction<void(const FVector&)> OnLanded;

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	UPROPERTY(EditAnywhere, Category = "Emitter")
	FRootEmitterSettings Settings;

	// 입자가 나오는 곳. 비우면 자신. 빠르게 움직이는 것에 이 컴포넌트를 붙이면 떠 있는 입자까지 함께 번져 보이므로 따로 둠
	UPROPERTY(Transient)
	TObjectPtr<USceneComponent> Source;

protected:
	virtual void BeginPlay() override;

private:
	struct FParticle
	{
		FVector Location = FVector::ZeroVector;
		FVector Velocity = FVector::ZeroVector;
		FVector SpinAxis = FVector::UpVector;
		float Age = 0.0f;

		// 지금까지 돈 각도와 1초에 도는 각도
		float SpinAngle = 0.0f;
		float SpinSpeed = 0.0f;

		// 같은 노즐에서 바로 앞에 나온 입자
		int32 Leader = INDEX_NONE;
		bool bAlive = false;
		bool bResting = false;
	};

	FTransform GetSourceTransform() const;
	void SpawnParticle(FParticle& Particle, const FTransform& Origin);
	void BounceParticle(FParticle& Particle, float FloorHeight) const;
	FTransform GetParticleTransform(const FParticle& Particle) const;

	UPROPERTY()
	TObjectPtr<UMaterialInterface> ParticleMaterial;

	TArray<FParticle> Particles;
	TArray<FTransform> Transforms;

	// 노즐마다 마지막으로 나온 입자
	TArray<int32> LastFromNozzle;

	// 앞 프레임에 입자가 나오던 자리
	FTransform LastSourceTransform;

	// 다음 입자가 나올 노즐. 여러 노즐에서 고르게 나오도록 차례로 씀
	int32 NextNozzle = 0;

	// 아직 만들지 못하고 쌓인 입자의 수
	float PendingSpawns = 0.0f;
	bool bEmitting = false;
};
