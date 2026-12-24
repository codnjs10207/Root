#pragma once

#include "CoreMinimal.h"
#include "Farming/RootFarmTile.h"
#include "GameFramework/SaveGame.h"
#include "Inventory/RootInventoryComponent.h"
#include "Pet/RootPet.h"
#include "Quest/RootQuestComponent.h"
#include "Skill/RootSkillComponent.h"
#include "RootSaveGame.generated.h"

class URootBuildableData;
class URootWeatherData;

USTRUCT()
struct FRootFarmGridSave
{
	GENERATED_BODY()

	UPROPERTY()
	int32 Columns = 0;

	UPROPERTY()
	int32 Rows = 0;

	UPROPERTY()
	TArray<FRootFarmTileState> Tiles;
};

// 플레이어가 지은 건물 하나
USTRUCT()
struct FRootBuildingSave
{
	GENERATED_BODY()

	UPROPERTY()
	TObjectPtr<URootBuildableData> Data;

	UPROPERTY()
	FTransform Transform;

	UPROPERTY()
	TArray<FRootItemStack> StoredItems;
};

// 줍지 않고 바닥에 남아 있는 아이템
USTRUCT()
struct FRootDropSave
{
	GENERATED_BODY()

	UPROPERTY()
	FRootItemStack Stack;

	UPROPERTY()
	FVector Location = FVector::ZeroVector;
};

// 저장 파일 하나의 내용
UCLASS()
class ROOT_API URootSaveGame : public USaveGame
{
	GENERATED_BODY()

public:
	UPROPERTY()
	int32 CurrentDay = 1;

	UPROPERTY()
	TObjectPtr<URootWeatherData> CurrentWeather;

	UPROPERTY()
	TArray<FRootItemStack> InventorySlots;

	UPROPERTY()
	int32 Coins = 0;

	UPROPERTY()
	int32 WeaponTier = 0;

	UPROPERTY()
	int32 ToolTier = 0;

	UPROPERTY()
	FRootQuestState Quests;

	UPROPERTY()
	FRootSkillState Skills;

	UPROPERTY()
	TArray<FName> RestoredPowerIds;

	// 맵에 놓인 RootFarmGrid의 액터 이름별 상태
	UPROPERTY()
	TMap<FName, FRootFarmGridSave> FarmGrids;

	// 맵에 놓인 펫의 액터 이름별 상태
	UPROPERTY()
	TMap<FName, FRootPetState> Pets;

	UPROPERTY()
	TArray<FRootBuildingSave> Buildings;

	UPROPERTY()
	TArray<FRootDropSave> Drops;

	// 건드린 줍기 아이템과 보급 상자의 액터 이름과 남은 개수. 0이면 사라진 것
	UPROPERTY()
	TMap<FName, int32> RemainingCounts;

	// 재배치한 액터의 이름별 새 자리. 맵에 처음부터 놓여 있던 것만 해당
	UPROPERTY()
	TMap<FName, FTransform> MovedActors;
};
