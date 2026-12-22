#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Quest/RootQuestData.h"
#include "RootQuestComponent.generated.h"

class ARootGameState;
class URootMenuWidget;

// 지금까지 한 행동 하나의 누적 횟수
USTRUCT()
struct FRootQuestRecord
{
	GENERATED_BODY()

	UPROPERTY()
	ERootQuestGoal Goal = ERootQuestGoal::Harvest;

	UPROPERTY()
	TObjectPtr<UPrimaryDataAsset> Target;

	UPROPERTY()
	int32 Count = 0;
};

// 퀘스트 진행 상황. 그대로 저장됨
USTRUCT()
struct FRootQuestState
{
	GENERATED_BODY()

	UPROPERTY()
	TArray<FRootQuestRecord> Records;

	UPROPERTY()
	TArray<TObjectPtr<URootQuestData>> CompletedQuests;
};

DECLARE_MULTICAST_DELEGATE(FRootQuestChanged);

// 퀘스트를 순서대로 진행. 모든 플레이어가 함께 진행하도록 GameState에 붙음
UCLASS(ClassGroup = (Root))
class ROOT_API URootQuestComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	URootQuestComponent();

	// 플레이어가 한 행동을 알림. Source는 월드를 찾는 데만 사용
	static void Report(const UObject* Source, ERootQuestGoal Goal, UPrimaryDataAsset* Target = nullptr, int32 Count = 1);

	void SetQuests(const TArray<TObjectPtr<URootQuestData>>& NewQuests) { Quests = NewQuests; }

	// 저장을 불러온 뒤 한 번 호출
	void Start();

	// 모두 끝냈으면 nullptr
	const URootQuestData* GetCurrentQuest() const;

	// HUD에 띄울 제목과 할 일. 진행 중인 퀘스트가 없으면 빈 문장
	FText GetTrackerText() const;

	void BuildMenu(URootMenuWidget& Menu) const;

	const FRootQuestState& GetState() const { return State; }
	void RestoreState(const FRootQuestState& SavedState) { State = SavedState; }

	FRootQuestChanged OnQuestChanged;

private:
	const ARootGameState* GetGameState() const;

	void AddRecord(ERootQuestGoal Goal, UPrimaryDataAsset* Target, int32 Count);

	// Objective.Count를 넘지 않는 진행도
	int32 GetProgress(const FRootQuestObjective& Objective) const;
	bool IsComplete(const URootQuestData& Quest) const;
	FText DescribeObjectives(const URootQuestData& Quest) const;

	// 조건을 채운 퀘스트를 끝내고 화면을 새로 고침
	void UpdateQuests();
	void GiveReward(const URootQuestData& Quest) const;

	UFUNCTION()
	void HandlePowerRestored(FName PowerId);

	UPROPERTY(Transient)
	TArray<TObjectPtr<URootQuestData>> Quests;

	UPROPERTY(Transient)
	FRootQuestState State;

	bool bStarted = false;
};
