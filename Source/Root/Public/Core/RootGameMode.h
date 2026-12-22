#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "RootGameMode.generated.h"

class URootWeatherData;

UCLASS()
class ROOT_API ARootGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	ARootGameMode();

	// 하루를 넘기고 새 날의 날씨를 정함
	void AdvanceDay();

	// 테스트용. 맑음과 WeatherPool의 날씨를 차례로 바꿈
	void CycleWeather();

protected:
	// 맑은 날이 아닐 때 이 중에서 무작위로 하나를 고름
	UPROPERTY(EditDefaultsOnly, Category = "Weather")
	TArray<TObjectPtr<URootWeatherData>> WeatherPool;

	UPROPERTY(EditDefaultsOnly, Category = "Weather", meta = (ClampMin = "0", ClampMax = "1"))
	float ClearDayChance = 0.3f;

private:
	URootWeatherData* PickRandomWeather() const;
	void ApplyWeather(URootWeatherData* NewWeather);
};
