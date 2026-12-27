#include "Combat/RootEnemySpawner.h"

#include "Combat/RootEnemy.h"
#include "Components/SceneComponent.h"
#include "Core/RootGameState.h"
#include "Engine/World.h"

ARootEnemySpawner::ARootEnemySpawner()
{
	PrimaryActorTick.bCanEverTick = false;

	EnemyClass = ARootEnemy::StaticClass();
	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot")));
}

void ARootEnemySpawner::BeginPlay()
{
	Super::BeginPlay();

	if (ARootGameState* RootGameState = GetWorld()->GetGameState<ARootGameState>())
	{
		RootGameState->OnDayChanged.AddDynamic(this, &ARootEnemySpawner::HandleDayChanged);
		RootGameState->OnNightFell.AddUObject(this, &ARootEnemySpawner::HandleNightFell);
	}
	SpawnIfMissing();
}

void ARootEnemySpawner::HandleDayChanged(int32 NewDay)
{
	SpawnIfMissing();
}

void ARootEnemySpawner::HandleNightFell()
{
	if (FMath::FRand() < NightRespawnChance)
	{
		SpawnIfMissing();
	}
}

void ARootEnemySpawner::SetPresent(bool bNewPresent)
{
	bPresent = bNewPresent;
	if (bPresent)
	{
		SpawnIfMissing();
	}
	else if (ARootEnemy* Enemy = SpawnedEnemy.Get())
	{
		Enemy->Destroy();
		SpawnedEnemy.Reset();
	}
}

void ARootEnemySpawner::SpawnIfMissing()
{
	if (!bPresent || SpawnedEnemy.IsValid() || !EnemyClass)
	{
		return;
	}

	FActorSpawnParameters SpawnParameters;
	SpawnParameters.Owner = this;
	SpawnParameters.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;
	SpawnedEnemy = GetWorld()->SpawnActor<ARootEnemy>(EnemyClass, GetActorLocation(), GetActorRotation(), SpawnParameters);
}
