#include "Core/RootGameState.h"

#include "Weather/RootWeatherData.h"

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
