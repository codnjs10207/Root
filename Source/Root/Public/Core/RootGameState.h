#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameStateBase.h"
#include "RootGameState.generated.h"

class URootWeatherData;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FRootDayChangedSignature, int32, NewDay);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FRootWeatherChangedSignature, URootWeatherData*, NewWeather);

UCLASS()
class ROOT_API ARootGameState : public AGameStateBase
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintPure, Category = "Day")
	int32 GetCurrentDay() const { return CurrentDay; }

	// 맑은 날이면 nullptr
	UFUNCTION(BlueprintPure, Category = "Weather")
	URootWeatherData* GetCurrentWeather() const { return CurrentWeather; }

	// GameMode만 호출. 하루를 넘길 때는 ARootGameMode::AdvanceDay 사용
	void AdvanceDay();
	void SetWeather(URootWeatherData* NewWeather);

	// 이 시점의 CurrentWeather는 아직 지난 날의 날씨
	UPROPERTY(BlueprintAssignable, Category = "Day")
	FRootDayChangedSignature OnDayChanged;

	// 날씨가 전날과 같아도 매일 아침 호출됨
	UPROPERTY(BlueprintAssignable, Category = "Weather")
	FRootWeatherChangedSignature OnWeatherChanged;

private:
	UPROPERTY(Transient)
	int32 CurrentDay = 1;

	UPROPERTY(Transient)
	TObjectPtr<URootWeatherData> CurrentWeather;
};
