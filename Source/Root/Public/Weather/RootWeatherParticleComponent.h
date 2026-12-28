#pragma once

#include "CoreMinimal.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "RootWeatherParticleComponent.generated.h"

class UMaterialInterface;

// 날씨 입자 한 종류의 모양과 움직임
USTRUCT(BlueprintType)
struct FRootWeatherParticleSettings
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Category = "Particle", meta = (ClampMin = "0", ClampMax = "2000"))
	int32 Count = 0;

	UPROPERTY(EditAnywhere, Category = "Particle")
	FVector Velocity = FVector(0.0f, 0.0f, -300.0f);

	// 메시 크기에 곱하는 값. 입자마다 ScaleVariation 비율만큼 커지거나 작아짐
	UPROPERTY(EditAnywhere, Category = "Particle")
	FVector Scale = FVector(0.05f);

	UPROPERTY(EditAnywhere, Category = "Particle", meta = (ClampMin = "0", ClampMax = "0.9"))
	float ScaleVariation = 0.35f;

	// 컴포넌트 위치를 중심으로 입자를 뿌리는 상자의 반지름
	UPROPERTY(EditAnywhere, Category = "Particle")
	FVector Extent = FVector(1200.0f, 1200.0f, 700.0f);

	// 좌우로 흔들리는 거리
	UPROPERTY(EditAnywhere, Category = "Particle", meta = (ClampMin = "0", Units = "cm"))
	float SwayDistance = 0.0f;

	// 1초에 도는 각도
	UPROPERTY(EditAnywhere, Category = "Particle", meta = (Units = "deg"))
	float SpinSpeed = 0.0f;

	// 날아가는 방향에 맞출 메시의 축. 0이면 SpinSpeed로 빙글빙글 돎
	UPROPERTY(EditAnywhere, Category = "Particle")
	FVector AlignAxis = FVector::ZeroVector;

	// 카메라에서 이 거리보다 가까운 입자는 가까울수록 가늘어져 HideDistance에서 사라짐. 0이면 그대로 둠
	UPROPERTY(EditAnywhere, Category = "Particle", meta = (ClampMin = "0", Units = "cm"))
	float ThinDistance = 0.0f;

	UPROPERTY(EditAnywhere, Category = "Particle", meta = (ClampMin = "0", Units = "cm"))
	float HideDistance = 0.0f;

	UPROPERTY(EditAnywhere, Category = "Particle")
	FLinearColor Color = FLinearColor::White;

	UPROPERTY(EditAnywhere, Category = "Particle", meta = (ClampMin = "0"))
	float Glow = 1.0f;

	UPROPERTY(EditAnywhere, Category = "Particle", meta = (ClampMin = "0", ClampMax = "1"))
	float Opacity = 1.0f;
};

// 컴포넌트 주변 상자 안에서 끝없이 흩날리는 입자. 주인 액터가 매 프레임 Advance를 불러 움직임
UCLASS()
class ROOT_API URootWeatherParticleComponent : public UInstancedStaticMeshComponent
{
	GENERATED_BODY()

public:
	URootWeatherParticleComponent();

	// Settings를 정한 뒤 한 번 호출
	void SpawnParticles();

	void Advance(float DeltaTime);

	// 입자를 뿌리는 상자와 입자의 크기를 처음의 몇 배로 할지 정함. 멀리서 보는 농장 전체에 비를 내릴 때 사용
	void SetSpread(double NewSpread);

	UPROPERTY(EditAnywhere, Category = "Particle")
	FRootWeatherParticleSettings Settings;

private:
	// 카메라 바로 앞의 입자가 화면을 굵게 가리지 않게 함
	void ThinNearCamera();

	UPROPERTY()
	TObjectPtr<UMaterialInterface> ParticleMaterial;

	// 컴포넌트가 움직여도 제자리에서 떨어지도록 월드 좌표로 기억
	TArray<FVector> Locations;
	TArray<FVector> SpinAxes;
	TArray<FVector> Sizes;

	// 입자마다 흔들림과 회전이 다르게 시작하는 시간
	TArray<float> TimeOffsets;
	TArray<FTransform> Transforms;
	float ElapsedTime = 0.0f;
	double Spread = 1.0;
};
