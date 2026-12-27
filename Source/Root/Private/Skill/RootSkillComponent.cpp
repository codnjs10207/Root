#include "Skill/RootSkillComponent.h"

#include "Core/RootKeys.h"
#include "Core/RootPlayerState.h"
#include "Leisure/RootLeisureComponent.h"
#include "Player/RootPlayerController.h"
#include "UI/RootBannerWidget.h"

#define LOCTEXT_NAMESPACE "RootSkillComponent"

URootSkillComponent::URootSkillComponent()
{
	PrimaryComponentTick.bCanEverTick = false;

	BonusPerRank.Add(ERootSkill::HarvestYield, 0.2f);
	BonusPerRank.Add(ERootSkill::RareChance, 0.03f);
	BonusPerRank.Add(ERootSkill::AttackPower, 0.1f);
	BonusPerRank.Add(ERootSkill::Defense, 0.06f);
	BonusPerRank.Add(ERootSkill::MoveSpeed, 0.05f);
	BonusPerRank.Add(ERootSkill::BatteryEfficiency, 0.1f);
}

void URootSkillComponent::AddExperience(int32 Amount)
{
	State.Experience += Amount;

	bool bLeveledUp = false;
	while (State.Experience >= GetRequiredExperience())
	{
		State.Experience -= GetRequiredExperience();
		++State.Level;
		++State.SkillPoints;
		bLeveledUp = true;
	}

	if (bLeveledUp)
	{
		ARootPlayerController::ShowBannerTo(CastChecked<APlayerState>(GetOwner())->GetPawn(), ERootBanner::LevelUp,
			FText::Format(LOCTEXT("LevelUp", "레벨 {0}"), FText::AsNumber(State.Level)),
			FRootKeys::Describe(LOCTEXT("LevelUpDetail", "스킬 포인트를 얻었습니다. {Skill} 키로 스킬을 올리세요")));
	}
}

float URootSkillComponent::GetBonus(ERootSkill Skill) const
{
	const ARootPlayerState* RootPlayerState = Cast<ARootPlayerState>(GetOwner());
	const float TeaBonus = RootPlayerState ? RootPlayerState->GetLeisure()->GetTeaBonus(Skill) : 0.0f;
	return GetBonusAtRank(Skill, GetRank(Skill)) + TeaBonus;
}

bool URootSkillComponent::Learn(ERootSkill Skill)
{
	if (!CanLearn(Skill))
	{
		return false;
	}

	--State.SkillPoints;
	++State.Ranks.FindOrAdd(Skill);
	OnSkillsChanged.Broadcast();
	return true;
}

int32 URootSkillComponent::GetSpentPoints() const
{
	int32 SpentPoints = 0;
	for (const TPair<ERootSkill, int32>& Rank : State.Ranks)
	{
		SpentPoints += Rank.Value;
	}
	return SpentPoints;
}

bool URootSkillComponent::CanReset() const
{
	const ARootPlayerState* RootPlayerState = Cast<ARootPlayerState>(GetOwner());
	return RootPlayerState && GetSpentPoints() > 0 && RootPlayerState->GetCoins() >= GetResetCost();
}

void URootSkillComponent::Reset()
{
	ARootPlayerState* RootPlayerState = Cast<ARootPlayerState>(GetOwner());
	const int32 SpentPoints = GetSpentPoints();
	if (!RootPlayerState || SpentPoints <= 0 || !RootPlayerState->SpendCoins(GetResetCost()))
	{
		return;
	}

	State.SkillPoints += SpentPoints;
	State.Ranks.Reset();
	OnSkillsChanged.Broadcast();
}

void URootSkillComponent::RestoreState(const FRootSkillState& SavedState)
{
	State = SavedState;
	OnSkillsChanged.Broadcast();
}

#undef LOCTEXT_NAMESPACE
