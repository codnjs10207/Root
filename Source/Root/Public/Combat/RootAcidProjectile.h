#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "RootAcidProjectile.generated.h"

class UMaterialInterface;
class UProjectileMovementComponent;
class USphereComponent;
class UStaticMeshComponent;

// 둥지가 뱉는 금속 산. 플레이어에게 닿으면 피해를 주고, 벽에 닿으면 사라짐
UCLASS()
class ROOT_API ARootAcidProjectile : public AActor
{
	GENERATED_BODY()

public:
	ARootAcidProjectile();

	void SetDamage(float NewDamage) { Damage = NewDamage; }

protected:
	virtual void BeginPlay() override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Projectile")
	TObjectPtr<USphereComponent> Collision;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Projectile")
	TObjectPtr<UStaticMeshComponent> Mesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Projectile")
	TObjectPtr<UProjectileMovementComponent> Movement;

	UPROPERTY(EditDefaultsOnly, Category = "Projectile")
	TObjectPtr<UMaterialInterface> AcidMaterial;

	UPROPERTY(EditDefaultsOnly, Category = "Projectile")
	FLinearColor AcidColor = FLinearColor(0.30f, 1.0f, 0.06f);

private:
	UFUNCTION()
	void HandleOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp,
		int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

	UFUNCTION()
	void HandleStopped(const FHitResult& ImpactResult);

	float Damage = 0.0f;
};
