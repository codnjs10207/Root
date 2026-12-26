#pragma once

#include "CoreMinimal.h"
#include "Quest/RootQuestData.h"
#include "Resident/RootResidentData.h"
#include "RootErrandData.generated.h"

class URootBuildableData;

// 퀘스트를 하는 동안 다른 주민에게 말을 걸면 나오는 말 (예: 편지를 전해 받은 주민의 대답)
USTRUCT(BlueprintType)
struct FRootErrandVisit
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Quest")
	TObjectPtr<URootResidentData> Resident;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Quest")
	TArray<FRootTalkLine> Lines;
};

// 광장 퀘스트 하나. 메인 퀘스트와 달리 여러 개를 함께 진행함. BP_RootGameMode의 Errands에 등록
UCLASS(BlueprintType)
class ROOT_API URootErrandData : public URootQuestData
{
	GENERATED_BODY()

public:
	// 퀘스트를 주고, 마친 뒤 찾아가는 주민. 비워 두면 광장에 처음 온 날 저절로 시작되고 조건을 채우면 바로 끝남
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Quest")
	TObjectPtr<URootResidentData> Giver;

	// 먼저 끝내야 하는 퀘스트
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Quest")
	TObjectPtr<URootErrandData> RequiredErrand;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Talk")
	TArray<FRootTalkLine> AskLines;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Talk")
	FRootTalkLine AcceptLine;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Talk")
	FRootTalkLine DeclineLine;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Talk")
	TArray<FRootTalkLine> ThanksLines;

	// 찾아가야 하는 주민과 그 주민의 말. 할 일의 종류는 VisitResident
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Talk")
	TArray<FRootErrandVisit> Visits;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Reward")
	TArray<TObjectPtr<URootBuildableData>> RewardFurniture;
};
