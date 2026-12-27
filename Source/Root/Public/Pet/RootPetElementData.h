#pragma once

#include "CoreMinimal.h"
#include "Core/RootDataAsset.h"
#include "Inventory/RootInventoryComponent.h"
#include "RootPetElementData.generated.h"

class URootWeatherData;
class UAnimSequenceBase;
class USkeletalMesh;
class UTexture2D;

UENUM(BlueprintType)
enum class ERootPetAbility : uint8
{
	None,
	// 가까운 플레이어의 가방에 든 고철을 녹여 주괴로 만듦
	Furnace,
	// 주변을 밝히고 자동화 시설에 전력을 공급
	Battery,
	// 가까운 광석을 레이저로 캠
	Laser,
	// 따라다니는 동안 광석에서 광물이 더 나올 때가 있음
	Prospector,
	// 주변의 마른 밭에 물을 줌
	Waterer,
	// ShieldWeather인 날 주변 작물을 지키고, 따라다니는 동안 달궈진 바닥에서 플레이어를 지킴
	Cooler,
	// 가까운 보물 상자와 알이 있는 쪽을 가리킴
	Compass,
	// 따라다니는 동안 하루에 한 번 작은 물건을 물어다 줌
	Gifter
};

// 메카 펫 속성 하나의 고정 정보
UCLASS(BlueprintType)
class ROOT_API URootPetElementData : public URootDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Pet")
	FText DisplayName;

	// 알에서 깨어난 펫의 이름. 비워 두면 '{속성} 로봇'
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Pet")
	FText HatchedName;

	// 돌보기 메뉴에 보여 줄 능력 설명
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Pet")
	FText AbilityText;

	// 이 속성으로 진화시키는 먹이
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Pet")
	TArray<TObjectPtr<URootItemData>> Foods;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Pet")
	FLinearColor BodyColor = FLinearColor::Gray;

	// 함께 다닐 때 화면 왼쪽 위에 보이는 얼굴. 비워 두면 속성이 없는 펫의 그림
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Pet")
	TObjectPtr<UTexture2D> Icon;

	// 이 속성으로 진화한 모습. 비어 있으면 기본 모습에 BodyColor만 입힘
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Pet")
	TObjectPtr<USkeletalMesh> SkeletalMesh;

	// 뼈대가 다른 펫의 동작. 비워 두면 블루프린트에 지정한 기본 펫의 동작을 씀
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Animation")
	TObjectPtr<UAnimSequenceBase> IdleAnimation;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Animation")
	TObjectPtr<UAnimSequenceBase> RunAnimation;

	// 능력을 쓸 때 한 번 재생
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Animation")
	TObjectPtr<UAnimSequenceBase> WorkAnimation;

	// RunAnimation이 제 빠르기로 보이는 이동 속도
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Animation", meta = (ClampMin = "1", Units = "cm/s"))
	float RunAnimationSpeed = 300.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Ability")
	ERootPetAbility Ability = ERootPetAbility::None;

	// 먹이를 줘도 다른 속성으로 바뀌지 않음. 하나뿐인 펫을 잃지 않게 함
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Pet")
	bool bKeepsElement = false;

	// 광석 하나를 캘 때 광물이 하나 더 나올 확률
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Ability",
		meta = (ClampMin = "0", ClampMax = "1", EditCondition = "Ability == ERootPetAbility::Prospector", EditConditionHides))
	float ExtraOreChance = 0.2f;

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

	// 주변 작물의 성장 정지를 막아 주는 날씨 (태양풍)
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Ability",
		meta = (EditCondition = "Ability == ERootPetAbility::Cooler", EditConditionHides))
	TObjectPtr<URootWeatherData> ShieldWeather;

	// 처음 태어나면 기록되는 숨은 이야기의 이름. 비워 두면 없음
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Element")
	FName Secret;

	// 물어다 주는 물건. 이 중에서 하나를 고름
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Ability",
		meta = (EditCondition = "Ability == ERootPetAbility::Gifter", EditConditionHides))
	TArray<FRootItemStack> Gifts;

	// 보물 상자와 알을 알아채는 거리
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Ability",
		meta = (ClampMin = "0", Units = "cm", EditCondition = "Ability == ERootPetAbility::Compass", EditConditionHides))
	float CompassRange = 6000.0f;
};
