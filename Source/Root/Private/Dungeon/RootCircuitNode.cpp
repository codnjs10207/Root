#include "Dungeon/RootCircuitNode.h"

#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "UObject/ConstructorHelpers.h"

#define LOCTEXT_NAMESPACE "RootCircuitNode"

namespace
{
	constexpr int32 RootCircuitStepCount = 4;
}

ARootCircuitNode::ARootCircuitNode()
{
	PrimaryActorTick.bCanEverTick = false;

	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	SetRootComponent(SceneRoot);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMesh(TEXT("/Engine/BasicShapes/Cube.Cube"));
	Wire = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Wire"));
	Wire->SetupAttachment(SceneRoot);
	Wire->SetStaticMesh(CubeMesh.Object);
	Wire->SetRelativeScale3D(FVector(1.0f, 0.2f, 0.2f));
	Wire->SetRelativeLocation(FVector(0.0f, 0.0f, 10.0f));
	Wire->SetCollisionProfileName(TEXT("BlockAllDynamic"));
}

void ARootCircuitNode::BeginPlay()
{
	Super::BeginPlay();

	if (!bLocked)
	{
		SetStep(StartStep);
	}
}

void ARootCircuitNode::Interact(APawn* Interactor)
{
	SetStep((CurrentStep + 1) % RootCircuitStepCount);
	OnRotated.Broadcast();
}

FText ARootCircuitNode::GetInteractionText(const APawn* Interactor) const
{
	return LOCTEXT("Rotate", "회로 돌리기");
}

void ARootCircuitNode::LockAligned()
{
	bLocked = true;
	SetStep(CorrectStep);
}

void ARootCircuitNode::SetStep(int32 NewStep)
{
	CurrentStep = NewStep;
	Wire->SetRelativeRotation(FRotator(0.0f, 90.0f * CurrentStep, 0.0f));
}

#undef LOCTEXT_NAMESPACE
