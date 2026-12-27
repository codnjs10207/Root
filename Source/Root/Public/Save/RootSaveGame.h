#pragma once

#include "CoreMinimal.h"
#include "Collection/RootCollectionComponent.h"
#include "Combat/RootArmoryComponent.h"
#include "Farming/RootFarmTile.h"
#include "GameFramework/SaveGame.h"
#include "Inventory/RootInventoryComponent.h"
#include "Pet/RootPet.h"
#include "Player/RootAppearanceComponent.h"
#include "Leisure/RootLeisureComponent.h"
#include "Mail/RootMailComponent.h"
#include "Memory/RootMemoryComponent.h"
#include "Quest/RootCommissionComponent.h"
#include "Quest/RootErrandComponent.h"
#include "Quest/RootQuestComponent.h"
#include "Resident/RootAffinityComponent.h"
#include "Skill/RootSkillComponent.h"
#include "Weather/RootForecast.h"
#include "RootSaveGame.generated.h"

class URootBuildableData;
class URootItemData;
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

	UPROPERTY()
	int32 Stage = INDEX_NONE;

	UPROPERTY()
	TArray<FRootFarmTileState> Tiles;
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
	// 비어 있으면 처음 이름
	UPROPERTY()
	FString FarmName;

	// 세계 표준시. 세이브가 하나뿐이던 때의 저장은 0
	UPROPERTY()
	FDateTime SavedAt = FDateTime(0);

	UPROPERTY()
	double PlaySeconds = 0.0;

	UPROPERTY()
	int32 CurrentDay = 1;

	// 시각이 없던 때의 저장은 아침 6시로 불러옴
	UPROPERTY()
	float MinuteOfDay = 360.0f;

	UPROPERTY()
	int32 WorldSeed = 0;

	UPROPERTY()
	int32 RareBoughtDay = 0;

	UPROPERTY()
	TObjectPtr<URootWeatherData> CurrentWeather;

	UPROPERTY()
	FRootForecast Today;

	UPROPERTY()
	FRootForecast Tomorrow;

	UPROPERTY()
	bool bSettled = false;

	UPROPERTY()
	TObjectPtr<URootWeatherData> SettledRegion;

	UPROPERTY()
	TArray<FRootItemStack> InventorySlots;

	UPROPERTY()
	int32 Coins = 0;

	// 사 두고 아직 놓지 않은 가구
	UPROPERTY()
	TMap<TObjectPtr<URootBuildableData>, int32> OwnedFurniture;

	UPROPERTY()
	FRootArmoryState Armory;

	UPROPERTY()
	FRootAppearance Appearance;

	UPROPERTY()
	bool bSeenCompanionNotice = false;

	// 무기가 아이템이 되기 전의 저장에만 있는 강화 단계
	UPROPERTY()
	int32 WeaponTier = 0;

	UPROPERTY()
	int32 ToolTier = 0;

	UPROPERTY()
	FRootQuestState Quests;

	UPROPERTY()
	FRootCommissionState Commissions;

	UPROPERTY()
	FRootMailState Mail;

	UPROPERTY()
	FRootAffinityState Affinity;

	UPROPERTY()
	FRootErrandState Errands;

	// 첫걸음 안내의 단계. 안내가 생기기 전의 저장은 INDEX_NONE
	UPROPERTY()
	int32 GuideStep = INDEX_NONE;

	UPROPERTY()
	FRootMemoryState Memories;

	UPROPERTY()
	FRootSkillState Skills;

	UPROPERTY()
	FRootLeisureState Leisure;

	UPROPERTY()
	FRootCollectionState Collection;

	UPROPERTY()
	TArray<FName> RestoredPowerIds;

	// 박물관에 전시한 유물
	UPROPERTY()
	TArray<TObjectPtr<URootItemData>> Exhibits;

	UPROPERTY()
	int32 SkyshipStage = 0;

	UPROPERTY()
	bool bSkyshipGolden = false;

	UPROPERTY()
	int32 LastCargoDay = 0;

	// 유성우가 내린 날과 그날 캔 운석의 번호, 떨어진 자리
	UPROPERTY()
	int32 MeteorDay = 0;

	UPROPERTY()
	TArray<int32> MinedMeteors;

	UPROPERTY()
	TArray<FVector> MeteorSpots;

	// 맵에 놓인 RootFarmGrid의 액터 이름별 상태
	UPROPERTY()
	TMap<FName, FRootFarmGridSave> FarmGrids;

	// 맵에 놓인 펫의 액터 이름별 상태
	UPROPERTY()
	TMap<FName, FRootPetState> Pets;

	// 알에서 태어난 펫
	UPROPERTY()
	TArray<FRootPetState> HatchedPets;

	UPROPERTY()
	int32 CabinStage = 0;

	// 거울을 옮겼을 때만 참. 자리는 집 안의 가운데에서 잼
	UPROPERTY()
	bool bMirrorMoved = false;

	UPROPERTY()
	FTransform MirrorPlacement;

	// 집 안에 바른 벽지와 바닥. 처음 모습이면 비어 있음
	UPROPERTY()
	TObjectPtr<URootBuildableData> Wallpaper;

	UPROPERTY()
	TObjectPtr<URootBuildableData> Flooring;

	UPROPERTY()
	TArray<FRootBuildingSave> Buildings;

	UPROPERTY()
	TArray<FRootDropSave> Drops;

	// 건드린 줍기 아이템과 보급 상자의 액터 이름과 남은 개수. 0이면 사라진 것
	UPROPERTY()
	TMap<FName, int32> RemainingCounts;

	// 던전의 보물 상자가 놓인 자리. 상자가 없는 스포너는 들어 있지 않음
	UPROPERTY()
	TMap<FName, FVector> ChestLocations;

	// 재배치한 액터의 이름별 새 자리. 맵에 처음부터 놓여 있던 것만 해당
	UPROPERTY()
	TMap<FName, FTransform> MovedActors;
};
