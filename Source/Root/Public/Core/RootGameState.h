#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameStateBase.h"
#include "RootGameState.generated.h"

class URootQuestComponent;
class URootWeatherData;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FRootDayChangedSignature, int32, NewDay);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FRootWeatherChangedSignature, URootWeatherData*, NewWeather);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FRootPowerRestoredSignature, FName, PowerId);

UCLASS()
class ROOT_API ARootGameState : public AGameStateBase
{
	GENERATED_BODY()

public:
	ARootGameState();

	URootQuestComponent* GetQuests() const { return Quests; }

	UFUNCTION(BlueprintPure, Category = "Day")
	int32 GetCurrentDay() const { return CurrentDay; }

	// 맑은 날이면 nullptr
	UFUNCTION(BlueprintPure, Category = "Weather")
	URootWeatherData* GetCurrentWeather() const { return CurrentWeather; }

	// GameMode만 호출. 하루를 넘길 때는 ARootGameMode::AdvanceDay 사용
	void AdvanceDay();
	void SetWeather(URootWeatherData* NewWeather);

	// 저장된 날짜로 되돌림. 작물은 자라지 않음
	void RestoreDay(int32 SavedDay) { CurrentDay = SavedDay; }

	UFUNCTION(BlueprintPure, Category = "Power")
	bool IsPowerRestored(FName PowerId) const { return RestoredPowerIds.Contains(PowerId); }

	const TArray<FName>& GetRestoredPowerIds() const { return RestoredPowerIds; }

	// 새로 복구됐으면 true 반환. 게임 중에는 ARootGameMode::RestorePower 사용
	bool RestorePower(FName PowerId);

	// 복구된 동력마다 한 번 호출. 저장을 불러올 때도 호출됨
	UPROPERTY(BlueprintAssignable, Category = "Power")
	FRootPowerRestoredSignature OnPowerRestored;

	// 이 시점의 CurrentWeather는 아직 지난 날의 날씨
	UPROPERTY(BlueprintAssignable, Category = "Day")
	FRootDayChangedSignature OnDayChanged;

	// 날씨가 전날과 같아도 매일 아침 호출됨
	UPROPERTY(BlueprintAssignable, Category = "Weather")
	FRootWeatherChangedSignature OnWeatherChanged;

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Quest")
	TObjectPtr<URootQuestComponent> Quests;

private:
	UPROPERTY(Transient)
	int32 CurrentDay = 1;

	UPROPERTY(Transient)
	TObjectPtr<URootWeatherData> CurrentWeather;

	UPROPERTY(Transient)
	TArray<FName> RestoredPowerIds;
};
