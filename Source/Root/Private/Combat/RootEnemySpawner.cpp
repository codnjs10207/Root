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
	}
	SpawnIfMissing();
}

void ARootEnemySpawner::HandleDayChanged(int32 NewDay)
{
	SpawnIfMissing();
}

void ARootEnemySpawner::SpawnIfMissing()
{
	if (SpawnedEnemy.IsValid() || !EnemyClass)
	{
		return;
	}

	FActorSpawnParameters SpawnParameters;
	SpawnParameters.Owner = this;
	SpawnParameters.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;
	SpawnedEnemy = GetWorld()->SpawnActor<ARootEnemy>(EnemyClass, GetActorLocation(), GetActorRotation(), SpawnParameters);
}
