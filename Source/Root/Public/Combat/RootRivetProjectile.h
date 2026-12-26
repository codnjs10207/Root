#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "RootRivetProjectile.generated.h"

class UMaterialInstanceDynamic;
class UMaterialInterface;
class URootCombatComponent;
class URootWeaponData;
class UStaticMeshComponent;

// 리벳 총이 쏘는 리벳. 처음 닿은 적이나 광석을 때리고, 벽에 닿거나 사거리를 다 가면 사라짐
UCLASS(NotPlaceable, Transient)
class ROOT_API ARootRivetProjectile : public AActor
{
	GENERATED_BODY()

public:
	ARootRivetProjectile();

	// 날아가는 동안 무기를 바꿔도 쏜 순간의 무기와 피해로 때림
	static void Launch(URootCombatComponent& Shooter, const FVector& Start, const FVector& Direction, const URootWeaponData& SourceWeapon,
		float ShotDamage);

	virtual void Tick(float DeltaSeconds) override;

protected:
	UPROPERTY(VisibleAnywhere, Category = "Projectile")
	TObjectPtr<UStaticMeshComponent> Mesh;

	// 뒤로 남는 빛줄기
	UPROPERTY(VisibleAnywhere, Category = "Projectile")
	TObjectPtr<UStaticMeshComponent> Trail;

	UPROPERTY(EditDefaultsOnly, Category = "Projectile")
	TObjectPtr<UMaterialInterface> TrailMaterial;

	UPROPERTY(EditDefaultsOnly, Category = "Projectile", meta = (ClampMin = "1", Units = "cm/s"))
	float Speed = 3600.0f;

	// 리벳은 작지만 빗나간 느낌이 들지 않도록 조금 넓게 맞음
	UPROPERTY(EditDefaultsOnly, Category = "Projectile", meta = (ClampMin = "1", Units = "cm"))
	float HitRadius = 14.0f;

private:
	UPROPERTY(Transient)
	TObjectPtr<const URootWeaponData> Weapon;

	TWeakObjectPtr<URootCombatComponent> Combat;
	float Damage = 0.0f;
	float RemainingRange = 0.0f;
};
