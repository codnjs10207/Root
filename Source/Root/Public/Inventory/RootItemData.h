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
	Tool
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

	// 한 칸에 쌓을 수 있는 최대 개수
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Item", meta = (ClampMin = "1"))
	int32 MaxStack = 99;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Item")
	TObjectPtr<UTexture2D> Icon;

	// 바닥에 떨어져 있을 때의 모습. 비어 있으면 임시 큐브로 표시
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Item")
	TObjectPtr<UStaticMesh> WorldMesh;
};
