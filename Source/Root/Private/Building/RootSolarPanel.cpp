#include "Building/RootSolarPanel.h"

#include "Core/RootGameState.h"
#include "Engine/World.h"
#include "Weather/RootWeatherData.h"

ARootSolarPanel::ARootSolarPanel()
{
	SetBuildingArt(TEXT("SM_SolarPanel"), TEXT("M_Facility"));
}

float ARootSolarPanel::GetPowerSupply() const
{
	const ARootGameState* RootGameState = GetWorld()->GetGameState<ARootGameState>();
	const bool bBoosted = BoostWeather && RootGameState && RootGameState->GetCurrentWeather() == BoostWeather;
	return bBoosted ? PowerSupply * BoostScale : PowerSupply;
}
