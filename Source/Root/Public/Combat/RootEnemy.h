#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "Inventory/RootInventoryComponent.h"
#include "RootEnemy.generated.h"

class UAnimMontage;
class URootHealthComponent;
class UStaticMeshComponent;

// 생체-기계 기생충. 가까이 온 플레이어를 쫓아가 근접 공격하고, 멀어지면 제자리로 돌아감
UCLASS()
class ROOT_API ARootEnemy : public ACharacter
{
	GENERATED_BODY()

public:
	ARootEnemy();

	// Duration초 동안 이동과 공격이 SpeedScale배로 느려지고 겉이 Color로 물듦
	void Slow(float SpeedScale, float Duration, const FLinearColor& Color);

	// 제자리에 박힌 적과 bHeavy인 적은 밀리지 않음
	void KnockBack(const FVector& Velocity);

	bool IsHeavy() const { return bHeavy; }

protected:
	virtual void BeginPlay() override;

	// 준비 동작을 시작함. 대상을 바라보고 제자리에 멈춤
	virtual void StartAttack(APawn* Target);

	// 준비 동작이 끝난 순간 호출. 기본은 사거리 안의 대상에게 바로 피해를 줌
	virtual void PerformAttack(APawn* Target);

	virtual void HandleDepleted(AController* Killer);

	// 쓰러뜨린 기록에서 다른 적과 구분하는 이름. 보통 적은 비어 있음
	virtual FName GetRecordName() const { return NAME_None; }

	// 이 거리 안에 들어오면 더 다가가지 않고 공격함
	virtual float GetAttackReach() const { return AttackRange; }

	bool IsWindingUp() const;
	bool IsAttackReady() const;

	// 공격하느라 움직이지도, 다음 행동을 정하지도 않는 중
	virtual bool IsBusy() const { return IsWindingUp(); }
	APawn* FindTarget() const;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Enemy")
	TObjectPtr<URootHealthComponent> Health;

	// 스켈레탈 메시를 정하기 전까지 보이는 구체
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Enemy")
	TObjectPtr<UStaticMeshComponent> PlaceholderBody;

	UPROPERTY(EditDefaultsOnly, Category = "Enemy", meta = (ClampMin = "0", Units = "cm"))
	float SightRadius = 900.0f;

	// 태어난 자리에서 이보다 멀리 있는 플레이어는 쫓지 않음
	UPROPERTY(EditDefaultsOnly, Category = "Enemy", meta = (ClampMin = "0", Units = "cm"))
	float LeashRadius = 1800.0f;

	UPROPERTY(EditDefaultsOnly, Category = "Attack", meta = (ClampMin = "0"))
	float AttackDamage = 10.0f;

	UPROPERTY(EditDefaultsOnly, Category = "Attack", meta = (ClampMin = "1", Units = "cm"))
	float AttackRange = 170.0f;

	UPROPERTY(EditDefaultsOnly, Category = "Attack", meta = (ClampMin = "0.1", Units = "s"))
	float AttackInterval = 1.5f;

	// 공격 전 준비 동작 시간. 이 사이에 피하거나 방어할 수 있음
	UPROPERTY(EditDefaultsOnly, Category = "Attack", meta = (ClampMin = "0.01", Units = "s"))
	float AttackWindup = 0.5f;

	UPROPERTY(EditDefaultsOnly, Category = "Attack")
	TObjectPtr<UAnimMontage> AttackMontage;

	UPROPERTY(EditDefaultsOnly, Category = "Loot")
	TArray<FRootItemStack> Loot;

	// 드물게 떨어뜨리는 무기의 확률에 곱하는 값
	UPROPERTY(EditDefaultsOnly, Category = "Loot", meta = (ClampMin = "0"))
	float WeaponDropScale = 1.0f;

	UPROPERTY(EditDefaultsOnly, Category = "Enemy")
	bool bHeavy = false;

	// 플레이어가 적을 쓰러뜨렸을 때 얻는 경험치
	UPROPERTY(EditAnywhere, Category = "Enemy", meta = (ClampMin = "0"))
	int32 Experience = 15;

private:
	void Think();
	void MoveTowards(AActor* Target);
	void ReturnHome();
	void FinishWindup();
	void EndSlow();

	FVector HomeLocation = FVector::ZeroVector;
	TWeakObjectPtr<APawn> AttackTarget;
	FTimerHandle ThinkTimerHandle;
	FTimerHandle WindupTimerHandle;
	FTimerHandle SlowTimerHandle;
	float SlowRate = 1.0f;
	double NextAttackTime = 0.0;
	bool bChasing = false;
	bool bPathWarningLogged = false;
};
