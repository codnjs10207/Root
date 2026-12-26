#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "Quest/RootCommissionComponent.h"
#include "Weather/RootForecast.h"
#include "RootGameMode.generated.h"

class ARootPet;
class ARootPlayerState;
class URootItemData;
class URootLetterData;
class URootErrandData;
class URootQuestData;
class URootRecipeData;
class URootResidentData;
class URootTitanData;
class URootWeatherData;

// 적을 쓰러뜨렸을 때 가끔 더 나오는 물건 (열쇠, 펫의 알, 무기)
USTRUCT(BlueprintType)
struct FRootRareDrop
{
	GENERATED_BODY()

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Drop")
	TObjectPtr<URootItemData> Item;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Drop", meta = (ClampMin = "0", ClampMax = "1"))
	float Chance = 0.05f;
};

UCLASS()
class ROOT_API ARootGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	ARootGameMode();

	virtual void InitGameState() override;
	virtual void StartPlay() override;
	virtual void Tick(float DeltaSeconds) override;

	// 하루를 넘기고 새 날의 날씨를 정함. 시각은 바꾸지 않음
	void AdvanceDay();

	// 다음 아침으로 건너뜀. 자정이 지난 새벽에 자면 날짜는 그대로
	void SkipToMorning();

	// 깨어난 거신을 이 날씨의 지역으로 보냄. 내일 도착해 다시 걷게 할 때까지 머무름. 맑은 고원이면 nullptr
	void SettleIn(URootWeatherData* Region);

	// 머물던 거신을 다시 걷게 함
	void Depart();

	const TArray<TObjectPtr<URootWeatherData>>& GetWeatherPool() const { return WeatherPool; }
	const URootWeatherData* GetKeeperWeather() const { return KeeperWeather; }

	// 오늘의 남은 시간을 맑은 날씨로 바꿈
	void ClearWeather();

	// 플레이어 시작 지점으로 옮김
	void ReturnToBase(AController* Player);

	// 내구도가 0이 된 플레이어를 재부팅. 코인 일부를 잃고 베이스캠프로 돌아감
	void HandlePlayerDefeated(AController* Player);

	// 동력을 복구하고, 맵의 동력선이 모두 복구됐으면 엔딩을 보여 줌
	void RestorePower(FName PowerId);

	// 쓰러진 적의 자리에 RareDrops를 확률대로 떨어뜨림. 무기는 Killer가 이미 가진 것을 빼고 WeaponScale을 곱함
	void DropRareItems(const AActor& Enemy, const ARootPlayerState* Killer, float WeaponScale) const;

	// 광석을 캤을 때 확률대로 유물을 떨어뜨림
	void DropRelic(const AActor& Mineral) const;

	const TArray<TObjectPtr<URootItemData>>& GetRelics() const { return Relics; }

	// 유물을 모두 전시하면 받는 알
	URootItemData* GetMuseumEgg() const { return MuseumEgg; }

	const TArray<TObjectPtr<URootRecipeData>>& GetSmelterRecipes() const { return SmelterRecipes; }

	// 알에서 깨어나는 펫
	TSubclassOf<ARootPet> GetPetClass() const { return PetClass; }

	// 테스트용. 맑음과 WeatherPool의 날씨를 차례로 바꿈
	void CycleWeather();

protected:
	// 끄면 타이틀 화면 없이 바로 시작. 에디터에서 자주 Play할 때 편리함
	UPROPERTY(EditDefaultsOnly, Category = "Title")
	bool bShowTitle = true;

	// 현실의 1초 동안 흐르는 게임 속의 분. 1이면 하루가 24분
	UPROPERTY(EditDefaultsOnly, Category = "Day", meta = (ClampMin = "0"))
	float MinutesPerSecond = 1.0f;

	// 자고 일어나는 시각(분). 360이면 6시
	UPROPERTY(EditDefaultsOnly, Category = "Day", meta = (ClampMin = "0", ClampMax = "720"))
	float WakeMinute = 360.0f;

	// 위에서부터 순서대로 진행하는 퀘스트
	UPROPERTY(EditDefaultsOnly, Category = "Quest")
	TArray<TObjectPtr<URootQuestData>> MainQuests;

	// 광장의 주민들이 주는 퀘스트. 한 주민이 여러 개를 주면 앞에 있는 것부터 부탁함
	UPROPERTY(EditDefaultsOnly, Category = "Quest")
	TArray<TObjectPtr<URootErrandData>> Errands;

	// 통신기로 들어오는 의뢰의 물건 목록
	UPROPERTY(EditDefaultsOnly, Category = "Quest")
	TArray<FRootCommissionGoods> CommissionGoods;

	// 우체통으로 오는 편지. 앞에 있는 것부터 배달됨
	UPROPERTY(EditDefaultsOnly, Category = "Mail")
	TArray<TObjectPtr<URootLetterData>> Letters;

	// 광장의 모든 주민. 호감도 창에 이 순서로 나옴
	UPROPERTY(EditDefaultsOnly, Category = "Resident")
	TArray<TObjectPtr<URootResidentData>> Residents;

	// 엔딩 뒤에 깨어난 거신의 말과 잃어버린 기억
	UPROPERTY(EditDefaultsOnly, Category = "Titan")
	TObjectPtr<URootTitanData> Titan;

	// 하트가 다 찬 주민에게 주면 연인이 되는 태엽 반지
	UPROPERTY(EditDefaultsOnly, Category = "Resident")
	TObjectPtr<URootItemData> PartnerRing;

	// 제련기에서 만드는 장신구
	UPROPERTY(EditDefaultsOnly, Category = "Crafting")
	TArray<TObjectPtr<URootRecipeData>> SmelterRecipes;

	// 맑은 날이 아닐 때 이 중에서 무작위로 하나를 고름
	UPROPERTY(EditDefaultsOnly, Category = "Weather")
	TArray<TObjectPtr<URootWeatherData>> WeatherPool;

	UPROPERTY(EditDefaultsOnly, Category = "Weather", meta = (ClampMin = "0", ClampMax = "1"))
	float ClearDayChance = 0.3f;

	// 아주 드물게 찾아오는 날씨 (오로라). WeatherPool에는 넣지 않음
	UPROPERTY(EditDefaultsOnly, Category = "Weather")
	TObjectPtr<URootWeatherData> RareWeather;

	UPROPERTY(EditDefaultsOnly, Category = "Weather", meta = (ClampMin = "0", ClampMax = "1"))
	float RareWeatherChance = 0.03f;

	// 첫 관리인의 그림자가 나타나는 날씨 (짙은 안개)
	UPROPERTY(EditDefaultsOnly, Category = "Weather")
	TObjectPtr<URootWeatherData> KeeperWeather;

	// 그림자를 만날 수 있게 된 뒤 내일이 KeeperWeather가 될 확률
	UPROPERTY(EditDefaultsOnly, Category = "Weather", meta = (ClampMin = "0", ClampMax = "1"))
	float KeeperWeatherChance = 0.5f;

	// 거신이 한 지역에 머무는 날 그 지역의 날씨가 나올 확률. 나머지는 다른 날씨 중에서 고름
	UPROPERTY(EditDefaultsOnly, Category = "Weather", meta = (ClampMin = "0", ClampMax = "1"))
	float SettledWeatherChance = 0.6f;

	// 거신이 하루에 걷는 거리(km)의 범위
	UPROPERTY(EditDefaultsOnly, Category = "Weather")
	FVector2D TravelDistanceRange = FVector2D(22.0, 42.0);

	// 무기가 하나도 없이 시작하면 받는 무기
	UPROPERTY(EditDefaultsOnly, Category = "Combat")
	TObjectPtr<URootItemData> StartingWeapon;

	UPROPERTY(EditDefaultsOnly, Category = "Drop")
	TArray<FRootRareDrop> RareDrops;

	// 밤에 RareDrops의 확률에 곱하는 값
	UPROPERTY(EditDefaultsOnly, Category = "Drop", meta = (ClampMin = "1"))
	float NightDropScale = 1.3f;

	// 박물관에 전시할 수 있는 모든 유물. 전시대의 순서와 같음
	UPROPERTY(EditDefaultsOnly, Category = "Relic")
	TArray<TObjectPtr<URootItemData>> Relics;

	// 광석 하나를 캘 때 유물이 나올 확률
	UPROPERTY(EditDefaultsOnly, Category = "Relic", meta = (ClampMin = "0", ClampMax = "1"))
	float RelicChance = 0.005f;

	UPROPERTY(EditDefaultsOnly, Category = "Relic")
	TObjectPtr<URootItemData> MuseumEgg;

	UPROPERTY(EditDefaultsOnly, Category = "Pet")
	TSubclassOf<ARootPet> PetClass;

	UPROPERTY(EditDefaultsOnly, Category = "Defeat", meta = (ClampMin = "0", ClampMax = "1"))
	float DefeatCoinLossRatio = 0.2f;

private:
	// 이야기 장면을 보거나 창을 열어 두었거나 자는 동안에는 멈춤
	bool IsClockRunning() const;

	// 자지 않고 자정을 넘긴 경우
	void PassMidnight();

	void GrantStartingWeapon() const;

	// 숨은 이야기에 필요한 날씨로 바꿀 때가 있음
	URootWeatherData* PickSecretWeather(URootWeatherData* Weather) const;

	// 흔한 정도를 먼저 정하고, 그중 아직 찾지 못한 유물이 있으면 그것부터 고름
	URootItemData* PickRelic() const;
	URootWeatherData* PickRandomWeather() const;

	// 이전 날의 방향에서 크게 꺾지 않고 다음 길을 정함
	FRootForecast MakeForecast(float PreviousHeading) const;
	FRootForecast MakeSettledForecast(float Heading) const;
	void ApplyWeather(URootWeatherData* NewWeather);
};
