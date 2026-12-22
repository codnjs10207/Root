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
#include "UI/RootMenuWidget.h"
#include "Weather/RootWeatherData.h"

#define LOCTEXT_NAMESPACE "RootQuest"

URootQuestComponent::URootQuestComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void URootQuestComponent::Report(const UObject* Source, ERootQuestGoal Goal, UPrimaryDataAsset* Target, int32 Count)
{
	const UWorld* World = Source ? Source->GetWorld() : nullptr;
	if (const ARootGameState* RootGameState = World ? World->GetGameState<ARootGameState>() : nullptr)
	{
		RootGameState->GetQuests()->AddRecord(Goal, Target, Count);
	}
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

void URootQuestComponent::AddRecord(ERootQuestGoal Goal, UPrimaryDataAsset* Target, int32 Count)
{
	FRootQuestRecord* Record = State.Records.FindByPredicate([Goal, Target](const FRootQuestRecord& Candidate)
	{
		return Candidate.Goal == Goal && Candidate.Target.Get() == Target;
	});
	if (!Record)
	{
		Record = &State.Records.AddDefaulted_GetRef();
		Record->Goal = Goal;
		Record->Target = Target;
	}

	Record->Count += Count;
	UpdateQuests();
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

int32 URootQuestComponent::GetProgress(const FRootQuestObjective& Objective) const
{
	if (Objective.Goal == ERootQuestGoal::RestorePower)
	{
		return GetGameState()->IsPowerRestored(Objective.PowerId) ? Objective.Count : 0;
	}

	// 퀘스트를 받기 전에 한 행동도 셈. 이미 한 일을 다시 시키지 않기 위함
	int32 Total = 0;
	for (const FRootQuestRecord& Record : State.Records)
	{
		if (Record.Goal == Objective.Goal && (!Objective.Target || Record.Target == Objective.Target))
		{
			Total += Record.Count;
		}
	}

	return FMath::Min(Total, Objective.Count);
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
	const FText Message = FText::Format(LOCTEXT("Completed", "퀘스트 완료: {0}"), Quest.Title);
	for (const APlayerState* PlayerState : GetGameState()->PlayerArray)
	{
		const APawn* PlayerPawn = PlayerState ? PlayerState->GetPawn() : nullptr;
		ARootPlayerState* RootPlayerState = PlayerPawn ? PlayerPawn->GetPlayerState<ARootPlayerState>() : nullptr;
		if (!RootPlayerState)
		{
			continue;
		}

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
		ARootPlayerController::ShowMessageTo(PlayerPawn, Message);
	}
}

void URootQuestComponent::BuildMenu(URootMenuWidget& Menu) const
{
	const URootWeatherData* Weather = GetGameState()->GetCurrentWeather();
	Menu.AddHeader(FText::Format(LOCTEXT("TodayHeader", "Day {0}, 오늘의 날씨: {1}"),
		FText::AsNumber(GetGameState()->GetCurrentDay()), Weather ? Weather->DisplayName : LOCTEXT("Clear", "맑음")));
	if (Weather && !Weather->Description.IsEmpty())
	{
		Menu.AddText(Weather->Description);
	}

	if (const URootQuestData* Quest = GetCurrentQuest())
	{
		Menu.AddHeader(FText::Format(LOCTEXT("CurrentHeader", "진행 중: {0}"), Quest->Title));
		Menu.AddText(Quest->Description);
		Menu.AddText(DescribeObjectives(*Quest));
	}
	else
	{
		Menu.AddHeader(LOCTEXT("NoQuest", "진행 중인 퀘스트가 없습니다"));
	}

	if (!State.CompletedQuests.IsEmpty())
	{
		Menu.AddHeader(LOCTEXT("CompletedHeader", "완료한 퀘스트"));
		for (const TObjectPtr<URootQuestData>& Quest : State.CompletedQuests)
		{
			// 저장한 뒤 에셋을 지웠으면 비어 있음
			if (Quest)
			{
				Menu.AddText(Quest->Title);
			}
		}
	}
}

void URootQuestComponent::HandlePowerRestored(FName PowerId)
{
	UpdateQuests();
}

#undef LOCTEXT_NAMESPACE
