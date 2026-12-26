#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "RootItemData.generated.h"

class URootBuildableData;
class URootChestData;
class URootCropData;
class URootMineralBreakData;
class URootPetElementData;
class URootWeaponData;
class UStaticMesh;
class UTexture2D;

UENUM(BlueprintType)
enum class ERootItemType : uint8
{
	Seed,
	Crop,
	Material,
	Tool,
	Consumable,

	// 던전에서 캔 닫힌 보물 상자
	Chest,
	Key,

	// 부화기에 넣는 펫의 알
	Egg,

	// 퀵슬롯에 등록해 쓰는 무기
	Weapon,

	// 광석에서 가끔 나와 박물관에 전시하는 유물
	Relic
};

// 유물이 얼마나 드문지
UENUM(BlueprintType)
enum class ERootRelicRank : uint8
{
	Common,
	Uncommon,
	Rare
};

// 아이템 종류 하나의 고정 정보. 에디터에서 종류마다 데이터 에셋(DA_)으로 생성
UCLASS(BlueprintType)
class ROOT_API URootItemData : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Item")
	FText DisplayName;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Item", meta = (MultiLine = "true"))
	FText Description;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Item")
	ERootItemType ItemType = ERootItemType::Material;

	// 심으면 자라는 작물. 비어 있으면 심을 수 없음
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Item",
		meta = (EditCondition = "ItemType == ERootItemType::Seed", EditConditionHides))
	TObjectPtr<URootCropData> CropToPlant;

	// 이 상자의 등급별 확률과 내용물
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Item",
		meta = (EditCondition = "ItemType == ERootItemType::Chest", EditConditionHides))
	TObjectPtr<URootChestData> ChestData;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Item",
		meta = (EditCondition = "ItemType == ERootItemType::Weapon", EditConditionHides))
	TObjectPtr<URootWeaponData> WeaponData;

	// 이 알에서 태어나는 펫의 속성. 비어 있으면 무속성
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Item",
		meta = (EditCondition = "ItemType == ERootItemType::Egg", EditConditionHides))
	TObjectPtr<URootPetElementData> HatchElement;

	// 부화기에서 깨어나기까지 걸리는 날
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Item",
		meta = (ClampMin = "1", EditCondition = "ItemType == ERootItemType::Egg", EditConditionHides))
	int32 HatchDays = 2;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Item",
		meta = (EditCondition = "ItemType == ERootItemType::Relic", EditConditionHides))
	ERootRelicRank RelicRank = ERootRelicRank::Common;

	// 박물관에 처음 전시할 때 받는 코인
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Item",
		meta = (ClampMin = "0", EditCondition = "ItemType == ERootItemType::Relic", EditConditionHides))
	int32 ExhibitReward = 0;

	// 처음 전시할 때 함께 받아 집에 놓을 수 있는 모형
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Item",
		meta = (EditCondition = "ItemType == ERootItemType::Relic", EditConditionHides))
	TObjectPtr<URootBuildableData> ExhibitReplica;

	// 쓰면 회복하는 내구도 (예: 나노 수리 키트)
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Item",
		meta = (ClampMin = "0", EditCondition = "ItemType == ERootItemType::Consumable", EditConditionHides))
	float HealAmount = 0.0f;

	// 쓰면 충전되는 배터리. 1이면 완전 충전 (예: 비상용 배터리 팩)
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Item",
		meta = (ClampMin = "0", ClampMax = "1", EditCondition = "ItemType == ERootItemType::Consumable", EditConditionHides))
	float BatteryCharge = 0.0f;

	// 사는 즉시 늘어나는 가방 칸 수 (예: 인벤토리 확장 팩). 가방에는 들어가지 않음
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Item",
		meta = (ClampMin = "0", EditCondition = "ItemType == ERootItemType::Consumable", EditConditionHides))
	int32 ExtraSlots = 0;

	// 체크하면 펫을 DyeColor로 칠하는 도료
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Item",
		meta = (EditCondition = "ItemType == ERootItemType::Consumable", EditConditionHides))
	bool bIsDye = false;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Item",
		meta = (EditCondition = "ItemType == ERootItemType::Consumable && bIsDye", EditConditionHides))
	FLinearColor DyeColor = FLinearColor::White;

	// 한 칸에 쌓을 수 있는 최대 개수
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Item", meta = (ClampMin = "1"))
	int32 MaxStack = 99;

	// 상인에게 한 개를 살 때의 코인. 0이면 살 수 없음
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Price", meta = (ClampMin = "0"))
	int32 BuyPrice = 0;

	// 상인에게 한 개를 팔 때의 코인. 0이면 팔 수 없음
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Price", meta = (ClampMin = "0"))
	int32 SellPrice = 0;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Item")
	TObjectPtr<UTexture2D> Icon;

	// 바닥에 떨어져 있을 때의 모습. 비어 있으면 부품 상자로 표시
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Item")
	TObjectPtr<UStaticMesh> WorldMesh;

	// 이 아이템을 떨어뜨리는 광석의 모습. 원점이 바닥에서 50cm 위인 메시를 사용
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Item")
	TObjectPtr<UStaticMesh> MineralMesh;

	// 그 광석이 금이 가고 부서지는 모습. 비워 두면 다 캘 때까지 그대로임
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Item")
	TObjectPtr<URootMineralBreakData> MineralBreak;
};
