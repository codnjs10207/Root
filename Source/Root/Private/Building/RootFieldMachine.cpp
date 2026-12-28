#include "Building/RootFieldMachine.h"

#include "Engine/World.h"
#include "EngineUtils.h"
#include "Farming/RootFarmTile.h"
#include "TimerManager.h"

ARootFieldMachine::ARootFieldMachine()
{
	PowerDemand = 1.0f;
}

void ARootFieldMachine::BeginPlay()
{
	Super::BeginPlay();

	GetWorldTimerManager().SetTimer(WorkTimerHandle, this, &ARootFieldMachine::Work, WorkInterval, true);
}

void ARootFieldMachine::Work()
{
	if (!IsPowered())
	{
		return;
	}

	OnWorkStarted();
	for (ARootFarmTile* Tile : TActorRange<ARootFarmTile>(GetWorld()))
	{
		if (IsInRange(GetActorLocation(), Tile->GetActorLocation(), WorkHalfSize))
		{
			WorkOnTile(*Tile);
		}
	}
}
