#include "Building/RootWindTurbine.h"

#include "Components/StaticMeshComponent.h"
#include "Core/RootGameState.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Materials/MaterialInterface.h"
#include "UObject/ConstructorHelpers.h"
#include "Weather/RootWeatherData.h"
#include "Weather/RootWindComponent.h"

ARootWindTurbine::ARootWindTurbine()
{
	PrimaryActorTick.bCanEverTick = true;
	SetBuildingArt(TEXT("SM_WindTurbine"), TEXT("M_Extra3"));

	static ConstructorHelpers::FObjectFinder<UStaticMesh> BladesMesh(
		TEXT("/Game/Root/Art/Props/SM_WindTurbineBlades.SM_WindTurbineBlades"));
	Blades = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Blades"));
	Blades->SetupAttachment(Mesh);
	Blades->SetRelativeLocation(FVector(24.0f, 0.0f, 232.0f));
	Blades->SetStaticMesh(BladesMesh.Object);
	Blades->SetMaterial(0, Mesh->GetMaterial(0));
	Blades->SetCollisionProfileName(TEXT("NoCollision"));
	Blades->SetCanEverAffectNavigation(false);
}

void ARootWindTurbine::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	// 돌풍에 맞춰 빨라지고, 무거운 날개라 천천히 따라감
	const float TargetSpeed = IsWindy()
		? WindySpinSpeed * URootWindComponent::GetGust(GetWorld()->GetTimeSeconds())
		: SpinSpeed;
	CurrentSpinSpeed = FMath::FInterpTo(CurrentSpinSpeed, TargetSpeed, DeltaSeconds, 0.8f);
	Blades->AddLocalRotation(FRotator(0.0f, 0.0f, CurrentSpinSpeed * DeltaSeconds));
}

float ARootWindTurbine::GetPowerSupply() const
{
	return IsWindy() ? WindyPowerSupply : PowerSupply;
}

bool ARootWindTurbine::IsWindy() const
{
	const ARootGameState* RootGameState = GetWorld()->GetGameState<ARootGameState>();
	const URootWeatherData* Weather = RootGameState ? RootGameState->GetCurrentWeather() : nullptr;
	return Weather && !Weather->WindVelocity.IsNearlyZero();
}
