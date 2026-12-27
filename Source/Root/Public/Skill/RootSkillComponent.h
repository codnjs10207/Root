#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "RootSkillComponent.generated.h"

UENUM(BlueprintType)
enum class ERootSkill : uint8
{
	// 농사
	HarvestYield,
	RareChance,
	// 전투
	AttackPower,
	Defense,
	// 탐험
	MoveSpeed,
	BatteryEfficiency
};

// 레벨과 찍은 스킬. 그대로 저장됨
USTRUCT()
struct FRootSkillState
{
	GENERATED_BODY()

	UPROPERTY()
	int32 Level = 1;

	UPROPERTY()
	int32 Experience = 0;

	UPROPERTY()
	int32 SkillPoints = 0;

	UPROPERTY()
	TMap<ERootSkill, int32> Ranks;
};

DECLARE_MULTICAST_DELEGATE(FRootSkillsChanged);

// 경험치, 레벨, 스킬 트리. PlayerState에 붙음
UCLASS(ClassGroup = (Root))
class ROOT_API URootSkillComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	URootSkillComponent();

	void AddExperience(int32 Amount);

	// 찍은 스킬과 오늘 마신 차를 더한 효과. 0.2면 20%
	float GetBonus(ERootSkill Skill) const;

	int32 GetRank(ERootSkill Skill) const { return State.Ranks.FindRef(Skill); }
	int32 GetMaxRank() const { return MaxRank; }

	// 차의 효과를 뺀, 그 단계에서의 스킬 효과
	float GetBonusAtRank(ERootSkill Skill, int32 Rank) const { return Rank * BonusPerRank.FindRef(Skill); }
	int32 GetRequiredExperience() const { return State.Level * ExperiencePerLevel; }

	bool CanLearn(ERootSkill Skill) const { return State.SkillPoints > 0 && GetRank(Skill) < MaxRank; }

	// 포인트 하나를 써서 한 단계 올림. 올리지 못하면 false 반환
	bool Learn(ERootSkill Skill);

	int32 GetSpentPoints() const;
	int32 GetResetCost() const { return ResetCost; }

	// 찍은 스킬이 있고 코인이 모자라지 않은지
	bool CanReset() const;

	// 코인을 내고 찍은 포인트를 모두 돌려받음. 레벨과 경험치는 그대로 둠
	void Reset();

	const FRootSkillState& GetState() const { return State; }
	void RestoreState(const FRootSkillState& SavedState);

	FRootSkillsChanged OnSkillsChanged;

protected:
	// 다음 레벨까지 필요한 경험치는 현재 레벨에 이 값을 곱한 것
	UPROPERTY(EditDefaultsOnly, Category = "Skill", meta = (ClampMin = "1"))
	int32 ExperiencePerLevel = 120;

	UPROPERTY(EditDefaultsOnly, Category = "Skill", meta = (ClampMin = "1"))
	int32 MaxRank = 5;

	// 초기화 한 번에 내는 코인. 찍은 포인트의 수와 상관없음
	UPROPERTY(EditDefaultsOnly, Category = "Skill", meta = (ClampMin = "0"))
	int32 ResetCost = 5000;

	// 한 번 찍을 때마다 늘어나는 효과
	UPROPERTY(EditDefaultsOnly, Category = "Skill")
	TMap<ERootSkill, float> BonusPerRank;

private:
	UPROPERTY(Transient)
	FRootSkillState State;
};
