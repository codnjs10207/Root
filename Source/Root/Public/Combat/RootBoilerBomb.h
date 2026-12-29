#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "RootBoilerBomb.generated.h"

class UMaterialInterface;
class UPointLightComponent;
class URootAttackWarning;
class URootEmitterComponent;
class UStaticMeshComponent;

// 보일러 보스가 굴뚝으로 쏘아 올리는 불덩이. 떨어질 자리를 먼저 보여 주고, 정한 시간에 떨어져 터짐
UCLASS(NotPlaceable, Transient)
class ROOT_API ARootBoilerBomb : public AActor
{
	GENERATED_BODY()

public:
	ARootBoilerBomb();

	// Delay초 뒤 Muzzle에서 쏘아 올려 FallTime초 뒤 Ground에 떨어짐. Delay가 지나야 예고 표시가 나옴
	void Launch(const FVector& Muzzle, const FVector& Ground, float Delay, float FallTime, float NewRadius, float NewDamage);

	virtual void Tick(float DeltaSeconds) override;

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Bomb")
	TObjectPtr<UStaticMeshComponent> Mesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Bomb")
	TObjectPtr<URootEmitterComponent> Flame;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Bomb")
	TObjectPtr<UPointLightComponent> Light;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Bomb")
	TObjectPtr<URootAttackWarning> Warning;

private:
	void Fire();
	void Explode();

	UPROPERTY()
	TObjectPtr<UMaterialInterface> BallMaterial;

	FVector StartLocation = FVector::ZeroVector;
	FVector TargetLocation = FVector::ZeroVector;
	FTimerHandle FireTimerHandle;
	float ElapsedTime = 0.0f;
	float Duration = 1.0f;
	float Radius = 0.0f;
	float Damage = 0.0f;
};
