#include "Dungeon/RootChestSpawner.h"

#include "Components/SceneComponent.h"
#include "Core/RootGameState.h"
#include "Dungeon/RootChestDeposit.h"
#include "Dungeon/RootDungeonInterior.h"
#include "Dungeon/RootDungeonSpawnComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"

namespace
{
	constexpr float RootChestRadius = 90.0f;
}

ARootChestSpawner::ARootChestSpawner()
{
	PrimaryActorTick.bCanEverTick = false;

	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	SetRootComponent(SceneRoot);
}

void ARootChestSpawner::BeginPlay()
{
	Super::BeginPlay();

	if (ARootGameState* RootGameState = GetWorld()->GetGameState<ARootGameState>())
	{
		RootGameState->OnDayChanged.AddDynamic(this, &ARootChestSpawner::HandleDayChanged);
	}
}

bool ARootChestSpawner::GetChestLocation(FVector& OutLocation) const
{
	if (!IsValid(Deposit))
	{
		return false;
	}
	OutLocation = Deposit->GetActorLocation();
	return true;
}

void ARootChestSpawner::HandleDayChanged(int32 NewDay)
{
	// 동력을 하나라도 복구한 뒤부터 나타나고, 캐지 않은 상자가 있으면 새로 놓지 않음
	const ARootGameState* RootGameState = GetWorld()->GetGameState<ARootGameState>();
	const bool bUnlocked = RootGameState && !RootGameState->GetRestoredPowerIds().IsEmpty();
	if (!bUnlocked || IsValid(Deposit) || FMath::FRand() >= DailyChance)
	{
		return;
	}

	FVector Location;
	const TActorIterator<ARootDungeonInterior> Dungeon(GetWorld());
	if (Dungeon && Dungeon->GetSpawner()->FindFreeSpot(RootChestRadius, true, Location))
	{
		PlaceChest(Location);
	}
}

void ARootChestSpawner::RestoreChest(const FVector& SavedLocation)
{
	FVector Location = SavedLocation;
	const TActorIterator<ARootDungeonInterior> Dungeon(GetWorld());
	if (Dungeon && !Dungeon->GetSpawner()->IsSpotFree(SavedLocation, RootChestRadius)
		&& !Dungeon->GetSpawner()->FindFreeSpot(RootChestRadius, true, Location))
	{
		Location = SavedLocation;
	}
	PlaceChest(Location);
}

void ARootChestSpawner::PlaceChest(const FVector& Location)
{
	if (IsValid(Deposit))
	{
		Deposit->Destroy();
	}

	const float Yaw = FMath::FRandRange(0.0f, 360.0f);
	FActorSpawnParameters SpawnParameters;
	SpawnParameters.Owner = this;
	SpawnParameters.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	Deposit = GetWorld()->SpawnActor<ARootChestDeposit>(Location, FRotator(0.0f, Yaw, 0.0f), SpawnParameters);
	if (Deposit)
	{
		Deposit->SetItem(ChestItem);
	}
}
