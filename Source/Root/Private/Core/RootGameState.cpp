#include "Core/RootGameState.h"

#include "Inventory/RootItemData.h"
#include "Mail/RootMailComponent.h"
#include "Memory/RootMemoryComponent.h"
#include "Quest/RootCommissionComponent.h"
#include "Quest/RootErrandComponent.h"
#include "Quest/RootGuideComponent.h"
#include "Quest/RootQuestComponent.h"
#include "Resident/RootAffinityComponent.h"
#include "Weather/RootWeatherData.h"

ARootGameState::ARootGameState()
{
	Quests = CreateDefaultSubobject<URootQuestComponent>(TEXT("Quests"));
	Commissions = CreateDefaultSubobject<URootCommissionComponent>(TEXT("Commissions"));
	Mail = CreateDefaultSubobject<URootMailComponent>(TEXT("Mail"));
	Affinity = CreateDefaultSubobject<URootAffinityComponent>(TEXT("Affinity"));
	Errands = CreateDefaultSubobject<URootErrandComponent>(TEXT("Errands"));
	Guide = CreateDefaultSubobject<URootGuideComponent>(TEXT("Guide"));
	Memories = CreateDefaultSubobject<URootMemoryComponent>(TEXT("Memories"));
}

void ARootGameState::BeginPlay()
{
	Super::BeginPlay();

	// 저장을 불러오면 곧 그때의 값으로 바뀜
	WorldSeed = FMath::RandRange(1, MAX_int32 - 1);
}

void ARootGameState::AdvanceDay()
{
	++CurrentDay;
	OnDayChanged.Broadcast(CurrentDay);
}

void ARootGameState::SetWeather(URootWeatherData* NewWeather)
{
	CurrentWeather = NewWeather;
	OnWeatherChanged.Broadcast(CurrentWeather);
}

void ARootGameState::SetSettlement(bool bNewSettled, URootWeatherData* Region)
{
	bSettled = bNewSettled;
	SettledRegion = bNewSettled ? Region : nullptr;
}

void ARootGameState::SetForecast(const FRootForecast& NewToday, const FRootForecast& NewTomorrow)
{
	Today = NewToday;
	Tomorrow = NewTomorrow;
}

void ARootGameState::SetMinuteOfDay(float NewMinute)
{
	const bool bWasNight = IsNight();
	MinuteOfDay = FMath::Clamp(NewMinute, 0.0f, MinutesPerDay - UE_KINDA_SMALL_NUMBER);
	if (IsNight() != bWasNight)
	{
		OnNightChanged.Broadcast(IsNight());
		if (IsNight())
		{
			OnNightFell.Broadcast();
		}
	}
}

void ARootGameState::SetSkyshipStage(int32 NewStage)
{
	SkyshipStage = NewStage;
	OnSkyshipChanged.Broadcast();
}

void ARootGameState::SetSkyshipGolden(bool bNewGolden)
{
	bSkyshipGolden = bNewGolden;
	OnSkyshipChanged.Broadcast();
}

bool ARootGameState::Exhibit(URootItemData* Relic)
{
	if (!Relic || IsExhibited(Relic))
	{
		return false;
	}

	Exhibits.Add(Relic);
	OnExhibitsChanged.Broadcast();
	return true;
}

void ARootGameState::SetMeteorMined(int32 Index)
{
	MinedMeteors.AddUnique(Index);
}

void ARootGameState::SetMeteorSpots(const TArray<FVector>& Spots)
{
	MeteorDay = CurrentDay;
	MeteorSpots = Spots;
	MinedMeteors.Reset();
}

void ARootGameState::RestoreMeteors(int32 Day, const TArray<int32>& Indices, const TArray<FVector>& Spots)
{
	MeteorDay = Day;
	MinedMeteors = Indices;
	MeteorSpots = Spots;
}

bool ARootGameState::RestorePower(FName PowerId)
{
	if (PowerId.IsNone() || RestoredPowerIds.Contains(PowerId))
	{
		return false;
	}

	RestoredPowerIds.Add(PowerId);
	OnPowerRestored.Broadcast(PowerId);
	return true;
}
