#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "RootHealthComponent.generated.h"

class AController;
class UDamageType;

// 마지막 피해를 준 컨트롤러를 전달. 환경 피해면 nullptr
DECLARE_MULTICAST_DELEGATE_OneParam(FRootHealthDepletedSignature, AController*);

// 내구도. 소유한 액터가 언리얼 기본 피해(ApplyDamage)를 받으면 줄어듦
UCLASS(ClassGroup = (Root))
class ROOT_API URootHealthComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	URootHealthComponent();

	UFUNCTION(BlueprintPure, Category = "Health")
	float GetHealthRatio() const { return Health / MaxHealth; }

	UFUNCTION(BlueprintPure, Category = "Health")
	bool IsDepleted() const { return Health <= 0.0f; }

	float GetMaxHealth() const { return MaxHealth; }

	void Heal(float Amount);
	void RestoreFull();

	FRootHealthDepletedSignature OnDepleted;

	// 액터의 생성자에서 기본값을 정할 때 사용
	void SetMaxHealth(float NewMaxHealth);

protected:
	virtual void BeginPlay() override;

	UPROPERTY(EditAnywhere, Category = "Health", meta = (ClampMin = "1"))
	float MaxHealth = 100.0f;

private:
	UFUNCTION()
	void HandleDamage(AActor* DamagedActor, float Damage, const UDamageType* DamageType, AController* InstigatedBy, AActor* DamageCauser);

	float Health = 100.0f;
};
