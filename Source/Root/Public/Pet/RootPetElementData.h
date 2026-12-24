#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "Inventory/RootInventoryComponent.h"
#include "RootPetElementData.generated.h"

class URootWeatherData;
class USkeletalMesh;

UENUM(BlueprintType)
enum class ERootPetAbility : uint8
{
	None,
	// 가까운 플레이어의 가방에 든 고철을 녹여 주괴로 만듦
	Furnace,
	// 주변을 밝히고 자동화 시설에 전력을 공급
	Battery,
	// 가까운 광석을 레이저로 캠
	Laser
};

// 메카 펫 속성 하나의 고정 정보
UCLASS(BlueprintType)
class ROOT_API URootPetElementData : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Pet")
	FText DisplayName;

	// 이 속성으로 진화시키는 먹이
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Pet")
	TArray<TObjectPtr<URootItemData>> Foods;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Pet")
	FLinearColor BodyColor = FLinearColor::Gray;

	// 이 속성으로 진화한 모습. 비어 있으면 기본 모습에 BodyColor만 입힘
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Pet")
	TObjectPtr<USkeletalMesh> SkeletalMesh;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Ability")
	ERootPetAbility Ability = ERootPetAbility::None;

	// 능력을 한 번 쓰는 간격
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Ability", meta = (ClampMin = "0.2", Units = "s"))
	float WorkInterval = 2.0f;

	// 이 날씨에는 이동과 작업이 빨라짐 (화염 펫은 태양풍, 전기 펫은 뇌우)
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Ability")
	TObjectPtr<URootWeatherData> BoostWeather;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Ability", meta = (ClampMin = "1"))
	float BoostScale = 1.5f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Ability",
		meta = (EditCondition = "Ability == ERootPetAbility::Furnace", EditConditionHides))
	FRootItemStack SmeltInput;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Ability",
		meta = (EditCondition = "Ability == ERootPetAbility::Furnace", EditConditionHides))
	FRootItemStack SmeltOutput;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Ability",
		meta = (ClampMin = "0", EditCondition = "Ability == ERootPetAbility::Laser", EditConditionHides))
	float LaserDamage = 20.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Ability",
		meta = (ClampMin = "0", EditCondition = "Ability == ERootPetAbility::Battery", EditConditionHides))
	float PowerOutput = 2.0f;

	// BoostWeather일 때 작업 간격마다 가까운 적에게 주는 피해
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Ability",
		meta = (ClampMin = "0", EditCondition = "Ability == ERootPetAbility::Battery", EditConditionHides))
	float OverchargeDamage = 15.0f;
};
