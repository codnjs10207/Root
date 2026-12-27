#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameStateBase.h"
#include "Weather/RootForecast.h"
#include "RootGameState.generated.h"

class URootAffinityComponent;
class URootErrandComponent;
class URootGuideComponent;
class URootCommissionComponent;
class URootItemData;
class URootMailComponent;
class URootMemoryComponent;
class URootQuestComponent;
class URootWeatherData;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FRootDayChangedSignature, int32, NewDay);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FRootNightChangedSignature, bool, bNewNight);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FRootWeatherChangedSignature, URootWeatherData*, NewWeather);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FRootPowerRestoredSignature, FName, PowerId);
DECLARE_MULTICAST_DELEGATE(FRootNightFell);
DECLARE_MULTICAST_DELEGATE(FRootExhibitsChanged);
DECLARE_MULTICAST_DELEGATE(FRootSkyshipChanged);

UCLASS()
class ROOT_API ARootGameState : public AGameStateBase
{
	GENERATED_BODY()

public:
	static constexpr float MinutesPerDay = 1440.0f;

	ARootGameState();

	URootQuestComponent* GetQuests() const { return Quests; }
	URootCommissionComponent* GetCommissions() const { return Commissions; }

	URootMailComponent* GetMail() const { return Mail; }
	URootAffinityComponent* GetAffinity() const { return Affinity; }
	URootErrandComponent* GetErrands() const { return Errands; }
	URootGuideComponent* GetGuide() const { return Guide; }
	URootMemoryComponent* GetMemories() const { return Memories; }

	UFUNCTION(BlueprintPure, Category = "Day")
	int32 GetCurrentDay() const { return CurrentDay; }

	// 0시부터 지난 게임 속의 분. 0 이상 1440 미만
	UFUNCTION(BlueprintPure, Category = "Day")
	float GetMinuteOfDay() const { return MinuteOfDay; }

	// 해가 진 뒤부터 뜨기 전까지. 가로등과 창문의 불을 켜는 데 사용
	UFUNCTION(BlueprintPure, Category = "Day")
	bool IsNight() const { return IsNightAt(MinuteOfDay); }
	bool IsNightAt(float Minute) const { return Minute < SunriseMinute || Minute >= SunsetMinute; }

	float GetSunriseMinute() const { return SunriseMinute; }
	float GetSunsetMinute() const { return SunsetMinute; }

	// 맑은 날이면 nullptr
	UFUNCTION(BlueprintPure, Category = "Weather")
	URootWeatherData* GetCurrentWeather() const { return CurrentWeather; }

	// 거신이 오늘 걷는 길. 날씨는 GetCurrentWeather를 사용
	const FRootForecast& GetToday() const { return Today; }

	// 통신기로 미리 볼 수 있는 내일
	const FRootForecast& GetTomorrow() const { return Tomorrow; }
	void SetForecast(const FRootForecast& NewToday, const FRootForecast& NewTomorrow);

	// 거신이 한 지역에 머무는 중인지. 지역은 그곳의 날씨로 구분하고, 맑은 고원이면 nullptr
	bool IsSettled() const { return bSettled; }
	URootWeatherData* GetSettledRegion() const { return SettledRegion; }

	// 게임 중에는 ARootGameMode::SettleIn과 Depart 사용
	void SetSettlement(bool bNewSettled, URootWeatherData* Region);

	// GameMode만 호출. 하루를 넘길 때는 ARootGameMode::AdvanceDay 사용
	void AdvanceDay();
	void SetWeather(URootWeatherData* NewWeather);
	void SetMinuteOfDay(float NewMinute);

	// 저장된 날짜로 되돌림. 작물은 자라지 않음
	void RestoreDay(int32 SavedDay) { CurrentDay = SavedDay; }

	// 게임마다 다른 값. 같은 날을 다시 불러와도 상인의 희귀한 상품이 바뀌지 않게 하는 데 사용
	int32 GetWorldSeed() const { return WorldSeed; }
	void SetWorldSeed(int32 NewSeed) { WorldSeed = NewSeed; }

	// 희귀한 상품을 마지막으로 산 날. 산 적이 없으면 0
	int32 GetRareBoughtDay() const { return RareBoughtDay; }
	void SetRareBoughtDay(int32 Day) { RareBoughtDay = Day; }

	const TArray<TObjectPtr<URootItemData>>& GetExhibits() const { return Exhibits; }
	bool IsExhibited(const URootItemData* Relic) const { return Exhibits.Contains(Relic); }

	// 새로 전시했으면 true 반환. 저장을 불러올 때도 사용
	bool Exhibit(URootItemData* Relic);

	// 박물관의 전시가 늘어날 때 호출
	FRootExhibitsChanged OnExhibitsChanged;

	// 0이면 아직 하늘선이 없음
	int32 GetSkyshipStage() const { return SkyshipStage; }
	void SetSkyshipStage(int32 NewStage);
	FRootSkyshipChanged OnSkyshipChanged;

	// 하늘선을 황금색으로 칠했는지
	bool IsSkyshipGolden() const { return bSkyshipGolden; }
	void SetSkyshipGolden(bool bNewGolden);

	// 하늘길에서 화물을 마지막으로 건진 날
	int32 GetLastCargoDay() const { return LastCargoDay; }
	void SetLastCargoDay(int32 Day) { LastCargoDay = Day; }

	// 오늘 떨어진 운석을 이미 캤는지. 저장을 다시 불러와도 또 캘 수 없게 함
	bool IsMeteorMined(int32 Index) const { return MeteorDay == CurrentDay && MinedMeteors.Contains(Index); }
	void SetMeteorMined(int32 Index);
	int32 GetMeteorDay() const { return MeteorDay; }
	const TArray<int32>& GetMinedMeteors() const { return MinedMeteors; }

	// 오늘 운석이 떨어진 자리. 아직 정하지 않았으면 비어 있음
	TArray<FVector> GetMeteorSpots() const { return MeteorDay == CurrentDay ? MeteorSpots : TArray<FVector>(); }
	void SetMeteorSpots(const TArray<FVector>& Spots);
	void RestoreMeteors(int32 Day, const TArray<int32>& Indices, const TArray<FVector>& Spots);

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

	// 해가 뜨거나 질 때 호출. 사진 모드에서 다른 시각의 하늘을 볼 때도 부르므로 불빛처럼 보이는 것에만 사용
	UPROPERTY(BlueprintAssignable, Category = "Day")
	FRootNightChangedSignature OnNightChanged;

	// 게임 속에서 정말로 해가 졌을 때만 호출
	FRootNightFell OnNightFell;

	// 날씨가 전날과 같아도 매일 아침 호출됨
	UPROPERTY(BlueprintAssignable, Category = "Weather")
	FRootWeatherChangedSignature OnWeatherChanged;

protected:
	virtual void BeginPlay() override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Quest")
	TObjectPtr<URootQuestComponent> Quests;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Quest")
	TObjectPtr<URootCommissionComponent> Commissions;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Mail")
	TObjectPtr<URootMailComponent> Mail;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Resident")
	TObjectPtr<URootAffinityComponent> Affinity;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Resident")
	TObjectPtr<URootErrandComponent> Errands;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Quest")
	TObjectPtr<URootGuideComponent> Guide;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Titan")
	TObjectPtr<URootMemoryComponent> Memories;

	// 해가 뜨는 시각(분). 300이면 5시
	UPROPERTY(EditDefaultsOnly, Category = "Day", meta = (ClampMin = "0", ClampMax = "720"))
	float SunriseMinute = 300.0f;

	// 해가 지는 시각(분). 1140이면 19시
	UPROPERTY(EditDefaultsOnly, Category = "Day", meta = (ClampMin = "720", ClampMax = "1440"))
	float SunsetMinute = 1140.0f;

private:
	UPROPERTY(Transient)
	int32 CurrentDay = 1;

	UPROPERTY(Transient)
	int32 WorldSeed = 0;

	UPROPERTY(Transient)
	int32 RareBoughtDay = 0;

	// 새 게임은 아침 6시에 시작
	UPROPERTY(Transient)
	float MinuteOfDay = 360.0f;

	UPROPERTY(Transient)
	TObjectPtr<URootWeatherData> CurrentWeather;

	UPROPERTY(Transient)
	FRootForecast Today;

	UPROPERTY(Transient)
	FRootForecast Tomorrow;

	UPROPERTY(Transient)
	bool bSettled = false;

	UPROPERTY(Transient)
	TObjectPtr<URootWeatherData> SettledRegion;

	UPROPERTY(Transient)
	TArray<FName> RestoredPowerIds;

	// 박물관에 전시한 유물
	UPROPERTY(Transient)
	TArray<TObjectPtr<URootItemData>> Exhibits;

	UPROPERTY(Transient)
	int32 SkyshipStage = 0;

	UPROPERTY(Transient)
	bool bSkyshipGolden = false;

	UPROPERTY(Transient)
	int32 LastCargoDay = 0;

	// MinedMeteors와 MeteorSpots가 가리키는 날
	UPROPERTY(Transient)
	int32 MeteorDay = 0;

	UPROPERTY(Transient)
	TArray<int32> MinedMeteors;

	UPROPERTY(Transient)
	TArray<FVector> MeteorSpots;
};
