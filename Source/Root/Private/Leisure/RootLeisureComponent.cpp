#include "Leisure/RootLeisureComponent.h"

#include "Core/RootGameState.h"
#include "Core/RootPlayerState.h"
#include "Engine/World.h"
#include "Skill/RootSkillComponent.h"

#define LOCTEXT_NAMESPACE "RootLeisureComponent"

namespace
{
	constexpr float RootTeaMoveSpeed = 0.12f;
	constexpr float RootTeaBattery = 0.2f;
	constexpr float RootTeaAttack = 0.15f;
	constexpr float RootTeaRelic = 2.0f;

	// 비밀 차는 무엇이 나올지 모르는 대신 효과가 더 큼
	constexpr float RootSecretTeaScale = 1.5f;
}

URootLeisureComponent::URootLeisureComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

int32 URootLeisureComponent::GetToday() const
{
	const ARootGameState* RootGameState = GetWorld() ? GetWorld()->GetGameState<ARootGameState>() : nullptr;
	return RootGameState ? RootGameState->GetCurrentDay() : 0;
}

bool URootLeisureComponent::IsDoneToday(FName ActivityId) const
{
	const int32* Day = State.DoneDays.Find(ActivityId);
	return Day && *Day == GetToday();
}

void URootLeisureComponent::MarkDone(FName ActivityId)
{
	State.DoneDays.Add(ActivityId, GetToday());
}

bool URootLeisureComponent::HasDrunkToday() const
{
	return State.Tea != ERootTea::None && State.TeaDay == GetToday();
}

void URootLeisureComponent::DrinkTea(ERootTea Tea)
{
	State.Tea = Tea;
	State.TeaDay = GetToday();
	NotifyChanged();
}

ERootTea URootLeisureComponent::GetEffect() const
{
	if (!HasDrunkToday() || State.Tea != ERootTea::Secret)
	{
		return HasDrunkToday() ? State.Tea : ERootTea::None;
	}

	// 같은 날을 다시 불러와도 효과가 바뀌지 않음
	const ARootGameState* RootGameState = GetWorld()->GetGameState<ARootGameState>();
	FRandomStream Random(HashCombine(GetTypeHash(RootGameState->GetWorldSeed()), GetTypeHash(State.TeaDay)));
	return static_cast<ERootTea>(Random.RandRange(static_cast<int32>(ERootTea::Gear), static_cast<int32>(ERootTea::Star)));
}

float URootLeisureComponent::GetEffectScale() const
{
	return State.Tea == ERootTea::Secret ? RootSecretTeaScale : 1.0f;
}

float URootLeisureComponent::GetTeaBonus(ERootSkill Skill) const
{
	const ERootTea Effect = GetEffect();
	if (Skill == ERootSkill::MoveSpeed && Effect == ERootTea::Gear)
	{
		return RootTeaMoveSpeed * GetEffectScale();
	}
	if (Skill == ERootSkill::BatteryEfficiency && Effect == ERootTea::Cloud)
	{
		return RootTeaBattery * GetEffectScale();
	}
	if (Skill == ERootSkill::AttackPower && Effect == ERootTea::Coal)
	{
		return RootTeaAttack * GetEffectScale();
	}
	return 0.0f;
}

float URootLeisureComponent::GetRelicChanceScale() const
{
	return GetEffect() == ERootTea::Star ? 1.0f + RootTeaRelic * GetEffectScale() : 1.0f;
}

FText URootLeisureComponent::DescribeTea() const
{
	switch (GetEffect())
	{
	case ERootTea::Gear:
		return FText::Format(LOCTEXT("GearEffect", "오늘 하루 이동 속도 +{0}"), FText::AsPercent(GetTeaBonus(ERootSkill::MoveSpeed)));
	case ERootTea::Cloud:
		return FText::Format(LOCTEXT("CloudEffect", "오늘 하루 배터리가 {0} 덜 닳음"),
			FText::AsPercent(GetTeaBonus(ERootSkill::BatteryEfficiency)));
	case ERootTea::Coal:
		return FText::Format(LOCTEXT("CoalEffect", "오늘 하루 공격력 +{0}"), FText::AsPercent(GetTeaBonus(ERootSkill::AttackPower)));
	case ERootTea::Star:
		return FText::Format(LOCTEXT("StarEffect", "오늘 하루 광석에서 유물이 나올 확률 {0}배"), FText::AsNumber(GetRelicChanceScale()));
	default:
		return FText::GetEmpty();
	}
}

void URootLeisureComponent::RestoreState(const FRootLeisureState& SavedState)
{
	State = SavedState;
	NotifyChanged();
}

void URootLeisureComponent::NotifyChanged() const
{
	// 이동 속도처럼 미리 계산해 둔 값을 다시 계산하게 함
	if (const ARootPlayerState* RootPlayerState = Cast<ARootPlayerState>(GetOwner()))
	{
		RootPlayerState->GetSkills()->OnSkillsChanged.Broadcast();
	}
}

#undef LOCTEXT_NAMESPACE
