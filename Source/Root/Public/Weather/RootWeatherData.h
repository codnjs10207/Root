#pragma once

#include "CoreMinimal.h"
#include "Core/RootDataAsset.h"
#include "Templates/SubclassOf.h"
#include "RootWeatherData.generated.h"

class AActor;
class URootCropData;
class URootItemData;
class UTexture2D;

// 날씨가 특정 작물 하나에 주는 영향
USTRUCT(BlueprintType)
struct FRootWeatherCropEffect
{
	GENERATED_BODY()

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weather")
	TObjectPtr<URootCropData> Crop;

	// 체크하면 이 날씨인 날에는 물을 줘도 자라지 않음
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weather")
	bool bStopsGrowth = false;

	// 작물에 쓰면 그날 하루 성장 정지와 녹을 막는 소모품 (예: 냉각수). 비워 두면 막을 수 없음
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weather")
	TObjectPtr<URootItemData> ProtectionItem;

	// 이 날씨에 수확하면 더 얻는 개수
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weather", meta = (ClampMin = "0"))
	int32 BonusHarvest = 0;

	// 하룻밤 사이에 녹슬 확률. 녹슬면 수확량이 절반이 됨. ProtectionItem(예: 방수 코팅제)이나 온실로 막음
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weather", meta = (ClampMin = "0", ClampMax = "1"))
	float RustChance = 0.0f;
};

// 날씨 종류 하나의 고정 정보. 맑은 날은 데이터 없이 nullptr로 표현
UCLASS(BlueprintType)
class ROOT_API URootWeatherData : public URootDataAsset
{
	GENERATED_BODY()

public:
	// 영향이 없는 작물이면 nullptr 반환
	const FRootWeatherCropEffect* FindCropEffect(const URootCropData* Crop) const;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weather")
	FText DisplayName;

	// 화면 왼쪽 위의 날씨 이름 앞에 붙는 그림. 비워 두면 맑은 날의 그림
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weather")
	TObjectPtr<UTexture2D> Icon;

	// 일지에 보여 줄 설명
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weather", meta = (MultiLine = "true"))
	FText Description;

	// 이 날씨를 만나는 땅의 이름. 통신기의 도착 지점에 표시 (예: 비구름 골짜기)
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Forecast")
	FText RegionName;

	// 전날 미리 준비할 것 (예: 녹 방지에 방수 코팅제 준비)
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Forecast")
	FText Advice;

	// 체크하면 아침에 모든 타일이 젖은 상태로 시작
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weather")
	bool bWatersCrops = false;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weather")
	TArray<FRootWeatherCropEffect> CropEffects;

	// 체크하면 이 날의 밤을 지난 작물은 물을 주지 않아도 한 단계 더 자람 (오로라)
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weather")
	bool bHastensGrowth = false;

	// 플레이어가 밟는 바닥의 마찰 비율. 작을수록 미끄러워 관성이 붙음
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Movement", meta = (ClampMin = "0.01", ClampMax = "1"))
	float GroundFrictionScale = 1.0f;

	// 난방기나 화염 펫 곁에 있지 않은 펫의 이동과 작업 속도 비율
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Movement", meta = (ClampMin = "0.1", ClampMax = "1"))
	float PetSpeedScale = 1.0f;

	// 바깥에 서 있는 플레이어를 미는 바람의 속도. 가림막 뒤나 실내에서는 밀리지 않음
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Movement", meta = (Units = "cm/s"))
	FVector WindVelocity = FVector::ZeroVector;

	// 아침에 농장 여기저기에 떨어져 있는 광석. 이 아이템의 MineralMesh로 보임 (유성우의 운석)
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weather")
	TObjectPtr<URootItemData> FallenOre;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weather", meta = (ClampMin = "0", ClampMax = "20"))
	int32 FallenOreCount = 0;

	// 광석에서 유물이 나올 확률에 곱하는 값
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Dungeon", meta = (ClampMin = "0"))
	float RelicChanceScale = 1.0f;

	// 체크하면 집에 건 창문에 김이 서림
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Sky")
	bool bFrostsWindows = false;

	// 맑은 날의 햇빛 세기에 곱하는 값
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Sky", meta = (ClampMin = "0"))
	float SunIntensityScale = 1.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Sky")
	FLinearColor SunColor = FLinearColor::White;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Sky", meta = (ClampMin = "0", ClampMax = "2"))
	float FogDensity = 0.02f;

	// 낮에 안개에 더하는 색. 검정이면 하늘빛만 받아 푸르게 보임. 밤에는 어두워짐
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Sky")
	FLinearColor FogColor = FLinearColor::Black;

	// 구름이 없어 밤에 별이 보이는 날씨
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Sky")
	bool bShowsStars = false;

	// 화면 전체에 곱하는 색
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Sky")
	FLinearColor ScreenTint = FLinearColor::White;

	// 비, 번개, 열풍 등 이 날씨 동안만 나타나는 액터. 비워 두면 생성하지 않음
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Sky")
	TSubclassOf<AActor> EffectActorClass;
};
