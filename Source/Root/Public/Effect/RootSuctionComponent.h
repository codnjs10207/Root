#pragma once

#include "CoreMinimal.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "RootSuctionComponent.generated.h"

class UMaterialInterface;

// 둘레의 바람 줄기나 조각이 컴포넌트의 원점으로 감겨 들어가는 이펙트. X축을 중심으로 돎
UCLASS()
class ROOT_API URootSuctionComponent : public UInstancedStaticMeshComponent
{
	GENERATED_BODY()

public:
	URootSuctionComponent();

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	UPROPERTY(EditAnywhere, Category = "Suction", meta = (ClampMin = "1", ClampMax = "200"))
	int32 Count = 27;

	// 줄기 하나를 이루는 마디 수. 0이면 줄기 대신 빙글빙글 도는 조각
	UPROPERTY(EditAnywhere, Category = "Suction", meta = (ClampMin = "0", ClampMax = "12"))
	int32 TrailSegments = 5;

	// 줄기의 굵기 또는 조각의 크기
	UPROPERTY(EditAnywhere, Category = "Suction", meta = (ClampMin = "0", Units = "cm"))
	float Size = 2.4f;

	// 빨려 들어가는 데 걸리는 시간
	UPROPERTY(EditAnywhere, Category = "Suction", meta = (ClampMin = "0.1", Units = "s"))
	float Life = 2.4f;

	UPROPERTY(EditAnywhere, Category = "Suction", meta = (ClampMin = "0", Units = "cm"))
	float MinRadius = 112.0f;

	UPROPERTY(EditAnywhere, Category = "Suction", meta = (ClampMin = "0", Units = "cm"))
	float MaxRadius = 165.0f;

	// 컴포넌트에서 바닥까지의 거리. 줄기가 바닥을 뚫지 않게 함
	UPROPERTY(EditAnywhere, Category = "Suction", meta = (ClampMin = "0", Units = "cm"))
	float FloorDistance = 113.0f;

	// 비워 두면 빛나는 반투명 머티리얼에 아래 색을 입힘
	UPROPERTY(EditAnywhere, Category = "Suction")
	TObjectPtr<UMaterialInterface> SolidMaterial;

	UPROPERTY(EditAnywhere, Category = "Suction")
	FLinearColor Color = FLinearColor::White;

	UPROPERTY(EditAnywhere, Category = "Suction", meta = (ClampMin = "0"))
	float Glow = 3.0f;

protected:
	virtual void BeginPlay() override;

private:
	struct FStream
	{
		double Angle = 0.0;
		double Radius = 0.0;
		double Turns = 0.0;

		// 문의 앞뒤 어느 쪽에서 얼마나 떨어져 출발하는지
		double Depth = 0.0;
		float Phase = 0.0f;
		FVector SpinAxis = FVector::UpVector;
	};

	FVector GetPosition(const FStream& Stream, float Progress) const;
	void UpdateStreams();
	void UpdateTrail(const FStream& Stream, float Progress, float Width, int32 FirstInstance);

	UPROPERTY()
	TObjectPtr<UMaterialInterface> GlowMaterial;

	TArray<FStream> Streams;
	TArray<FTransform> Transforms;
	float Time = 0.0f;
};
