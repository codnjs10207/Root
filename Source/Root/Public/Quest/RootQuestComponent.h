#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Quest/RootQuestData.h"
#include "RootQuestComponent.generated.h"

class ARootGameState;

// 지금까지 한 행동 하나의 누적 횟수
USTRUCT()
struct FRootQuestRecord
{
	GENERATED_BODY()

	UPROPERTY()
	ERootQuestGoal Goal = ERootQuestGoal::Harvest;

	UPROPERTY()
	TObjectPtr<UPrimaryDataAsset> Target;

	// 데이터 에셋이 없는 장소를 구분하는 이름 (예: 광장의 건물)
	UPROPERTY()
	FName Place;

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

	// 일지나 통신기에서 마지막으로 확인한 퀘스트
	UPROPERTY()
	TObjectPtr<URootQuestData> SeenQuest;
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
	static void Report(const UObject* Source, ERootQuestGoal Goal, UPrimaryDataAsset* Target = nullptr, int32 Count = 1,
		FName Place = NAME_None);

	// 숨은 이야기를 처음 보았으면 기록하고 true 반환. Secret은 RootSecret의 이름
	static bool FindSecret(const UObject* Source, FName Secret);

	void SetQuests(const TArray<TObjectPtr<URootQuestData>>& NewQuests) { Quests = NewQuests; }

	// 저장을 불러온 뒤 한 번 호출
	void Start();

	// 이 행동을 한 번이라도 했는지 확인
	bool HasRecord(ERootQuestGoal Goal) const;
	bool HasRecord(ERootQuestGoal Goal, FName Place) const;

	// 지금까지 이 행동을 한 횟수. Target을 비우면 종류를 가리지 않음
	int32 GetCount(ERootQuestGoal Goal, const UPrimaryDataAsset* Target = nullptr) const;

	// 서로 다른 대상이나 장소의 수 (예: 거둔 작물의 종류)
	int32 CountKinds(ERootQuestGoal Goal) const;

	const TArray<TObjectPtr<URootQuestData>>& GetQuests() const { return Quests; }
	bool IsCompleted(const URootQuestData* Quest) const { return State.CompletedQuests.Contains(Quest); }

	// 새로 받고 아직 확인하지 않은 퀘스트가 있는지 확인
	bool HasNewQuest() const;
	void MarkSeen();

	// 모두 끝냈으면 nullptr
	const URootQuestData* GetCurrentQuest() const;

	FText DescribeObjectives(const URootQuestData& Quest) const;

	// Objective.Count를 넘지 않는 진행도
	int32 GetProgress(const FRootQuestObjective& Objective) const;

	bool IsComplete(const URootQuestData& Quest) const;

	// 모든 플레이어에게 보상을 주고 끝났다고 알림
	void GiveReward(const URootQuestData& Quest) const;

	// HUD에 띄울 제목과 할 일. 진행 중인 퀘스트가 없으면 빈 문장
	FText GetTrackerText() const;

	const FRootQuestState& GetState() const { return State; }
	void RestoreState(const FRootQuestState& SavedState) { State = SavedState; }

	FRootQuestChanged OnQuestChanged;

private:
	const ARootGameState* GetGameState() const;

	void AddRecord(ERootQuestGoal Goal, UPrimaryDataAsset* Target, int32 Count, FName Place);

	// 조건을 채운 퀘스트를 끝내고 화면을 새로 고침
	void UpdateQuests();

	UFUNCTION()
	void HandlePowerRestored(FName PowerId);

	UPROPERTY(Transient)
	TArray<TObjectPtr<URootQuestData>> Quests;

	UPROPERTY(Transient)
	FRootQuestState State;

	bool bStarted = false;
};
