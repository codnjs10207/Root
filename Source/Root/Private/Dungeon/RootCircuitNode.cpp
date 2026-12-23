#include "Dungeon/RootCircuitNode.h"

#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Dungeon/RootDeviceGlow.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"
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

	static ConstructorHelpers::FObjectFinder<UStaticMesh> BaseMesh(TEXT("/Game/Root/Art/Dungeon/SM_Device_CircuitBase.SM_Device_CircuitBase"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> DialMesh(TEXT("/Game/Root/Art/Dungeon/SM_Device_CircuitDial.SM_Device_CircuitDial"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> BodyMaterial(TEXT("/Game/Root/Art/Dungeon/M_Device.M_Device"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> GlowMaterial(TEXT("/Game/Root/Art/Dungeon/M_DeviceGlow.M_DeviceGlow"));

	Base = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Base"));
	Base->SetupAttachment(SceneRoot);
	Base->SetStaticMesh(BaseMesh.Object);
	Base->SetCollisionProfileName(TEXT("BlockAllDynamic"));

	Wire = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Wire"));
	Wire->SetupAttachment(SceneRoot);
	Wire->SetStaticMesh(DialMesh.Object);
	Wire->SetCollisionProfileName(TEXT("BlockAllDynamic"));

	RootDeviceGlow::ApplyMaterials(Base, BodyMaterial.Object, GlowMaterial.Object);
	RootDeviceGlow::ApplyMaterials(Wire, BodyMaterial.Object, GlowMaterial.Object);
}

void ARootCircuitNode::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);

	Base->SetRelativeRotation(FRotator(0.0f, 90.0f * CorrectStep, 0.0f));
	if (!bLocked)
	{
		SetStep(StartStep);
	}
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

	const FLinearColor& Color = IsAligned() ? ConnectedColor : DisconnectedColor;
	RootDeviceGlow::SetColor(Base, Color);
	RootDeviceGlow::SetColor(Wire, Color);
}

#undef LOCTEXT_NAMESPACE
