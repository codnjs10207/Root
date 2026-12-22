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

	// 심은 직후부터 다 자란 모습까지의 메시. 비어 있으면 임시 구체로 표시
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Crop")
	TArray<TObjectPtr<UStaticMesh>> StageMeshes;

	// 임시 구체의 색
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Crop")
	FLinearColor PlaceholderColor = FLinearColor::Green;
};
