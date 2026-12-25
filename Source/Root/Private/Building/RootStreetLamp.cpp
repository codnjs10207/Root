#include "Building/RootStreetLamp.h"

#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Core/RootGameState.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "UObject/ConstructorHelpers.h"

ARootStreetLamp::ARootStreetLamp()
{
	PrimaryActorTick.bCanEverTick = false;

	static ConstructorHelpers::FObjectFinder<UStaticMesh> LampMesh(TEXT("/Game/Root/Art/Environment/SM_StreetLamp.SM_StreetLamp"));
	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	SetRootComponent(Mesh);
	Mesh->SetStaticMesh(LampMesh.Object);
	Mesh->SetCollisionProfileName(TEXT("BlockAll"));

	// 등갓 바로 아래에 두어 바닥에 둥근 빛이 생기게 함
	LampLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("LampLight"));
	LampLight->SetupAttachment(Mesh);
	LampLight->SetRelativeLocation(FVector(77.0f, 0.0f, 250.0f));
	LampLight->SetLightColor(FLinearColor(1.0f, 0.62f, 0.28f));
	LampLight->SetIntensity(5000.0f);
	LampLight->SetAttenuationRadius(750.0f);
	LampLight->SetCastShadows(false);
}

void ARootStreetLamp::BeginPlay()
{
	Super::BeginPlay();

	if (ARootGameState* RootGameState = GetWorld()->GetGameState<ARootGameState>())
	{
		RootGameState->OnNightChanged.AddDynamic(this, &ARootStreetLamp::HandleNightChanged);
		HandleNightChanged(RootGameState->IsNight());
	}
}

void ARootStreetLamp::HandleNightChanged(bool bNewNight)
{
	LampLight->SetVisibility(bNewNight);
}
