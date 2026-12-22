#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "Inventory/RootInventoryComponent.h"
#include "Templates/SubclassOf.h"
#include "RootBuildableData.generated.h"

class ARootBuilding;

// 건축 메뉴에 나오는 건물 하나의 고정 정보
UCLASS(BlueprintType)
class ROOT_API URootBuildableData : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Building")
	FText DisplayName;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Building")
	TSubclassOf<ARootBuilding> BuildingClass;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Building")
	TArray<FRootItemStack> Cost;

	// 가방에 있어야 지을 수 있는 도면. 지어도 사라지지 않음. 비워 두면 처음부터 지을 수 있음
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Building")
	TObjectPtr<URootItemData> RequiredBlueprint;

	// 차지하는 칸 수. X가 건물의 앞뒤 방향
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Building")
	FIntPoint SizeInTiles = FIntPoint(1, 1);
};
