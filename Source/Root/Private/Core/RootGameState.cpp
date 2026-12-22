#include "Core/RootGameState.h"

#include "Quest/RootQuestComponent.h"
#include "Weather/RootWeatherData.h"

ARootGameState::ARootGameState()
{
	Quests = CreateDefaultSubobject<URootQuestComponent>(TEXT("Quests"));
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
