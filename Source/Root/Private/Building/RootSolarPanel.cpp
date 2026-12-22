#include "Building/RootSolarPanel.h"

#include "Components/StaticMeshComponent.h"
#include "Core/RootGameState.h"
#include "Engine/World.h"
#include "Weather/RootWeatherData.h"

ARootSolarPanel::ARootSolarPanel()
{
	// 태양을 향해 기울인 얇은 판
	Mesh->SetRelativeScale3D(FVector(0.95f, 0.95f, 0.08f));
	Mesh->SetRelativeLocationAndRotation(FVector(0.0f, 0.0f, 40.0f), FRotator(25.0f, 0.0f, 0.0f));
}

float ARootSolarPanel::GetPowerSupply() const
{
	const ARootGameState* RootGameState = GetWorld()->GetGameState<ARootGameState>();
	const bool bBoosted = BoostWeather && RootGameState && RootGameState->GetCurrentWeather() == BoostWeather;
	return bBoosted ? PowerSupply * BoostScale : PowerSupply;
}
