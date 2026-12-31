#pragma once

#include "CoreMinimal.h"
#include "Effect/RootSpriteComponent.h"
#include "GameFramework/Actor.h"
#include "RootEffect.generated.h"

class UMaterialInstanceDynamic;
class UMaterialInterface;
class UPointLightComponent;
class URootEmitterComponent;
class URootRibbonComponent;

enum class ERootEffect : uint8
{
	// 공격이 맞은 자리의 불꽃. 회전의 앞쪽으로 불티가 튐
	Hit,

	// 얼리거나 느리게 하는 무기가 맞을 때 더해지는 찬 안개와 얼음 조각
	Frost,

	// 총구에서 앞으로 뿜는 짧은 불과 연기
	Muzzle,

	// 적이 부서지며 터지는 불과 연기, 튀는 톱니바퀴
	Break,

	// 윤활유가 떨어져 튀는 방울과 천천히 떠오르는 금빛 가루
	Water,
	Harvest,

	// 펫이 진화하거나 태어날 때 감싸고 올라가는 빛줄기
	Evolve,

	// 높은 곳에서 떨어져 바닥에 닿을 때의 먼지
	Landing,

	// 보스가 바닥을 내리칠 때 퍼지는 충격파
	Shockwave,

	// 바닥의 틈에서 솟구치는 뜨거운 증기 기둥
	Steam,

	// 씨앗을 심을 때 튀는 부품과 먼지
	Plant,

	// 발을 디딜 때, 대시할 때, 뛰었다 내려올 때의 먼지. 회전은 나아가는 쪽
	Step,
	Dash,
	Land,

	// 펫의 광선이 나가는 자리의 빛과, 닿은 자리의 불티. 회전은 광선이 온 쪽
	LaserMuzzle,
	LaserHit
};

// 한 번 터지고 스스로 사라지는 연출. 소리는 내지 않음
UCLASS(NotPlaceable, Transient)
class ROOT_API ARootEffect : public AActor
{
	GENERATED_BODY()

public:
	ARootEffect();

	// 진화하는 동안의 시간과, 그 사이에 모습이 바뀌는 순간(초)
	static constexpr float EvolveFlashTime = 1.3f;
	static constexpr float EvolveChangeTime = 1.1f;

	// Tint는 광선에만 씀
	static void Spawn(const UObject* Source, ERootEffect Effect, const FVector& Location, const FRotator& Rotation = FRotator::ZeroRotator,
		const FLinearColor& Tint = FLinearColor::White);

	// 타격으로 게임이 멈춘 동안에도 천천히 움직여 보이도록 게임 시간에 곱하는 값. 평소에는 1
	static float GetVisualSpeed(const AActor& Actor);

	// 액터의 겉면을 잠깐 한 가지 색으로 빛나게 함
	static void Flash(AActor& Actor, const FLinearColor& Color, float Opacity, float Duration);

	// 가장자리에서 번진 빛이 온몸을 덮었다가 걷힘. EvolveChangeTime에는 완전히 가려짐
	static void Envelop(AActor& Actor);

	virtual void Tick(float DeltaSeconds) override;

protected:
	virtual void BeginPlay() override;

private:
	// 종류에 맞춰 입자의 모양과 개수를 정함. BeginPlay보다 먼저 호출
	void Configure(ERootEffect Effect, const FLinearColor& Tint);
	void ConfigureEvolve();
	void ConfigureLaser(bool bHit, const FLinearColor& Tint);
	FRootSpriteLayer& AddLayer(ERootSprite Sprite, int32 Count);

	// 바닥을 따라 퍼지거나 Direction 쪽으로 날리는 먼지
	FRootSpriteLayer& AddDust(int32 Count, float Speed, float Life, float Size, float Opacity);
	void AddFlash(const FVector& Location, float Size, float Brightness, float Life);
	float FindFloorHeight() const;
	void UpdateRibbons();

	UPROPERTY()
	TObjectPtr<URootEmitterComponent> Pieces;

	// 윤활유 방울
	UPROPERTY()
	TObjectPtr<URootEmitterComponent> Drops;

	// 펫을 감싸고 올라가는 빛줄기. 진화할 때만 만듦
	UPROPERTY(Transient)
	TObjectPtr<URootRibbonComponent> Ribbons;

	UPROPERTY()
	TObjectPtr<UPointLightComponent> Light;

	UPROPERTY()
	TObjectPtr<UMaterialInterface> OverlayMaterial;

	UPROPERTY()
	TObjectPtr<UMaterialInterface> OilMaterial;

	UPROPERTY()
	TObjectPtr<UMaterialInterface> EvolveMaterial;

	TArray<FRootSpriteLayer> Layers;
	FLinearColor Color = FLinearColor::White;
	float Duration = 0.6f;
	float ElapsedTime = 0.0f;
	float LightIntensity = 0.0f;
	bool bEvolve = false;
};
