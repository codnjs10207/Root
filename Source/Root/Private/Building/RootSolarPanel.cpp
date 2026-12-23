#include "Building/RootSolarPanel.h"

#include "Components/StaticMeshComponent.h"
#include "Core/RootGameState.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "UObject/ConstructorHelpers.h"
#include "Weather/RootWeatherData.h"

ARootSolarPanel::ARootSolarPanel()
{
	static ConstructorHelpers::FObjectFinder<UStaticMesh> PanelMesh(TEXT("/Game/Root/Art/Props/SM_SolarPanel.SM_SolarPanel"));
	Mesh->SetStaticMesh(PanelMesh.Object);
	Mesh->SetRelativeScale3D(FVector::OneVector);
	Mesh->SetRelativeLocation(FVector::ZeroVector);
}

float ARootSolarPanel::GetPowerSupply() const
{
	const ARootGameState* RootGameState = GetWorld()->GetGameState<ARootGameState>();
	const bool bBoosted = BoostWeather && RootGameState && RootGameState->GetCurrentWeather() == BoostWeather;
	return bBoosted ? PowerSupply * BoostScale : PowerSupply;
}
