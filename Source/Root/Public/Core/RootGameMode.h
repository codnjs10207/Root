#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "RootGameMode.generated.h"

class URootQuestData;
class URootWeatherData;

UCLASS()
class ROOT_API ARootGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	ARootGameMode();

	virtual void InitGameState() override;
	virtual void StartPlay() override;

	// 하루를 넘기고 새 날의 날씨를 정함
	void AdvanceDay();

	// 플레이어 시작 지점으로 옮김
	void ReturnToBase(AController* Player);

	// 내구도가 0이 된 플레이어를 재부팅. 코인 일부를 잃고 베이스캠프로 돌아감
	void HandlePlayerDefeated(AController* Player);

	// 동력을 복구하고, 맵의 동력선이 모두 복구됐으면 엔딩을 보여 줌
	void RestorePower(FName PowerId);

	// 테스트용. 맑음과 WeatherPool의 날씨를 차례로 바꿈
	void CycleWeather();

protected:
	// 위에서부터 순서대로 진행하는 퀘스트
	UPROPERTY(EditDefaultsOnly, Category = "Quest")
	TArray<TObjectPtr<URootQuestData>> MainQuests;

	// 맑은 날이 아닐 때 이 중에서 무작위로 하나를 고름
	UPROPERTY(EditDefaultsOnly, Category = "Weather")
	TArray<TObjectPtr<URootWeatherData>> WeatherPool;

	UPROPERTY(EditDefaultsOnly, Category = "Weather", meta = (ClampMin = "0", ClampMax = "1"))
	float ClearDayChance = 0.3f;

	UPROPERTY(EditDefaultsOnly, Category = "Defeat", meta = (ClampMin = "0", ClampMax = "1"))
	float DefeatCoinLossRatio = 0.2f;

private:
	URootWeatherData* PickRandomWeather() const;
	void ApplyWeather(URootWeatherData* NewWeather);
};
