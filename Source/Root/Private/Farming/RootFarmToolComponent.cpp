#include "Farming/RootFarmToolComponent.h"

#include "Core/RootPlayerState.h"
#include "GameFramework/Pawn.h"
#include "Quest/RootQuestComponent.h"

URootFarmToolComponent::URootFarmToolComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

ARootPlayerState* URootFarmToolComponent::GetRootPlayerState() const
{
	return CastChecked<APawn>(GetOwner())->GetPlayerState<ARootPlayerState>();
}

int32 URootFarmToolComponent::GetWorkRange() const
{
	// 0단계가 기본 도구이므로 배열의 인덱스는 하나 작음
	const ARootPlayerState* RootPlayerState = GetRootPlayerState();
	const int32 TierIndex = RootPlayerState ? RootPlayerState->GetToolTier() - 1 : INDEX_NONE;
	return Tiers.IsValidIndex(TierIndex) ? Tiers[TierIndex].WorkRange : 0;
}

const FRootFarmToolTier* URootFarmToolComponent::GetNextTier() const
{
	const ARootPlayerState* RootPlayerState = GetRootPlayerState();
	const int32 TierIndex = RootPlayerState ? RootPlayerState->GetToolTier() : INDEX_NONE;
	return Tiers.IsValidIndex(TierIndex) ? &Tiers[TierIndex] : nullptr;
}

void URootFarmToolComponent::Upgrade()
{
	const FRootFarmToolTier* NextTier = GetNextTier();
	if (NextTier && GetRootPlayerState()->GetInventory()->RemoveItems(NextTier->Cost))
	{
		GetRootPlayerState()->SetToolTier(GetRootPlayerState()->GetToolTier() + 1);
		URootQuestComponent::Report(this, ERootQuestGoal::Upgrade);
	}
}
