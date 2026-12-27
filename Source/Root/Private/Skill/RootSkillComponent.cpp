#include "Skill/RootSkillComponent.h"

#include "Core/RootKeys.h"
#include "Core/RootPlayerState.h"
#include "Leisure/RootLeisureComponent.h"
#include "Player/RootPlayerController.h"
#include "UI/RootBannerWidget.h"
#include "UI/RootMenuWidget.h"

#define LOCTEXT_NAMESPACE "RootSkillComponent"

namespace
{
	FText GetSkillName(ERootSkill Skill)
	{
		switch (Skill)
		{
		case ERootSkill::HarvestYield:
			return LOCTEXT("HarvestYield", "[농사] 수확량");
		case ERootSkill::RareChance:
			return LOCTEXT("RareChance", "[농사] 희귀 작물 확률");
		case ERootSkill::AttackPower:
			return LOCTEXT("AttackPower", "[전투] 공격력");
		case ERootSkill::Defense:
			return LOCTEXT("Defense", "[전투] 방어력");
		case ERootSkill::MoveSpeed:
			return LOCTEXT("MoveSpeed", "[탐험] 이동 속도");
		case ERootSkill::BatteryEfficiency:
			return LOCTEXT("BatteryEfficiency", "[탐험] 배터리 효율");
		}

		return FText::GetEmpty();
	}
}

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

float URootSkillComponent::GetRankBonus(ERootSkill Skill) const
{
	return GetRank(Skill) * BonusPerRank.FindRef(Skill);
}

float URootSkillComponent::GetBonus(ERootSkill Skill) const
{
	const ARootPlayerState* RootPlayerState = Cast<ARootPlayerState>(GetOwner());
	const float TeaBonus = RootPlayerState ? RootPlayerState->GetLeisure()->GetTeaBonus(Skill) : 0.0f;
	return GetRankBonus(Skill) + TeaBonus;
}

void URootSkillComponent::BuildMenu(URootMenuWidget& Menu)
{
	Menu.AddText(FText::Format(LOCTEXT("Header", "레벨 {0} (경험치 {1}/{2}), 스킬 포인트 {3}"),
		FText::AsNumber(State.Level), FText::AsNumber(State.Experience), FText::AsNumber(GetRequiredExperience()),
		FText::AsNumber(State.SkillPoints)));

	for (const ERootSkill Skill : {ERootSkill::HarvestYield, ERootSkill::RareChance, ERootSkill::AttackPower,
		ERootSkill::Defense, ERootSkill::MoveSpeed, ERootSkill::BatteryEfficiency})
	{
		const int32 Rank = GetRank(Skill);
		Menu.AddEntry(GetSkillName(Skill),
			FText::Format(LOCTEXT("Rank", "{0}/{1} (+{2})"), FText::AsNumber(Rank), FText::AsNumber(MaxRank),
				FText::AsPercent(GetRankBonus(Skill))),
			State.SkillPoints > 0 && Rank < MaxRank,
			[WeakThis = TWeakObjectPtr<URootSkillComponent>(this), Skill]()
			{
				if (WeakThis.IsValid())
				{
					WeakThis->Learn(Skill);
				}
			});
	}
}

void URootSkillComponent::Learn(ERootSkill Skill)
{
	if (State.SkillPoints <= 0 || GetRank(Skill) >= MaxRank)
	{
		return;
	}

	--State.SkillPoints;
	++State.Ranks.FindOrAdd(Skill);
	OnSkillsChanged.Broadcast();
}

void URootSkillComponent::RestoreState(const FRootSkillState& SavedState)
{
	State = SavedState;
	OnSkillsChanged.Broadcast();
}

#undef LOCTEXT_NAMESPACE
