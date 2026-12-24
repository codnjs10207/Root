#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Inventory/RootInventoryComponent.h"
#include "TimerManager.h"
#include "RootCombatComponent.generated.h"

class ACharacter;
class ARootPlayerState;
class UAnimMontage;

// 무기 강화 한 단계
USTRUCT(BlueprintType)
struct FRootWeaponTier
{
	GENERATED_BODY()

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon")
	FText DisplayName;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon")
	TArray<FRootItemStack> Cost;

	// 이 단계의 공격력. 기본 공격력 대신 사용
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon", meta = (ClampMin = "0"))
	float AttackDamage = 30.0f;

	// 광석을 직접 부술 때 아이템마다 더 얻는 개수
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon", meta = (ClampMin = "0"))
	int32 MiningBonus = 0;

	// 비워 두면 기본 공격 모션 사용
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon")
	TObjectPtr<UAnimMontage> AttackMontage;
};

DECLARE_MULTICAST_DELEGATE(FRootAttackStarted);
DECLARE_MULTICAST_DELEGATE_OneParam(FRootGuardChanged, bool);

// 플레이어의 공격(플라즈마 커터), 방어(전자기 방패), 대시
UCLASS(ClassGroup = (Root))
class ROOT_API URootCombatComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	URootCombatComponent();

	void TryAttack();
	void TryDash();
	void SetGuarding(bool bNewGuarding);

	UFUNCTION(BlueprintPure, Category = "Combat")
	bool IsGuarding() const { return bGuarding; }

	// 대시 중이면 0, 방어 중이면 줄어든 피해를 반환
	float ModifyIncomingDamage(float Damage) const;

	// 마지막 단계까지 강화했으면 nullptr
	const FRootWeaponTier* GetNextWeaponTier() const;
	void UpgradeWeapon();

	int32 GetMiningBonus() const;

	// 장비의 모습과 효과를 맞추는 데 사용
	FRootAttackStarted OnAttackStarted;
	FRootGuardChanged OnGuardChanged;

protected:
	UPROPERTY(EditDefaultsOnly, Category = "Attack", meta = (ClampMin = "0"))
	float AttackDamage = 20.0f;

	UPROPERTY(EditDefaultsOnly, Category = "Attack", meta = (ClampMin = "0.1", Units = "s"))
	float AttackInterval = 0.6f;

	// 공격을 시작한 뒤 실제로 맞기까지의 시간. 모션의 휘두르는 순간에 맞춤
	UPROPERTY(EditDefaultsOnly, Category = "Attack", meta = (ClampMin = "0.01", Units = "s"))
	float AttackHitDelay = 0.2f;

	// 캐릭터 중심에서 공격 구체 중심까지의 거리
	UPROPERTY(EditDefaultsOnly, Category = "Attack", meta = (ClampMin = "0", Units = "cm"))
	float AttackReach = 90.0f;

	UPROPERTY(EditDefaultsOnly, Category = "Attack", meta = (ClampMin = "1", Units = "cm"))
	float AttackRadius = 80.0f;

	UPROPERTY(EditDefaultsOnly, Category = "Attack")
	TObjectPtr<UAnimMontage> AttackMontage;

	// 작업대에서 차례대로 강화하는 단계
	UPROPERTY(EditDefaultsOnly, Category = "Attack")
	TArray<FRootWeaponTier> WeaponTiers;

	// 방어 중 받는 피해의 비율
	UPROPERTY(EditDefaultsOnly, Category = "Guard", meta = (ClampMin = "0", ClampMax = "1"))
	float GuardDamageScale = 0.3f;

	UPROPERTY(EditDefaultsOnly, Category = "Dash", meta = (ClampMin = "0", Units = "cm/s"))
	float DashSpeed = 1500.0f;

	UPROPERTY(EditDefaultsOnly, Category = "Dash", meta = (ClampMin = "0.1", Units = "s"))
	float DashInterval = 1.0f;

	// 대시를 시작한 뒤 피해를 받지 않는 시간
	UPROPERTY(EditDefaultsOnly, Category = "Dash", meta = (ClampMin = "0", Units = "s"))
	float DashInvulnerableTime = 0.3f;

	// 완전 충전을 1로 볼 때 한 번에 쓰는 배터리
	UPROPERTY(EditDefaultsOnly, Category = "Battery", meta = (ClampMin = "0", ClampMax = "1"))
	float AttackBatteryCost = 0.001f;

	UPROPERTY(EditDefaultsOnly, Category = "Battery", meta = (ClampMin = "0", ClampMax = "1"))
	float DashBatteryCost = 0.005f;

private:
	ACharacter* GetCharacter() const;
	ARootPlayerState* GetRootPlayerState() const;

	// 강화하지 않았으면 nullptr
	const FRootWeaponTier* GetCurrentWeaponTier() const;
	void ApplyAttackHit();
	void ConsumeBattery(float Cost) const;

	FTimerHandle AttackHitTimerHandle;
	double NextAttackTime = 0.0;
	double NextDashTime = 0.0;
	double InvulnerableUntil = 0.0;
	bool bGuarding = false;
};
