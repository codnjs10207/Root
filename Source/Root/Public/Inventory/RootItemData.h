#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "RootItemData.generated.h"

class URootCropData;
class UStaticMesh;
class UTexture2D;

UENUM(BlueprintType)
enum class ERootItemType : uint8
{
	Seed,
	Crop,
	Material,
	Tool,
	Consumable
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
};
