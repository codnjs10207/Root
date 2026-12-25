#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "RootSkillComponent.generated.h"

class URootMenuWidget;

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

	void BuildMenu(URootMenuWidget& Menu);

	const FRootSkillState& GetState() const { return State; }
	void RestoreState(const FRootSkillState& SavedState);

	FRootSkillsChanged OnSkillsChanged;

protected:
	// 다음 레벨까지 필요한 경험치는 현재 레벨에 이 값을 곱한 것
	UPROPERTY(EditDefaultsOnly, Category = "Skill", meta = (ClampMin = "1"))
	int32 ExperiencePerLevel = 50;

	UPROPERTY(EditDefaultsOnly, Category = "Skill", meta = (ClampMin = "1"))
	int32 MaxRank = 5;

	// 한 번 찍을 때마다 늘어나는 효과
	UPROPERTY(EditDefaultsOnly, Category = "Skill")
	TMap<ERootSkill, float> BonusPerRank;

private:
	int32 GetRank(ERootSkill Skill) const { return State.Ranks.FindRef(Skill); }
	float GetRankBonus(ERootSkill Skill) const;
	int32 GetRequiredExperience() const { return State.Level * ExperiencePerLevel; }
	void Learn(ERootSkill Skill);

	UPROPERTY(Transient)
	FRootSkillState State;
};
