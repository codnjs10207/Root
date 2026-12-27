#include "Quest/RootCommissionComponent.h"

#include "Achievement/RootAchievements.h"
#include "Core/RootPlayerState.h"
#include "Inventory/RootInventoryComponent.h"
#include "Inventory/RootItemData.h"
#include "Quest/RootQuestComponent.h"

namespace
{
	// 보상을 5코인 단위로 맞춤
	constexpr float RootRewardStep = 5.0f;
}

URootCommissionComponent::URootCommissionComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void URootCommissionComponent::HandleNewDay(int32 Day)
{
	if (Day % DayInterval != 0 || State.Commissions.Num() >= MaxCommissions)
	{
		return;
	}

	FRootCommission Commission;
	if (MakeCommission(Commission))
	{
		State.Commissions.Add(Commission);
		State.bReceivedAny = true;
	}
}

const TArray<FRootCommission>& URootCommissionComponent::GetBoardOffers(int32 Day)
{
	if (State.BoardDay != Day)
	{
		State.BoardDay = Day;
		State.BoardOffers.Reset();
		FRootCommission Offer;
		while (State.BoardOffers.Num() < BoardOfferCount && MakeCommission(Offer))
		{
			State.BoardOffers.Add(Offer);
		}
	}
	return State.BoardOffers;
}

bool URootCommissionComponent::AcceptOffer(int32 Index)
{
	if (!State.BoardOffers.IsValidIndex(Index) || !CanAcceptOffer())
	{
		return false;
	}

	State.Commissions.Add(State.BoardOffers[Index]);
	State.BoardOffers.RemoveAt(Index);
	State.bReceivedAny = true;
	return true;
}

bool URootCommissionComponent::MakeCommission(FRootCommission& OutCommission) const
{
	TArray<const FRootCommissionGoods*> Candidates;
	for (const FRootCommissionGoods& Candidate : Goods)
	{
		const auto IsSameItem = [&Candidate](const FRootCommission& Commission) { return Commission.Item == Candidate.Item; };
		if (Candidate.Item && !State.Commissions.ContainsByPredicate(IsSameItem) && !State.BoardOffers.ContainsByPredicate(IsSameItem))
		{
			Candidates.Add(&Candidate);
		}
	}
	if (Candidates.IsEmpty())
	{
		return false;
	}

	const FRootCommissionGoods& Picked = *Candidates[FMath::RandRange(0, Candidates.Num() - 1)];
	OutCommission.Item = Picked.Item;
	OutCommission.Count = FMath::RandRange(Picked.MinCount, FMath::Max(Picked.MinCount, Picked.MaxCount));
	OutCommission.RewardCoins = FMath::RoundToInt32(
		Picked.Item->SellPrice * OutCommission.Count * RewardScale / RootRewardStep) * FMath::RoundToInt32(RootRewardStep);
	return true;
}

void URootCommissionComponent::RestoreState(const FRootCommissionState& SavedState)
{
	State = SavedState;

	// 저장한 뒤 에셋을 지운 의뢰는 끝낼 수 없으므로 버림
	const auto HasNoItem = [](const FRootCommission& Commission) { return !Commission.Item; };
	State.Commissions.RemoveAll(HasNoItem);
	State.BoardOffers.RemoveAll(HasNoItem);
}

bool URootCommissionComponent::CanDeliver(const ARootPlayerState& Player, const FRootCommission& Commission)
{
	return Player.GetInventory()->GetItemCount(Commission.Item) >= Commission.Count;
}

bool URootCommissionComponent::Deliver(ARootPlayerState& Player, int32 Index)
{
	if (!State.Commissions.IsValidIndex(Index) || !Player.GetInventory()->RemoveItem(State.Commissions[Index].Item, State.Commissions[Index].Count))
	{
		return false;
	}

	Player.AddCoins(State.Commissions[Index].RewardCoins);
	State.Commissions.RemoveAt(Index);
	URootQuestComponent::Report(this, ERootQuestGoal::DeliverCommission);
	URootAchievements::Report(*this, RootDeed::Commission);
	return true;
}
