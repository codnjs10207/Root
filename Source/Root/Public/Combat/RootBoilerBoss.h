#pragma once

#include "CoreMinimal.h"
#include "Combat/RootEnemy.h"
#include "RootBoilerBoss.generated.h"

class ARootBee;
class ARootFireball;
class UPointLightComponent;
class URootEmitterComponent;

// 심장 엔진을 지키는 폭주한 보일러. 가까우면 드릴로 찌르거나 바닥을 내리찍고, 멀면 불덩이를 뱉음.
// 내구도가 절반이 되면 벌을 부르고 빨라짐
UCLASS()
class ROOT_API ARootBoilerBoss : public ARootEnemy
{
	GENERATED_BODY()

public:
	// 이 보스를 쓰러뜨린 기록의 이름. 저장에 남으므로 바꾸지 말 것
	inline static const FName RecordName = TEXT("BoilerBoss");

	ARootBoilerBoss();

	virtual void Tick(float DeltaSeconds) override;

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

	UPROPERTY(EditDefaultsOnly, Category = "Attack", meta = (ClampMin = "0"))
	float DrillDamage = 20.0f;

	// 바닥을 내리찍는 공격. 뛰어오르면 피할 수 있음
	UPROPERTY(EditDefaultsOnly, Category = "Attack", meta = (ClampMin = "0"))
	float SlamDamage = 16.0f;

	UPROPERTY(EditDefaultsOnly, Category = "Attack", meta = (ClampMin = "0", Units = "cm"))
	float SlamRadius = 520.0f;

	UPROPERTY(EditDefaultsOnly, Category = "Attack", meta = (ClampMin = "0"))
	float FireballDamage = 10.0f;

	// 불덩이가 닿는 거리
	UPROPERTY(EditDefaultsOnly, Category = "Attack", meta = (ClampMin = "0", Units = "cm"))
	float FireballRange = 1900.0f;

	UPROPERTY(EditDefaultsOnly, Category = "Attack", meta = (ClampMin = "0.1", Units = "s"))
	float FireballInterval = 5.0f;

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
		Fireball
	};

	void UpdateFight();
	void Enrage();
	void SpawnMinions();
	void SpitFireballs(const APawn& Target);
	void Slam();
	void UpdatePose(float DeltaSeconds);

	UPROPERTY()
	TArray<TObjectPtr<UStaticMeshComponent>> Legs;

	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> DrillArm;

	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> DrillBit;

	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> ClawArm;

	// 내리찍기 전에 닿는 범위를 바닥에 보여 주는 고리
	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> WarningRing;

	UPROPERTY()
	TObjectPtr<UPointLightComponent> FurnaceLight;

	UPROPERTY()
	TObjectPtr<URootEmitterComponent> Smoke;

	UPROPERTY()
	TObjectPtr<UMaterialInterface> RingMaterial;

	EPattern Pattern = EPattern::Drill;
	FTimerHandle FightTimerHandle;
	double NextFireballTime = 0.0;
	double LastSeenTime = 0.0;
	double WindupStartTime = 0.0;
	float WalkPhase = 0.0f;

	// 드릴을 내민 정도와 몸을 들어 올린 정도
	float Thrust = 0.0f;
	float Lift = 0.0f;

	// 싸움을 시작할 때까지 플레이어가 맞은 횟수와 대시한 횟수
	int32 HitsBeforeFight = 0;
	int32 DashesBeforeFight = 0;

	int32 CloseAttackCount = 0;
	bool bFighting = false;
	bool bEnraged = false;
};
