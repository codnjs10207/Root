#include "Dungeon/RootCircuitPuzzle.h"

#include "Components/SceneComponent.h"
#include "Core/RootGameMode.h"
#include "Core/RootGameState.h"
#include "Dungeon/RootCircuitNode.h"
#include "Engine/World.h"

ARootCircuitPuzzle::ARootCircuitPuzzle()
{
	PrimaryActorTick.bCanEverTick = false;
	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot")));
}

void ARootCircuitPuzzle::BeginPlay()
{
	Super::BeginPlay();

	for (ARootCircuitNode* Node : Nodes)
	{
		if (Node)
		{
			Node->OnRotated.AddUObject(this, &ARootCircuitPuzzle::HandleNodeRotated);
		}
	}

	if (ARootGameState* RootGameState = GetWorld()->GetGameState<ARootGameState>())
	{
		RootGameState->OnPowerRestored.AddDynamic(this, &ARootCircuitPuzzle::HandlePowerRestored);
	}
}

void ARootCircuitPuzzle::HandleNodeRotated()
{
	for (const ARootCircuitNode* Node : Nodes)
	{
		if (Node && !Node->IsAligned())
		{
			return;
		}
	}

	if (ARootGameMode* RootGameMode = GetWorld()->GetAuthGameMode<ARootGameMode>())
	{
		RootGameMode->RestorePower(PowerId);
	}
}

void ARootCircuitPuzzle::HandlePowerRestored(FName RestoredId)
{
	if (RestoredId != PowerId)
	{
		return;
	}

	// 저장을 불러왔을 때도 풀린 모습으로 맞춤
	for (ARootCircuitNode* Node : Nodes)
	{
		if (Node)
		{
			Node->LockAligned();
		}
	}
}
