#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Interaction/RootInteractable.h"
#include "Inventory/RootInventoryComponent.h"
#include "RootFarmTile.generated.h"

class UMaterialInstanceDynamic;
class UMaterialInterface;
class URootCropData;
class URootWeatherData;
class UStaticMesh;
class UStaticMeshComponent;
struct FRootWeatherCropEffect;

// 타일 하나의 저장용 상태
USTRUCT()
struct FRootFarmTileState
{
	GENERATED_BODY()

	UPROPERTY()
	TObjectPtr<URootCropData> Crop;

	UPROPERTY()
	int32 GrownDays = 0;

	// 심은 뒤로 거둔 횟수
	UPROPERTY()
	int32 HarvestedTimes = 0;

	UPROPERTY()
	bool bWatered = false;

	UPROPERTY()
	bool bProtected = false;

	UPROPERTY()
	bool bRusted = false;

	UPROPERTY()
	bool bMutant = false;
};

// 회로 기판 한 칸. E키로 심기, 물 주기, 수확을 상황에 맞게 실행
UCLASS()
class ROOT_API ARootFarmTile : public AActor, public IRootInteractable
{
	GENERATED_BODY()

public:
	static constexpr float TileSize = 100.0f;

	// 다 자란 작물이 차지하는 폭의 절반
	static constexpr float CropRadius = 35.0f;

	ARootFarmTile();

	virtual bool CanInteract(const APawn* Interactor) const override;
	virtual void Interact(APawn* Interactor) override;
	virtual FText GetInteractionText(const APawn* Interactor) const override;
	virtual void Tick(float DeltaSeconds) override;

	bool HasCrop() const { return Crop != nullptr; }
	bool IsMature() const;

	// 희귀 변이로 자랐을 때 함께 얻는 아이템. 변이가 아니면 nullptr
	URootItemData* GetMutantItem() const;

	// 자동화 시설이 사용. 물은 바로 준 것으로 치고, 젖는 모습만 SpreadDelay초 뒤에 번지기 시작함
	void WaterIfNeeded(float SpreadDelay = 0.0f);
	bool NeedsWater() const;
	void ProtectToday();

	// 오늘 날씨가 성장을 멈추는데 아직 막지 않았는지 확인
	bool NeedsProtection() const { return !IsMature() && IsGrowthStopped(); }

	// 거둔 아이템을 반환하고, 여러 번 거두는 작물이 아니면 타일을 비움. 다 자라지 않았으면 빈 묶음 반환
	FRootItemStack TakeHarvest();

	FRootFarmTileState GetState() const;
	void RestoreState(const FRootFarmTileState& State);

protected:
	virtual void BeginPlay() override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Farming")
	TObjectPtr<USceneComponent> SceneRoot;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Farming")
	TObjectPtr<UStaticMeshComponent> Ground;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Farming")
	TObjectPtr<UStaticMeshComponent> CropMesh;

	UPROPERTY(EditDefaultsOnly, Category = "Farming")
	FLinearColor DryColor = FLinearColor(0.25f, 0.12f, 0.05f);

	UPROPERTY(EditDefaultsOnly, Category = "Farming")
	FLinearColor WateredColor = FLinearColor(0.02f, 0.08f, 0.2f);

	// 녹슨 임시 작물의 색
	UPROPERTY(EditDefaultsOnly, Category = "Farming")
	FLinearColor RustColor = FLinearColor(0.35f, 0.1f, 0.02f);

	// 녹슨 작물 메시의 텍스처에 곱하는 색. 머티리얼에 Color 파라미터가 있어야 보임
	UPROPERTY(EditDefaultsOnly, Category = "Farming")
	FLinearColor RustTint = FLinearColor(0.8f, 0.3f, 0.12f);

private:
	enum class ETileAction : uint8
	{
		None,
		Plant,
		Water,
		Protect,
		Harvest
	};

	ETileAction GetAvailableAction(const APawn* Interactor) const;
	FRootItemStack GetHarvest() const;

	// 위에 건물이나 가구가 놓여 심을 수 없는지 확인. 타일이 딸린 온실은 빼고 봄
	bool IsCovered() const;

	// 오늘 날씨가 심은 작물에 주는 영향. 없으면 nullptr
	const FRootWeatherCropEffect* GetWeatherEffect() const;
	bool IsGrowthStopped() const;

	// 성장 정지나 녹을 막을 소모품. 막을 것이 없으면 nullptr
	const URootItemData* GetProtectionItem() const;

	// 농사 도구의 범위에 맞춰 한 칸이나 여러 칸에 일을 함
	void Work(ETileAction Action, APawn* Interactor);
	void PerformAction(ETileAction Action, APawn* Interactor);

	// 농사 도구를 강화했으면 같은 작업을 할 수 있는 주변 타일도 함께 작업
	void PerformActionAround(ETileAction Action, APawn* Interactor, int32 WorkRange);

	void Plant(APawn* Interactor);
	void Harvest(APawn* Interactor);
	void Protect(APawn* Interactor);

	// bSpread면 젖은 흙에서 바깥으로 회로의 불이 번짐. 아니면 바로 다 켜짐
	void SetWatered(bool bNewWatered, bool bSpread = false);
	void ApplyWaterSpread();
	void UpdateCropVisual();

	UFUNCTION()
	void HandleDayChanged(int32 NewDay);

	UFUNCTION()
	void HandleWeatherChanged(URootWeatherData* NewWeather);

	UPROPERTY(Transient)
	TObjectPtr<URootCropData> Crop;

	// 물을 준 채로 보낸 날의 수
	int32 GrownDays = 0;

	int32 HarvestedTimes = 0;

	bool bWatered = false;

	// 윤활유가 번진 정도. 0이면 마른 칸, 1이면 다 번진 칸
	float WaterSpread = 0.0f;

	// 오늘 날씨의 성장 정지를 소모품으로 막았는지 여부
	bool bProtected = false;

	bool bRusted = false;

	// 다 자라는 날 정해지는 희귀 변이
	bool bMutant = false;

	UPROPERTY(Transient)
	TObjectPtr<UStaticMesh> PlaceholderCropMesh;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInterface> PlaceholderMaterial;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> GroundMaterial;
};
