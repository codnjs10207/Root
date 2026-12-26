#pragma once

#include "Components/ActorComponent.h"
#include "CoreMinimal.h"
#include "Quest/RootErrandData.h"
#include "RootErrandComponent.generated.h"

class ARootGameState;

// 광장 퀘스트 하나의 진행. 그대로 저장됨
USTRUCT()
struct FRootErrandProgress
{
	GENERATED_BODY()

	UPROPERTY()
	TObjectPtr<URootErrandData> Errand;

	UPROPERTY()
	bool bAccepted = false;

	UPROPERTY()
	bool bCompleted = false;

	// 거절한 날. 그날은 다시 부탁하지 않음
	UPROPERTY()
	int32 DeclinedDay = 0;
};

USTRUCT()
struct FRootErrandState
{
	GENERATED_BODY()

	// 받았거나 거절한 적이 있는 퀘스트. 받은 순서
	UPROPERTY()
	TArray<FRootErrandProgress> Errands;
};

DECLARE_MULTICAST_DELEGATE(FOnRootErrandsChanged);

// 광장의 주민들이 주는 퀘스트. 행동을 센 값은 URootQuestComponent의 기록을 함께 씀. GameState에 붙음
UCLASS(ClassGroup = (Root))
class ROOT_API URootErrandComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	URootErrandComponent();

	void SetErrands(const TArray<TObjectPtr<URootErrandData>>& NewErrands);

	// 저장을 불러온 뒤 한 번 호출
	void Start();

	// 받아서 아직 끝내지 않은 퀘스트인지 확인
	bool IsActive(const URootErrandData* Errand) const;
	bool IsCompleted(const URootErrandData* Errand) const;

	// 할 일을 모두 마쳤는지. 퀘스트를 준 주민에게 돌아가면 끝남
	bool IsReady(const URootErrandData& Errand) const;

	TArray<const URootErrandData*> GetActiveErrands() const;
	TArray<const URootErrandData*> GetCompletedErrands() const;

	// 새로 부탁할 것이 있는 주민
	TArray<const URootResidentData*> GetWaitingGivers() const;

	// 할 일과, 마친 뒤에는 누구에게 돌아갈지
	FText Describe(const URootErrandData& Errand) const;

	// 말을 건 주민이 퀘스트에 대해 할 말. 없으면 빈 배열
	TArray<FRootTalkLine> Talk(const URootResidentData& Resident);

	// 방금 부탁한 퀘스트를 수락하거나 거절하고, 주민이 하는 말을 반환
	TArray<FRootTalkLine> Answer(const URootResidentData& Resident, bool bAccepted);

	const FRootErrandState& GetState() const { return State; }
	void RestoreState(const FRootErrandState& SavedState);

	FOnRootErrandsChanged OnErrandsChanged;

private:
	const ARootGameState& GetGameState() const;
	const FRootErrandProgress* FindProgress(const URootErrandData* Errand) const;
	FRootErrandProgress& FindOrAddProgress(URootErrandData& Errand);
	bool CanOffer(const URootErrandData& Errand) const;
	URootErrandData* FindOffer(const URootResidentData& Resident) const;
	void Complete(URootErrandData& Errand);

	// 저절로 시작하고 끝나는 퀘스트를 확인. 보상이 기록을 바꿔 다시 불려도 한 번씩만 처리됨
	void Update();

	UPROPERTY(Transient)
	TArray<TObjectPtr<URootErrandData>> Errands;

	UPROPERTY(Transient)
	FRootErrandState State;
};
