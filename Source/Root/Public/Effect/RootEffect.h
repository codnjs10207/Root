#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "RootEffect.generated.h"

class UInstancedStaticMeshComponent;
class UMaterialInstanceDynamic;
class UMaterialInterface;
class UPointLightComponent;
class URootEmitterComponent;
class UStaticMeshComponent;

enum class ERootEffect : uint8
{
	// 공격이 맞은 자리의 불꽃
	Hit,

	// 적이 부서지며 튀는 톱니바퀴
	Break,

	// 윤활유가 떨어져 튀는 방울과 금빛 고리
	Water,
	Harvest,

	// 펫이 진화하는 동안 감싸는 빛의 소용돌이
	Evolve,

	// 높은 곳에서 떨어져 바닥에 닿을 때의 먼지
	Landing,

	// 보스가 바닥을 내리칠 때 퍼지는 충격파
	Shockwave,

	// 씨앗을 심을 때 튀는 부품과 먼지
	Plant,

	// 발을 디딜 때, 대시할 때, 뛰었다 내려올 때의 먼지. 회전은 나아가는 쪽
	Step,
	Dash,
	Land
};

// 한 번 터지고 스스로 사라지는 연출. 소리는 내지 않음
UCLASS(NotPlaceable, Transient)
class ROOT_API ARootEffect : public AActor
{
	GENERATED_BODY()

public:
	ARootEffect();

	static void Spawn(const UObject* Source, ERootEffect Effect, const FVector& Location, const FRotator& Rotation = FRotator::ZeroRotator);

	// 액터의 겉면을 잠깐 한 가지 색으로 빛나게 함
	static void Flash(AActor& Actor, const FLinearColor& Color, float Opacity, float Duration);

	virtual void Tick(float DeltaSeconds) override;

protected:
	virtual void BeginPlay() override;

private:
	// 종류에 맞춰 입자의 모양과 개수를 정함. BeginPlay보다 먼저 호출
	void Configure(ERootEffect Effect);
	void ConfigureDust(int32 Count, float Speed, float Life, float StartSize, float EndSize, float Opacity);
	void UpdateRing(float Progress);
	void UpdateSpiral(float Progress);

	UPROPERTY()
	TObjectPtr<URootEmitterComponent> Sparks;

	UPROPERTY()
	TObjectPtr<URootEmitterComponent> Pieces;

	UPROPERTY()
	TObjectPtr<URootEmitterComponent> Puffs;

	// 바닥에서 퍼지는 고리
	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> Ring;

	UPROPERTY()
	TObjectPtr<UInstancedStaticMeshComponent> Spiral;

	UPROPERTY()
	TObjectPtr<UPointLightComponent> Light;

	UPROPERTY()
	TObjectPtr<UMaterialInterface> GlowMaterial;

	UPROPERTY()
	TObjectPtr<UMaterialInterface> OverlayMaterial;

	// 가장자리가 흐려지고 주변 빛을 받는 먼지
	UPROPERTY()
	TObjectPtr<UMaterialInterface> DustMaterial;

	UPROPERTY()
	TObjectPtr<UMaterialInterface> OilMaterial;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> RingMaterial;

	TArray<FTransform> SpiralTransforms;
	FLinearColor Color = FLinearColor::White;
	float Duration = 0.6f;
	float ElapsedTime = 0.0f;

	// 고리가 다 퍼졌을 때의 반지름(cm). 0이면 고리와 소용돌이를 그리지 않음
	float RingRadius = 0.0f;
	float LightIntensity = 0.0f;
	bool bSpiral = false;
};
