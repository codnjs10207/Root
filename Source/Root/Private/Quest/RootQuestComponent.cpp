#include "Quest/RootQuestComponent.h"

#include "Core/RootGameState.h"
#include "Core/RootPlayerState.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "Inventory/RootInventoryComponent.h"
#include "Inventory/RootItemData.h"
#include "Inventory/RootItemPickup.h"
#include "Player/RootPlayerController.h"
#include "Skill/RootSkillComponent.h"
#include "UI/RootBannerWidget.h"

#define LOCTEXT_NAMESPACE "RootQuest"

URootQuestComponent::URootQuestComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void URootQuestComponent::Report(const UObject* Source, ERootQuestGoal Goal, UPrimaryDataAsset* Target, int32 Count, FName Place)
{
	const UWorld* World = Source ? Source->GetWorld() : nullptr;
	if (const ARootGameState* RootGameState = World ? World->GetGameState<ARootGameState>() : nullptr)
	{
		RootGameState->GetQuests()->AddRecord(Goal, Target, Count, Place);
	}
}

bool URootQuestComponent::FindSecret(const UObject* Source, FName Secret)
{
	const UWorld* World = Source ? Source->GetWorld() : nullptr;
	const ARootGameState* RootGameState = World ? World->GetGameState<ARootGameState>() : nullptr;
	if (Secret.IsNone() || !RootGameState || RootGameState->GetQuests()->HasRecord(ERootQuestGoal::SeeSecret, Secret))
	{
		return false;
	}

	Report(Source, ERootQuestGoal::SeeSecret, nullptr, 1, Secret);
	return true;
}

const ARootGameState* URootQuestComponent::GetGameState() const
{
	return CastChecked<ARootGameState>(GetOwner());
}

void URootQuestComponent::Start()
{
	CastChecked<ARootGameState>(GetOwner())->OnPowerRestored.AddUniqueDynamic(this, &URootQuestComponent::HandlePowerRestored);

	bStarted = true;
	UpdateQuests();
}

void URootQuestComponent::AddRecord(ERootQuestGoal Goal, UPrimaryDataAsset* Target, int32 Count, FName Place)
{
	FRootQuestRecord* Record = State.Records.FindByPredicate([Goal, Target, Place](const FRootQuestRecord& Candidate)
	{
		return Candidate.Goal == Goal && Candidate.Target.Get() == Target && Candidate.Place == Place;
	});
	if (!Record)
	{
		Record = &State.Records.AddDefaulted_GetRef();
		Record->Goal = Goal;
		Record->Target = Target;
		Record->Place = Place;
	}

	Record->Count += Count;
	UpdateQuests();
}

bool URootQuestComponent::HasRecord(ERootQuestGoal Goal) const
{
	return State.Records.ContainsByPredicate([Goal](const FRootQuestRecord& Record) { return Record.Goal == Goal; });
}

bool URootQuestComponent::HasRecord(ERootQuestGoal Goal, FName Place) const
{
	return State.Records.ContainsByPredicate(
		[Goal, Place](const FRootQuestRecord& Record) { return Record.Goal == Goal && Record.Place == Place; });
}

const URootQuestData* URootQuestComponent::GetCurrentQuest() const
{
	for (const TObjectPtr<URootQuestData>& Quest : Quests)
	{
		if (Quest && !State.CompletedQuests.Contains(Quest))
		{
			return Quest;
		}
	}

	return nullptr;
}

bool URootQuestComponent::HasNewQuest() const
{
	const URootQuestData* Quest = GetCurrentQuest();
	return Quest && Quest != State.SeenQuest;
}

void URootQuestComponent::MarkSeen()
{
	if (HasNewQuest())
	{
		State.SeenQuest = Quests[Quests.IndexOfByKey(GetCurrentQuest())];
		OnQuestChanged.Broadcast();
	}
}

int32 URootQuestComponent::GetProgress(const FRootQuestObjective& Objective) const
{
	if (Objective.Goal == ERootQuestGoal::RestorePower)
	{
		return GetGameState()->IsPowerRestored(Objective.PowerId) ? Objective.Count : 0;
	}

	if (Objective.bDistinct)
	{
		return FMath::Min(CountKinds(Objective.Goal), Objective.Count);
	}

	// 퀘스트를 받기 전에 한 행동도 셈. 이미 한 일을 다시 시키지 않기 위함
	return FMath::Min(GetCount(Objective.Goal, Objective.Target), Objective.Count);
}

int32 URootQuestComponent::GetCount(ERootQuestGoal Goal, const UPrimaryDataAsset* Target) const
{
	int32 Total = 0;
	for (const FRootQuestRecord& Record : State.Records)
	{
		if (Record.Goal == Goal && (!Target || Record.Target == Target))
		{
			Total += Record.Count;
		}
	}
	return Total;
}

int32 URootQuestComponent::CountKinds(ERootQuestGoal Goal) const
{
	// 대상마다 기록이 하나씩 있음
	return State.Records.FilterByPredicate([Goal](const FRootQuestRecord& Record) { return Record.Goal == Goal; }).Num();
}

bool URootQuestComponent::IsComplete(const URootQuestData& Quest) const
{
	for (const FRootQuestObjective& Objective : Quest.Objectives)
	{
		if (GetProgress(Objective) < Objective.Count)
		{
			return false;
		}
	}

	return true;
}

FText URootQuestComponent::DescribeObjectives(const URootQuestData& Quest) const
{
	TArray<FText> Lines;
	for (const FRootQuestObjective& Objective : Quest.Objectives)
	{
		Lines.Add(FText::Format(LOCTEXT("Objective", "- {0} {1}/{2}"), Objective.Text,
			FText::AsNumber(GetProgress(Objective)), FText::AsNumber(Objective.Count)));
	}

	return FText::Join(INVTEXT("\n"), Lines);
}

FText URootQuestComponent::GetTrackerText() const
{
	const URootQuestData* Quest = GetCurrentQuest();
	return Quest ? FText::Format(INVTEXT("{0}\n{1}"), Quest->Title, DescribeObjectives(*Quest)) : FText::GetEmpty();
}

void URootQuestComponent::UpdateQuests()
{
	if (!bStarted)
	{
		return;
	}

	// 다음 퀘스트의 조건을 이미 채웠을 수 있으므로 이어서 확인
	for (const URootQuestData* Quest = GetCurrentQuest(); Quest && IsComplete(*Quest); Quest = GetCurrentQuest())
	{
		const int32 QuestIndex = Quests.IndexOfByKey(Quest);
		State.CompletedQuests.Add(Quests[QuestIndex]);
		GiveReward(*Quest);
	}

	OnQuestChanged.Broadcast();
}

void URootQuestComponent::GiveReward(const URootQuestData& Quest) const
{
	TArray<FText> Rewards;
	if (Quest.RewardCoins > 0)
	{
		Rewards.Add(FText::Format(LOCTEXT("RewardCoins", "+{0} 코인"), FText::AsNumber(Quest.RewardCoins)));
	}
	if (Quest.RewardExperience > 0)
	{
		Rewards.Add(FText::Format(LOCTEXT("RewardExperience", "+{0} 경험치"), FText::AsNumber(Quest.RewardExperience)));
	}
	if (!Quest.RewardItems.IsEmpty())
	{
		Rewards.Add(URootInventoryComponent::DescribeItems(Quest.RewardItems));
	}
	const FText RewardText = FText::Join(INVTEXT("    "), Rewards);

	for (const APlayerState* PlayerState : GetGameState()->PlayerArray)
	{
		const APawn* PlayerPawn = PlayerState ? PlayerState->GetPawn() : nullptr;
		ARootPlayerState* RootPlayerState = PlayerPawn ? PlayerPawn->GetPlayerState<ARootPlayerState>() : nullptr;
		if (!RootPlayerState)
		{
			continue;
		}

		// 보상으로 레벨이 오르면 퀘스트 다음에 보이도록 먼저 줄을 세움
		ARootPlayerController::ShowBannerTo(PlayerPawn, ERootBanner::Quest, Quest.Title, RewardText);
		RootPlayerState->AddCoins(Quest.RewardCoins);
		RootPlayerState->GetSkills()->AddExperience(Quest.RewardExperience);
		for (FRootItemStack Stack : Quest.RewardItems)
		{
			// 가방에 못 넣은 보상은 발밑에 떨어뜨림
			Stack.Count -= RootPlayerState->GetInventory()->AddItem(Stack.Item, Stack.Count);
			if (!Stack.IsEmpty())
			{
				ARootItemPickup::SpawnDrop(PlayerPawn, Stack);
			}
		}
	}
}

void URootQuestComponent::HandlePowerRestored(FName PowerId)
{
	UpdateQuests();
}

#undef LOCTEXT_NAMESPACE
