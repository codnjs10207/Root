#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "RootChestData.generated.h"

class URootBuildableData;
class URootItemData;
class UStaticMesh;

// 상자에서 나올 수 있는 물건 하나
USTRUCT(BlueprintType)
struct FRootChestLoot
{
	GENERATED_BODY()

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Chest")
	TObjectPtr<URootItemData> Item;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Chest", meta = (ClampMin = "1"))
	int32 MinCount = 1;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Chest", meta = (ClampMin = "1"))
	int32 MaxCount = 1;

	// 같은 등급의 다른 물건과 비교한 나올 확률의 비율
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Chest", meta = (ClampMin = "0"))
	float Weight = 1.0f;
};

// 여는 순간 정해지는 등급 하나 (동, 은, 금)
USTRUCT(BlueprintType)
struct FRootChestGrade
{
	GENERATED_BODY()

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Chest")
	FText DisplayName;

	// 다른 등급과 비교한 확률의 비율
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Chest", meta = (ClampMin = "0"))
	float Weight = 1.0f;

	// 상자에서 뿜어져 나오는 빛의 색
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Chest")
	FLinearColor LightColor = FLinearColor::White;

	// 뚜껑 아래로 보이는 내용물의 모습
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Chest")
	TObjectPtr<UStaticMesh> LootMesh;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Chest", meta = (ClampMin = "0"))
	int32 MinCoins = 0;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Chest", meta = (ClampMin = "0"))
	int32 MaxCoins = 0;

	// 서로 다른 물건이 나오는 종류의 수
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Chest", meta = (ClampMin = "1"))
	int32 KindCount = 3;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Chest")
	TArray<FRootChestLoot> Loot;
};

// 보물 상자의 등급별 확률과 내용물
UCLASS(BlueprintType)
class ROOT_API URootChestData : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	// Weight에 따라 하나를 뽑음. 등급이 없으면 INDEX_NONE
	int32 PickGrade() const;

	// 상자를 여는 데 하나 쓰는 열쇠
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Chest")
	TObjectPtr<URootItemData> Key;

	// 가방에서 꺼내 바닥에 놓을 때 만드는 건물
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Chest")
	TObjectPtr<URootBuildableData> Buildable;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Chest")
	TArray<FRootChestGrade> Grades;
};
