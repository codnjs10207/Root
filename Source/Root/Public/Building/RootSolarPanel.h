#pragma once

#include "CoreMinimal.h"
#include "Building/RootBuilding.h"
#include "RootSolarPanel.generated.h"

class URootWeatherData;

// 전력을 공급하는 태양광 패널
UCLASS()
class ROOT_API ARootSolarPanel : public ARootBuilding
{
	GENERATED_BODY()

public:
	ARootSolarPanel();

	virtual float GetPowerSupply() const override;

protected:
	UPROPERTY(EditDefaultsOnly, Category = "Power", meta = (ClampMin = "0"))
	float PowerSupply = 1.0f;

	// 발전량이 늘어나는 날씨 (태양풍)
	UPROPERTY(EditDefaultsOnly, Category = "Power")
	TObjectPtr<URootWeatherData> BoostWeather;

	UPROPERTY(EditDefaultsOnly, Category = "Power", meta = (ClampMin = "1"))
	float BoostScale = 2.0f;
};
