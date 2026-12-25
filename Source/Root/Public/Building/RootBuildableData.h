#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "Inventory/RootInventoryComponent.h"
#include "Templates/SubclassOf.h"
#include "RootBuildableData.generated.h"

class ARootBuilding;
class UStaticMesh;
class UTexture2D;

// 놓을 수 있는 곳
UENUM(BlueprintType)
enum class ERootPlacement : uint8
{
	Outdoor,
	Indoor,
	Anywhere
};

// 건축 메뉴에 나오는 건물이나 상점에서 사는 가구 하나의 고정 정보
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

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Building")
	ERootPlacement Placement = ERootPlacement::Outdoor;

	// 상점에서 사는 값. 0보다 크면 재료 대신 산 개수만큼 놓을 수 있고, 철거하면 다시 가진 것이 됨
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Furniture", meta = (ClampMin = "0"))
	int32 BuyPrice = 0;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Furniture", meta = (MultiLine = "true"))
	FText Description;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Furniture")
	TObjectPtr<UTexture2D> Icon;

	// BuildingClass가 RootFurniture일 때의 모습
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Furniture")
	TObjectPtr<UStaticMesh> Mesh;

	// 0보다 크면 이 색의 불을 켬 (예: 스탠드, 모닥불)
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Furniture", meta = (ClampMin = "0"))
	float LightIntensity = 0.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Furniture", meta = (EditCondition = "LightIntensity > 0"))
	FLinearColor LightColor = FLinearColor(1.0f, 0.62f, 0.25f);

	// 바닥에서 불까지의 높이
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Furniture", meta = (Units = "cm", EditCondition = "LightIntensity > 0"))
	float LightHeight = 100.0f;

	// 양탄자처럼 밟고 지나가는 것
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Furniture")
	bool bWalkable = false;

	// 풍차의 날개처럼 앞을 보고 도는 부분. 비워 두면 움직이지 않음
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Furniture")
	TObjectPtr<UStaticMesh> SpinMesh;

	// 도는 부분의 축이 있는 자리
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Furniture", meta = (Units = "cm"))
	FVector SpinLocation = FVector::ZeroVector;

	bool IsFurniture() const { return BuyPrice > 0; }
};
