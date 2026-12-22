#include "Building/RootLightningRod.h"

#include "Components/StaticMeshComponent.h"
#include "Core/RootGameState.h"
#include "Engine/World.h"
#include "Inventory/RootItemPickup.h"
#include "TimerManager.h"
#include "Weather/RootWeatherData.h"

ARootLightningRod::ARootLightningRod()
{
	Mesh->SetRelativeScale3D(FVector(0.1f, 0.1f, 3.0f));
	Mesh->SetRelativeLocation(FVector(0.0f, 0.0f, 150.0f));
}

void ARootLightningRod::BeginPlay()
{
	Super::BeginPlay();

	if (ARootGameState* RootGameState = GetWorld()->GetGameState<ARootGameState>())
	{
		RootGameState->OnWeatherChanged.AddDynamic(this, &ARootLightningRod::HandleWeatherChanged);
		HandleWeatherChanged(RootGameState->GetCurrentWeather());
	}
}

void ARootLightningRod::HandleWeatherChanged(URootWeatherData* NewWeather)
{
	GetWorldTimerManager().ClearTimer(StrikeTimerHandle);

	if (StormWeather && StormWeather == NewWeather)
	{
		const float Delay = FMath::FRandRange(MinStrikeDelay, FMath::Max(MinStrikeDelay, MaxStrikeDelay));
		GetWorldTimerManager().SetTimer(StrikeTimerHandle, this, &ARootLightningRod::Strike, Delay, false);
	}
}

void ARootLightningRod::Strike()
{
	ARootItemPickup::SpawnDropAt(GetWorld(), Reward, GetActorLocation() + GetActorForwardVector() * GridSize);
}
