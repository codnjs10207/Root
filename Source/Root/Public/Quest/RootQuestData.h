#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "Inventory/RootInventoryComponent.h"
#include "RootQuestData.generated.h"

UENUM(BlueprintType)
enum class ERootQuestGoal : uint8
{
	OpenCrate,
	// Target: RootCropData
	Plant,
	Water,
	// Target: RootItemData
	Harvest,
	Sleep,
	UsePortal,
	// Target: RootItemData
	Mine,
	DefeatEnemy,
	// Target: RootPetElementData
	EvolvePet,
	// Target: RootBuildableData
	Build,
	// Target: RootItemData
	Craft,
	Sell,
	// 무기나 농사 도구 강화
	Upgrade,
	// PowerId의 동력 복구
	RestorePower,
	// Target: RootResidentData
	Talk,
	GiveGift,
	// 하늘선으로 농장이나 광장에 도착
	Sail
};

// 퀘스트를 끝내기 위해 해야 하는 일 하나
USTRUCT(BlueprintType)
struct FRootQuestObjective
{
	GENERATED_BODY()

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Quest")
	ERootQuestGoal Goal = ERootQuestGoal::Harvest;

	// 정해진 대상만 셀 때 지정. 비워 두면 종류를 가리지 않음
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Quest",
		meta = (EditCondition = "Goal != ERootQuestGoal::RestorePower", EditConditionHides))
	TObjectPtr<UPrimaryDataAsset> Target;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Quest",
		meta = (EditCondition = "Goal == ERootQuestGoal::RestorePower", EditConditionHides))
	FName PowerId;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Quest",
		meta = (ClampMin = "1", EditCondition = "Goal != ERootQuestGoal::RestorePower", EditConditionHides))
	int32 Count = 1;

	// 화면에 보여 줄 문장 (예: 태엽 뭉치 심기)
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Quest")
	FText Text;
};

// 퀘스트 하나의 고정 정보. BP_RootGameMode의 MainQuests에 순서대로 등록
UCLASS(BlueprintType)
class ROOT_API URootQuestData : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Quest")
	FText Title;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Quest", meta = (MultiLine = "true"))
	FText Description;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Quest")
	TArray<FRootQuestObjective> Objectives;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Reward", meta = (ClampMin = "0"))
	int32 RewardCoins = 0;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Reward", meta = (ClampMin = "0"))
	int32 RewardExperience = 0;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Reward")
	TArray<FRootItemStack> RewardItems;
};
