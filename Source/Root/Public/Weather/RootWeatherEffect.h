#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "RootWeatherEffect.generated.h"

class UInstancedStaticMeshComponent;

// 카메라 주변에 입자를 뿌리는 날씨 효과의 기반. 나이아가라 이펙트를 만들기 전까지 큐브로 표시
UCLASS(Abstract)
class ROOT_API ARootWeatherEffect : public AActor
{
	GENERATED_BODY()

public:
	ARootWeatherEffect();

	virtual void Tick(float DeltaTime) override;

protected:
	virtual void BeginPlay() override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Particle")
	TObjectPtr<USceneComponent> SceneRoot;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Particle")
	TObjectPtr<UInstancedStaticMeshComponent> Particles;

	// 나이아가라로 바꿀 때는 0으로 정하고 자식 BP에 이펙트를 붙임
	UPROPERTY(EditDefaultsOnly, Category = "Particle", meta = (ClampMin = "0", ClampMax = "2000"))
	int32 ParticleCount = 400;

	UPROPERTY(EditDefaultsOnly, Category = "Particle")
	FVector ParticleVelocity = FVector(0.0f, 0.0f, -300.0f);

	// 100cm 큐브에 곱하는 크기
	UPROPERTY(EditDefaultsOnly, Category = "Particle")
	FVector ParticleScale = FVector(0.03f);

	UPROPERTY(EditDefaultsOnly, Category = "Particle")
	FLinearColor ParticleColor = FLinearColor::White;

	// 카메라를 중심으로 입자를 뿌리는 상자의 반지름
	UPROPERTY(EditDefaultsOnly, Category = "Particle")
	FVector ParticleExtent = FVector(1200.0f, 1200.0f, 700.0f);

private:
	bool IsUnderRoof(const FVector& Location) const;

	// 카메라가 움직여도 제자리에서 떨어지도록 월드 좌표로 기억
	TArray<FVector> ParticleLocations;
	TArray<FTransform> ParticleTransforms;
};
