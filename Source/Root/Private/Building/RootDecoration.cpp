#include "Building/RootDecoration.h"

#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	const TCHAR* RootDecorationMaterial = TEXT("M_Decor");

	// SM_Pinwheel에서 날개의 축이 있는 자리
	const FVector RootPinwheelAxle(12.0, 0.0, 250.0);
}

ARootFence::ARootFence()
{
	SetBuildingArt(TEXT("SM_Fence"), RootDecorationMaterial);
}

ARootBench::ARootBench()
{
	SetBuildingArt(TEXT("SM_Bench"), RootDecorationMaterial);
}

ARootFlag::ARootFlag()
{
	SetBuildingArt(TEXT("SM_Flag"), RootDecorationMaterial);
}

ARootGearArch::ARootGearArch()
{
	SetBuildingArt(TEXT("SM_GearArch"), RootDecorationMaterial);
}

ARootSignpost::ARootSignpost()
{
	SetBuildingArt(TEXT("SM_Sign"), RootDecorationMaterial);
}

ARootPlanter::ARootPlanter()
{
	SetBuildingArt(TEXT("SM_Planter"), RootDecorationMaterial);
}

ARootPinwheel::ARootPinwheel()
{
	PrimaryActorTick.bCanEverTick = true;
	SetBuildingArt(TEXT("SM_Pinwheel"), RootDecorationMaterial);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> BladesMesh(TEXT("/Game/Root/Art/Props/SM_PinwheelBlades.SM_PinwheelBlades"));
	Blades = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Blades"));
	Blades->SetupAttachment(Mesh);
	Blades->SetStaticMesh(BladesMesh.Object);
	Blades->SetRelativeLocation(RootPinwheelAxle);
	Blades->SetCollisionProfileName(TEXT("NoCollision"));
	Blades->SetCanEverAffectNavigation(false);
}

void ARootPinwheel::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	ElapsedTime += DeltaSeconds;
	const float Wind = 1.0f + 0.6f * FMath::Sin(ElapsedTime * 0.7f);
	Blades->AddLocalRotation(FRotator(0.0f, 0.0f, SpinSpeed * Wind * DeltaSeconds));
}
