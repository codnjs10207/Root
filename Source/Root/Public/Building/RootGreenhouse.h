#pragma once

#include "CoreMinimal.h"
#include "Building/RootBuilding.h"
#include "RootGreenhouse.generated.h"

class UMaterialInterface;
class URootWeatherData;

// 주변 작물이 날씨 때문에 성장을 멈추지 않게 막는 유리 온실
UCLASS()
class ROOT_API ARootGreenhouse : public ARootBuilding
{
	GENERATED_BODY()

public:
	ARootGreenhouse();

protected:
	virtual void BeginPlay() override;

	UPROPERTY(EditDefaultsOnly, Category = "Greenhouse")
	TObjectPtr<UMaterialInterface> GlassMaterial;

	UPROPERTY(EditDefaultsOnly, Category = "Greenhouse")
	FLinearColor GlassColor = FLinearColor(0.55f, 0.85f, 0.80f);

	UPROPERTY(EditDefaultsOnly, Category = "Greenhouse", meta = (ClampMin = "0", ClampMax = "1"))
	float GlassOpacity = 0.12f;

	UPROPERTY(EditDefaultsOnly, Category = "Greenhouse", meta = (ClampMin = "0", Units = "cm"))
	float ProtectRadius = 250.0f;

private:
	UFUNCTION()
	void HandleWeatherChanged(URootWeatherData* NewWeather);
};
