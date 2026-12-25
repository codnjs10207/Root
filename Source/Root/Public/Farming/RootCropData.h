#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "RootCropData.generated.h"

class UStaticMesh;
class URootItemData;

// 작물 종류 하나의 고정 정보. 씨앗 아이템의 CropToPlant에 연결
UCLASS(BlueprintType)
class ROOT_API URootCropData : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Crop")
	FText DisplayName;

	// 다 자라기까지 물을 준 날의 수
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Crop", meta = (ClampMin = "1"))
	int32 GrowthDays = 2;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Crop")
	TObjectPtr<URootItemData> HarvestItem;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Crop", meta = (ClampMin = "1"))
	int32 HarvestCount = 1;

	// 수확할 때 낮은 확률로 하나 더 얻는 희귀 아이템. 비워 두면 나오지 않음
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Crop")
	TObjectPtr<URootItemData> RareHarvestItem;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Crop", meta = (ClampMin = "0", ClampMax = "1"))
	float RareHarvestChance = 0.03f;

	// 희귀 변이의 모습. 지정하면 다 자라는 날 변이가 정해지고, 거둘 때 희귀 아이템을 반드시 얻음
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Crop")
	TObjectPtr<UStaticMesh> MutantMesh;

	// 플레이어가 직접 수확할 때 얻는 경험치
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Crop", meta = (ClampMin = "0"))
	int32 HarvestExperience = 10;

	// 심은 직후부터 다 자란 모습까지의 메시. 비어 있으면 임시 구체로 표시
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Crop")
	TArray<TObjectPtr<UStaticMesh>> StageMeshes;

	// 임시 구체의 색
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Crop")
	FLinearColor PlaceholderColor = FLinearColor::Green;
};
