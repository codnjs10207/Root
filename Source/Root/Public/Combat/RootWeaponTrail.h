#pragma once

#include "CoreMinimal.h"
#include "ProceduralMeshComponent.h"
#include "RootWeaponTrail.generated.h"

class UMaterialInstanceDynamic;
class UMaterialInterface;
class UStaticMeshComponent;

// 손에 쥔 무기의 날이 실제로 지나간 자리에 남는 빛의 띠
UCLASS()
class ROOT_API URootWeaponTrail : public UProceduralMeshComponent
{
	GENERATED_BODY()

public:
	URootWeaponTrail(const FObjectInitializer& ObjectInitializer);

	// Delay초 뒤부터 Duration초 동안 Weapon을 따라감. Weapon은 +Z가 날의 끝이어야 함
	void Follow(const UStaticMeshComponent& Weapon, const FLinearColor& Color, float Delay, float Duration);

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

private:
	struct FSample
	{
		FVector Base = FVector::ZeroVector;
		FVector Tip = FVector::ZeroVector;
		float Time = 0.0f;
	};

	void AddSample();
	void UpdateRibbon();

	UPROPERTY()
	TObjectPtr<UMaterialInterface> TrailMaterial;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> Material;

	TWeakObjectPtr<const UStaticMeshComponent> Source;
	TArray<FSample> Samples;

	// Follow를 부른 뒤의 시간
	float ElapsedTime = 0.0f;
	float StartTime = 0.0f;
	float EndTime = 0.0f;

	// 띠가 남는 시간과 시작하는 자리. 보는 시점에 따라 다름
	float TrailTime = 0.0f;
	double TrailBase = 0.0;
};
