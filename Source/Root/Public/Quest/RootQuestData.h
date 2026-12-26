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
	Sail,
	// 광장 퀘스트에서 Target: RootResidentData인 주민을 찾아감
	VisitResident,
	// 광장의 건물 안으로 들어감
	EnterBuilding,
	// 광장의 가게에서 물건을 삼
	BuyAtShop,
	DeliverCommission,
	ExhibitRelic,
	// 아주 좋아하는 선물을 줌. Target: RootResidentData
	GiveLovedGift,
	LightLamp,
	FindPart,
	WatchConcert,
	// 숨은 이야기를 봄. 장소의 이름은 RootSecret에 있음
	SeeSecret,
	// 장소의 이름은 배경 음악의 이름
	HearMusic
};

// 숨은 이야기를 본 기록의 이름. 맵과 대사 데이터에서도 이 이름을 씀
namespace RootSecret
{
	// 안개 낀 밤에 만나는 첫 관리인
	inline const FName KeeperShadow(TEXT("KeeperShadow"));
	inline const FName StarMerchant(TEXT("StarMerchant"));
	inline const FName StarFlower(TEXT("StarFlower"));
	inline const FName Aurora(TEXT("Aurora"));
	inline const FName ClockworkCat(TEXT("ClockworkCat"));
}

// 퀘스트를 끝내기 위해 해야 하는 일 하나
USTRUCT(BlueprintType)
struct FRootQuestObjective
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Quest")
	ERootQuestGoal Goal = ERootQuestGoal::Harvest;

	// 정해진 대상만 셀 때 지정. 비워 두면 종류를 가리지 않음
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Quest",
		meta = (EditCondition = "Goal != ERootQuestGoal::RestorePower", EditConditionHides))
	TObjectPtr<UPrimaryDataAsset> Target;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Quest",
		meta = (EditCondition = "Goal == ERootQuestGoal::RestorePower", EditConditionHides))
	FName PowerId;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Quest",
		meta = (ClampMin = "1", EditCondition = "Goal != ERootQuestGoal::RestorePower", EditConditionHides))
	int32 Count = 1;

	// 서로 다른 대상이나 장소의 수를 셈 (예: 주민 13명과 인사하기)
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Quest",
		meta = (EditCondition = "Goal != ERootQuestGoal::RestorePower", EditConditionHides))
	bool bDistinct = false;

	// 화면에 보여 줄 문장 (예: 태엽 뭉치 심기)
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Quest")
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
