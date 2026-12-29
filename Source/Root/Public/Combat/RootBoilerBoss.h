#pragma once

#include "CoreMinimal.h"
#include "Combat/RootAttackArea.h"
#include "Combat/RootEnemy.h"
#include "RootBoilerBoss.generated.h"

class ARootBee;
class ARootBoilerBomb;
class ARootFireball;
class UPointLightComponent;
struct FCollisionQueryParams;
class URootAttackWarning;
class URootEmitterComponent;

// 심장 엔진을 지키는 폭주한 보일러. 가까우면 드릴로 찌르거나 바닥을 내리찍고, 멀면 불덩이를 뱉거나 돌진함.
// 내구도가 절반이 되면 벌을 부르고 빨라지며, 둘레에 증기를 뿜고 굴뚝으로 불덩이를 쏘아 올림.
// 모든 공격은 닿는 자리를 바닥에 먼저 보여 줌.
// 싸우는 동안 두 번 멈춰 서서 스스로 수리하며, 그동안 많이 맞으면 끊기고 수리 부품을 떨어뜨림
UCLASS()
class ROOT_API ARootBoilerBoss : public ARootEnemy
{
	GENERATED_BODY()

public:
	// 이 보스를 쓰러뜨린 기록의 이름. 저장에 남으므로 바꾸지 말 것
	inline static const FName RecordName = TEXT("BoilerBoss");

	ARootBoilerBoss();

	virtual void Tick(float DeltaSeconds) override;
	virtual float TakeDamage(float DamageAmount, const FDamageEvent& DamageEvent, AController* EventInstigator, AActor* DamageCauser) override;

	// 플레이어와 싸우는 중이면 true. 화면 위에 내구도를 보여 줄 때 사용
	bool IsFighting() const { return bFighting; }
	float GetHealthRatio() const;
	FText GetBossName() const;

protected:
	virtual void BeginPlay() override;
	virtual void StartAttack(APawn* Target) override;
	virtual void PerformAttack(APawn* Target) override;
	virtual void HandleDepleted(AController* Killer) override;
	virtual FName GetRecordName() const override { return RecordName; }
	virtual float GetAttackReach() const override;
	virtual bool IsBusy() const override;

	UPROPERTY(EditDefaultsOnly, Category = "Attack", meta = (ClampMin = "0"))
	float DrillDamage = 20.0f;

	// 드릴이 닿는 거리와, 정면에서 양옆으로 닿는 각도
	UPROPERTY(EditDefaultsOnly, Category = "Attack", meta = (ClampMin = "0", Units = "cm"))
	float DrillRadius = 400.0f;

	UPROPERTY(EditDefaultsOnly, Category = "Attack", meta = (ClampMin = "0", ClampMax = "180", Units = "deg"))
	float DrillHalfAngle = 50.0f;

	// 바닥을 내리찍는 공격. 뛰어오르면 피할 수 있음
	UPROPERTY(EditDefaultsOnly, Category = "Attack", meta = (ClampMin = "0"))
	float SlamDamage = 16.0f;

	UPROPERTY(EditDefaultsOnly, Category = "Attack", meta = (ClampMin = "0", Units = "cm"))
	float SlamRadius = 520.0f;

	UPROPERTY(EditDefaultsOnly, Category = "Attack", meta = (ClampMin = "0"))
	float FireballDamage = 10.0f;

	// 이보다 가까운 플레이어에게 불덩이, 돌진, 포격을 씀
	UPROPERTY(EditDefaultsOnly, Category = "Attack", meta = (ClampMin = "0", Units = "cm"))
	float RangedReach = 1900.0f;

	// 멀리서 쓰는 공격 사이의 시간
	UPROPERTY(EditDefaultsOnly, Category = "Attack", meta = (ClampMin = "0.1", Units = "s"))
	float RangedInterval = 5.0f;

	UPROPERTY(EditDefaultsOnly, Category = "Charge", meta = (ClampMin = "0"))
	float ChargeDamage = 24.0f;

	// 벽이나 도랑이 없을 때 돌진하는 거리
	UPROPERTY(EditDefaultsOnly, Category = "Charge", meta = (ClampMin = "0", Units = "cm"))
	float ChargeDistance = 1300.0f;

	UPROPERTY(EditDefaultsOnly, Category = "Charge", meta = (ClampMin = "1", Units = "cm/s"))
	float ChargeSpeed = 1700.0f;

	// 돌진하다 벽에 박고 멈춰 있는 시간. 플레이어가 때릴 기회
	UPROPERTY(EditDefaultsOnly, Category = "Charge", meta = (ClampMin = "0", Units = "s"))
	float StunTime = 2.2f;

	// 둘레로 뿜는 증기. 몸에 바싹 붙으면 닿지 않음
	UPROPERTY(EditDefaultsOnly, Category = "Steam", meta = (ClampMin = "0"))
	float SteamDamage = 18.0f;

	UPROPERTY(EditDefaultsOnly, Category = "Steam", meta = (ClampMin = "0", Units = "cm"))
	float SteamInnerRadius = 280.0f;

	UPROPERTY(EditDefaultsOnly, Category = "Steam", meta = (ClampMin = "0", Units = "cm"))
	float SteamRadius = 740.0f;

	UPROPERTY(EditDefaultsOnly, Category = "Bomb", meta = (ClampMin = "0"))
	float BombDamage = 12.0f;

	UPROPERTY(EditDefaultsOnly, Category = "Bomb", meta = (ClampMin = "0", Units = "cm"))
	float BombRadius = 170.0f;

	UPROPERTY(EditDefaultsOnly, Category = "Bomb", meta = (ClampMin = "1"))
	int32 BombCount = 5;

	// 쏘아 올린 뒤 떨어질 때까지의 시간
	UPROPERTY(EditDefaultsOnly, Category = "Bomb", meta = (ClampMin = "0.1", Units = "s"))
	float BombFallTime = 1.3f;

	UPROPERTY(EditDefaultsOnly, Category = "Attack")
	TSubclassOf<ARootFireball> FireballClass;

	UPROPERTY(EditDefaultsOnly, Category = "Attack")
	TSubclassOf<ARootBee> MinionClass;

	UPROPERTY(EditDefaultsOnly, Category = "Attack", meta = (ClampMin = "0"))
	int32 MinionCount = 2;

private:
	enum class EPattern : uint8
	{
		Drill,
		Slam,
		Fireball,
		Charge,
		Steam,
		Bomb
	};

	void UpdateFight();
	void Enrage();
	void SpawnMinions();

	EPattern ChoosePattern(const APawn& Target);

	// 고른 공격이 닿을 자리를 정하고 준비 시간을 맞춤. 여기서 정한 자리는 공격이 끝날 때까지 바뀌지 않음
	void AimAttack(const APawn& Target);
	void AimFireballs(const APawn& Target);
	void ShowWarnings();
	static float GetWindupTime(EPattern InPattern);

	// 닿은 플레이어에게 피해를 줌. bGroundOnly면 뛰어오른 플레이어는 맞지 않음
	void HitPlayers(const FRootAttackArea& Area, float Damage, bool bGroundOnly);
	void Slam();
	void BlowSteam();
	void SpitFireballs();
	void LaunchBombs(const APawn& Target);

	// 벽에 박거나 도랑 앞에 멈출 때까지 Direction으로 갈 수 있는 거리
	float FindChargeDistance(const FVector& Direction, bool& bOutHitsWall) const;
	void StartCharge();
	void UpdateCharge(float DeltaSeconds);
	void EndCharge();

	// 스스로 수리하기. 준비 동작이 끝나면 정한 양을 고르게 회복함
	bool ShouldRepair() const;
	void StartRepair();
	void UpdateRepair();
	void EndRepair();

	// 준비와 수리 동안 많이 맞아 끊김. 기절하고 수리 부품을 떨어뜨림
	void BreakRepair();

	// 둘레의 걸을 수 있는 바닥에 수리 부품을 떨어뜨림
	void DropRepairParts(int32 Count);

	// Spot 아래에 보스가 선 높이의 바닥이 있으면 그 자리를 찾음. 쇳물 위나 벽 속이면 false
	bool FindFloor(const FVector& Spot, const FCollisionQueryParams& QueryParams, FVector& OutGround) const;

	FVector GetFeetLocation() const;
	void UpdatePose(float DeltaSeconds);

	UPROPERTY()
	TArray<TObjectPtr<UStaticMeshComponent>> Legs;

	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> DrillArm;

	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> DrillBit;

	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> ClawArm;

	// 공격이 닿을 자리를 바닥에 보여 줌. 불덩이는 세 갈래라 셋이 필요함
	UPROPERTY()
	TArray<TObjectPtr<URootAttackWarning>> Warnings;

	// 수리하는 동안 둘레에 보이는 초록 원. 아직 날아가는 불덩이의 길을 지우지 않도록 따로 둠
	UPROPERTY()
	TObjectPtr<URootAttackWarning> RepairWarning;

	UPROPERTY()
	TObjectPtr<UPointLightComponent> FurnaceLight;

	UPROPERTY()
	TObjectPtr<URootEmitterComponent> Smoke;

	EPattern Pattern = EPattern::Drill;
	FTimerHandle FightTimerHandle;
	double NextRangedTime = 0.0;
	double LastSeenTime = 0.0;
	double WindupStartTime = 0.0;
	float WalkPhase = 0.0f;

	// 이번 공격이 닿는 자리
	TArray<FRootAttackArea> Areas;
	TArray<FRotator> FireballAims;

	// 쏠 때 몸이 흔들려도 예고한 길에서 벗어나지 않도록 겨눈 자리에서 쏨
	FVector FireballMuzzle = FVector::ZeroVector;

	// 이번 돌진의 거리와 끝나는 시각, 이미 부딪힌 플레이어
	TArray<TWeakObjectPtr<APawn>> ChargedPlayers;
	float ChargeLength = 0.0f;
	double ChargeEndTime = 0.0;
	double NextChargeDustTime = 0.0;
	bool bChargeHitsWall = false;
	bool bCharging = false;

	// 큰 공격을 마치고 숨을 고르거나 벽에 박혀 있는 시각
	double RecoverUntil = 0.0;
	bool bStunned = false;

	// 이번 싸움에서 시작한 수리의 횟수, 이번 수리가 시작된 시각, 지금까지 회복한 양, 그동안 받은 피해
	int32 RepairCount = 0;
	double RepairStartTime = 0.0;
	float RepairedHealth = 0.0f;
	float RepairDamage = 0.0f;
	bool bRepairing = false;

	// 드릴을 내민 정도와 몸을 들어 올린 정도. 음수면 움츠림
	float Thrust = 0.0f;
	float Lift = 0.0f;

	// 벽에 박혀 늘어진 정도
	float Slump = 0.0f;

	// 싸움을 시작할 때까지 플레이어가 맞은 횟수와 대시한 횟수
	int32 HitsBeforeFight = 0;
	int32 DashesBeforeFight = 0;

	int32 CloseAttackCount = 0;

	// 격분한 뒤에 가까이서 쓴 큰 공격의 횟수
	int32 EnragedHeavyCount = 0;
	int32 RangedAttackCount = 0;
	bool bFighting = false;
	bool bEnraged = false;
};
