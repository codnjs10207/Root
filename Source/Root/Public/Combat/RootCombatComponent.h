#pragma once

#include "CoreMinimal.h"
#include "Combat/RootWeaponData.h"
#include "Components/ActorComponent.h"
#include "TimerManager.h"
#include "RootCombatComponent.generated.h"

class ACharacter;
class ARootPlayerState;
class UAnimMontage;
class UAnimSequenceBase;
class URootViewComponent;

DECLARE_MULTICAST_DELEGATE_OneParam(FRootAttackStarted, const FRootAttackMotion&);
DECLARE_MULTICAST_DELEGATE_OneParam(FRootGuardChanged, bool);

// 플레이어의 공격(고른 무기), 방어(전자기 방패), 대시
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

	// 휘두르거나 막거나 대시하는 중
	bool IsBusy() const;

	// 대시 중이면 0, 방어 중이면 줄어든 피해를 반환
	float ModifyIncomingDamage(float Damage) const;

	int32 GetMiningBonus() const;

	// 내구도가 있고 플레이어가 아닌 액터만 공격에 맞음
	static bool IsAttackTarget(const AActor* Actor);

	// 맞는 순간의 멈춤을 진행함
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	// 공격 한 번에 맞은 액터들에게 피해와 무기의 특기를 적용. HitOrigin은 휘두른 자리나 리벳이 닿은 자리
	void HitTargets(const TArray<AActor*>& Targets, const FVector& HitOrigin, const URootWeaponData* Weapon, float Damage);

	// 장비의 모습과 효과를 맞추는 데 사용
	FRootAttackStarted OnAttackStarted;
	FRootGuardChanged OnGuardChanged;

protected:
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	// 여기의 공격력, 간격, 거리는 무기가 없을 때 사용. 모션은 무기에 정한 것이 없을 때도 사용
	UPROPERTY(EditDefaultsOnly, Category = "Attack", meta = (ClampMin = "0"))
	float AttackDamage = 20.0f;

	UPROPERTY(EditDefaultsOnly, Category = "Attack", meta = (ClampMin = "0.1", Units = "s"))
	float AttackInterval = 0.6f;

	// 캐릭터 중심에서 공격 구체 중심까지의 거리
	UPROPERTY(EditDefaultsOnly, Category = "Attack", meta = (ClampMin = "0", Units = "cm"))
	float AttackReach = 90.0f;

	UPROPERTY(EditDefaultsOnly, Category = "Attack", meta = (ClampMin = "1", Units = "cm"))
	float AttackRadius = 80.0f;

	UPROPERTY(EditDefaultsOnly, Category = "Attack")
	FRootAttackMotion AttackMotion;

	// AttackMotion의 모션 대신 재생할 몽타주
	UPROPERTY(EditDefaultsOnly, Category = "Attack")
	TObjectPtr<UAnimMontage> AttackMontage;

	// 휘두르는 동안의 걸음 속도. 쏘는 무기는 느려지지 않음
	UPROPERTY(EditDefaultsOnly, Category = "Attack", meta = (ClampMin = "0", ClampMax = "1"))
	float AttackMoveScale = 0.25f;

	// 맞는 순간 게임이 멈춘 듯 느려지는 실제 시간과, 그 뒤 부드럽게 풀리는 시간
	UPROPERTY(EditDefaultsOnly, Category = "Attack", meta = (ClampMin = "0", ClampMax = "0.3", Units = "s"))
	float HitStopTime = 0.075f;

	UPROPERTY(EditDefaultsOnly, Category = "Attack", meta = (ClampMin = "0.01", ClampMax = "0.3", Units = "s"))
	float HitStopRelease = 0.05f;

	// 적을 쓰러뜨리는 일격은 멈춤이 이만큼 길어짐
	UPROPERTY(EditDefaultsOnly, Category = "Attack", meta = (ClampMin = "1", ClampMax = "4"))
	float FinishHitStopScale = 1.75f;

	// 방어 중 받는 피해의 비율
	UPROPERTY(EditDefaultsOnly, Category = "Guard", meta = (ClampMin = "0", ClampMax = "1"))
	float GuardDamageScale = 0.3f;

	// 방패를 든 자세로 쓸 모션. GuardPoseTime 순간의 자세로 멈춰 있음
	UPROPERTY(EditDefaultsOnly, Category = "Guard")
	TObjectPtr<UAnimSequenceBase> GuardAnimation;

	UPROPERTY(EditDefaultsOnly, Category = "Guard", meta = (ClampMin = "0", Units = "s"))
	float GuardPoseTime = 0.667f;

	// 걸으면서 상체만 바꾸도록 ABP_Unarmed에 만든 슬롯
	UPROPERTY(EditDefaultsOnly, Category = "Guard")
	FName GuardSlot = TEXT("UpperBody");

	UPROPERTY(EditDefaultsOnly, Category = "Dash", meta = (ClampMin = "0", Units = "cm"))
	float DashDistance = 450.0f;

	// DashDistance를 가는 데 걸리는 시간. 짧을수록 빠름
	UPROPERTY(EditDefaultsOnly, Category = "Dash", meta = (ClampMin = "0.05", Units = "s"))
	float DashDuration = 0.42f;

	UPROPERTY(EditDefaultsOnly, Category = "Dash", meta = (ClampMin = "0.1", Units = "s"))
	float DashInterval = 1.0f;

	// 대시를 시작한 뒤 피해를 받지 않는 시간
	UPROPERTY(EditDefaultsOnly, Category = "Dash", meta = (ClampMin = "0", Units = "s"))
	float DashInvulnerableTime = 0.42f;

	UPROPERTY(EditDefaultsOnly, Category = "Dash")
	TObjectPtr<UAnimSequenceBase> DashAnimation;

	// 몸을 앞으로 던지는 순간
	UPROPERTY(EditDefaultsOnly, Category = "Dash", meta = (ClampMin = "0", Units = "s"))
	float DashAnimationStart = 0.07f;

	UPROPERTY(EditDefaultsOnly, Category = "Dash", meta = (ClampMin = "0.1"))
	float DashAnimationRate = 1.5f;

	// 대시 모션을 보여 주는 시간. 착지하는 동작까지 보이도록 DashDuration보다 조금 길게 함
	UPROPERTY(EditDefaultsOnly, Category = "Dash", meta = (ClampMin = "0.05", Units = "s"))
	float DashPoseTime = 0.48f;

	// 완전 충전을 1로 볼 때 한 번에 쓰는 배터리
	UPROPERTY(EditDefaultsOnly, Category = "Battery", meta = (ClampMin = "0", ClampMax = "1"))
	float AttackBatteryCost = 0.01f;

	UPROPERTY(EditDefaultsOnly, Category = "Battery", meta = (ClampMin = "0", ClampMax = "1"))
	float DashBatteryCost = 0.08f;

private:
	ACharacter* GetCharacter() const;
	ARootPlayerState* GetRootPlayerState() const;

	// 들고 있는 무기가 없으면 nullptr
	const URootWeaponData* GetWeapon() const;
	const FRootWeaponTier* GetWeaponTier() const;
	const FRootAttackMotion& GetMotion(const URootWeaponData* Weapon) const;
	float GetAttackDamage() const;
	void PlayAttackAnimation(const URootWeaponData* Weapon) const;
	void PlayGuardPose() const;
	void EndDash();

	// Animation을 Start부터 Duration초 동안 재생하고 평소 자세로 돌아감
	void PlayAnimation(UAnimSequenceBase* Animation, FName Slot, float Start, float Rate, float Duration) const;

	void EndSwing();
	void ApplyAttackHit();

	// 바라보는 쪽의 적, 광석, 정면 순서로 겨눠 리벳을 쏨
	void Shoot(const URootWeaponData& Weapon);
	FVector FindShotDirection(const FVector& Start, float Range) const;

	// 1인칭이 아니면 nullptr
	const URootViewComponent* FindFirstPersonView() const;

	// Muzzle에서 화면 가운데의 점이 가리키는 곳으로 쏘는 방향
	FVector FindViewShotDirection(const URootViewComponent& View, const FVector& Muzzle, float Range) const;

	// 때린 쪽에서 본 Target의 겉면. 겹쳐 있어 겉면이 없으면 몸과 휘두른 자리의 가운데
	FVector FindHitLocation(const AActor& Target, const FVector& HitOrigin) const;

	// 이 공격으로 적이 쓰러졌으면 true
	bool HitTarget(AActor& Target, const FVector& HitLocation, const URootWeaponData* Weapon, float Damage);
	void ChainLightning(const AActor& Source, const TArray<AActor*>& AlreadyHit, const URootWeaponData& Weapon, float Damage);
	void StartHitStop(float Scale);

	// 스킬로 아끼는 양을 뺀 실제 소모량
	float GetBatteryCost(float Cost) const;
	void ConsumeBattery(float Cost) const;

	FTimerHandle AttackHitTimerHandle;
	FTimerHandle SwingTimerHandle;
	FTimerHandle DashTimerHandle;
	double NextAttackTime = 0.0;
	double NextDashTime = 0.0;
	double DashEndTime = 0.0;
	double InvulnerableUntil = 0.0;
	bool bGuarding = false;

	// 멈춤이 시작된 뒤의 실제 시간과 그 길이
	float HitStopElapsed = 0.0f;
	float HitStopScale = 0.0f;
};
