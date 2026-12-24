#pragma once

#include "CoreMinimal.h"
#include "Building/RootBuilding.h"
#include "TimerManager.h"
#include "RootLightningRod.generated.h"

class UMaterialInterface;
class UPointLightComponent;
class URootWeatherData;

// 뇌우인 날 번개를 한 번 맞아 희귀 자원(고압 배터리)을 떨어뜨리는 피뢰침
UCLASS()
class ROOT_API ARootLightningRod : public ARootBuilding
{
	GENERATED_BODY()

public:
	ARootLightningRod();

protected:
	virtual void BeginPlay() override;

	// 번개를 맞는 순간에만 보이는 번개 줄기와 불빛
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Lightning")
	TObjectPtr<UStaticMeshComponent> Bolt;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Lightning")
	TObjectPtr<UPointLightComponent> Flash;

	UPROPERTY(EditDefaultsOnly, Category = "Lightning")
	TObjectPtr<UMaterialInterface> BoltMaterial;

	UPROPERTY(EditDefaultsOnly, Category = "Lightning")
	TObjectPtr<URootWeatherData> StormWeather;

	UPROPERTY(EditDefaultsOnly, Category = "Lightning")
	FRootItemStack Reward;

	// 아침부터 번개를 맞기까지의 최소, 최대 시간
	UPROPERTY(EditDefaultsOnly, Category = "Lightning", meta = (ClampMin = "0.1", Units = "s"))
	float MinStrikeDelay = 30.0f;

	UPROPERTY(EditDefaultsOnly, Category = "Lightning", meta = (ClampMin = "0.1", Units = "s"))
	float MaxStrikeDelay = 180.0f;

private:
	void Strike();
	void SetBoltVisible(bool bVisible);
	void HideBolt();

	UFUNCTION()
	void HandleWeatherChanged(URootWeatherData* NewWeather);

	FTimerHandle StrikeTimerHandle;
	FTimerHandle BoltTimerHandle;
};
