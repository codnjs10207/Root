#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Engine/TimerHandle.h"
#include "Quest/RootQuestData.h"
#include "RootGuideComponent.generated.h"

class ARootGameState;
class ARootPlayerController;

// 첫걸음 안내의 큰 단계. 이 순서로 한 번씩 익힘
enum class ERootGuideChapter : uint8
{
	Farm,
	Plaza,
	Dungeon
};

struct FRootGuideStep
{
	ERootGuideChapter Chapter;

	// 이 행동을 한 번 하면 끝남
	ERootQuestGoal Goal;

	// 누를 키. FRootKeys::Describe로 지금의 키를 넣어서 보여 줌
	FText Key;
	FText Text;

	// 가야 할 곳의 이름. 지도에 표시된 이름이 있으면 그것을 대신 보여 줌
	FText PlaceName;

	// 행동 대신 농장으로 돌아오면 끝남
	bool bReturn = false;
};

DECLARE_MULTICAST_DELEGATE(FRootGuideChanged);

// 처음 하는 사람이 농사, 광장, 던전을 차례로 익히게 함. 화면에는 URootGuideWidget이 보여 줌
UCLASS(ClassGroup = (Root))
class ROOT_API URootGuideComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	URootGuideComponent();

	static FText GetChapterName(ERootGuideChapter Chapter);

	// 플레이어가 움직일 수 있게 되면 한 번 호출
	void Begin(ARootPlayerController& NewPlayer);

	// 남은 안내를 모두 건너뜀
	void Skip();

	bool IsFinished() const;

	// 끝났거나 다른 단계면 false
	bool IsInChapter(ERootGuideChapter Chapter) const;

	// 화면에 보여 줄 단계. 해야 할 곳을 벗어났으면 그곳으로 가는 단계. 끝났으면 nullptr
	const FRootGuideStep* GetShownStep() const;

	// 이 단계가 속한 장에서 몇 번째인지(1부터)와 그 장의 단계 수
	void GetStepNumber(const FRootGuideStep& Step, int32& OutNumber, int32& OutCount) const;

	// 가야 할 곳. 정해진 곳이 없거나 아직 찾지 못했으면 nullptr
	const AActor* GetTarget() const { return Target.Get(); }
	FText GetTargetName() const;

	// 하늘선이 없는 사람을 관제소가 광장에 데려다주는 동안 true
	bool IsFerryWaiting() const;

	// 안내가 생기기 전의 저장이면 INDEX_NONE이고, 이미 익힌 것으로 봄
	int32 GetStepIndex() const { return StepIndex; }
	void RestoreStepIndex(int32 SavedIndex);

	// 단계가 바뀔 때마다 호출
	FRootGuideChanged OnGuideChanged;

protected:
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	const ARootGameState& GetGameState() const;
	const APawn* GetPawn() const;

	void Update();
	bool IsStepDone(int32 Index) const;

	// 다음 장이 시작되거나 모두 끝났을 때 안내 창을 띄움
	void Announce();
	const AActor* FindTarget() const;

	bool IsAtPlaza(const AActor& Actor) const;
	bool IsInDungeon(const AActor& Actor) const;

	UPROPERTY(Transient)
	int32 StepIndex = 0;

	TWeakObjectPtr<ARootPlayerController> Player;
	TWeakObjectPtr<const AActor> Target;
	TOptional<FVector> StartLocation;
	FTimerHandle UpdateTimer;
	bool bAnnouncing = false;
};
