#include "Building/RootHeater.h"

#include "Components/PointLightComponent.h"

namespace
{
	constexpr float RootHeaterLightInterval = 1.0f;
}

ARootHeater::ARootHeater()
{
	PowerDemand = 1.0f;

	SetBuildingArt(TEXT("SM_Heater"), TEXT("M_Facility2"));

	HeatLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("HeatLight"));
	HeatLight->SetupAttachment(SceneRoot);
	HeatLight->SetRelativeLocation(FVector(0.0f, 0.0f, 48.0f));
	HeatLight->SetLightColor(FLinearColor(1.0f, 0.42f, 0.12f));
	HeatLight->SetIntensity(3000.0f);
	HeatLight->SetAttenuationRadius(400.0f);

	// 빛이 자기 몸통 안에서 나오므로 그림자를 끔
	HeatLight->SetCastShadows(false);
}

void ARootHeater::BeginPlay()
{
	Super::BeginPlay();

	UpdateLight();
	GetWorldTimerManager().SetTimer(LightTimerHandle, this, &ARootHeater::UpdateLight, RootHeaterLightInterval, true);
}

void ARootHeater::UpdateLight()
{
	HeatLight->SetVisibility(IsPowered());
}

bool ARootHeater::IsWarming(const AActor& Target) const
{
	const FVector TargetLocation = Target.GetActorLocation();
	return IsInRange(GetActorLocation(), TargetLocation, WarmHalfSize)
		&& FMath::Abs(TargetLocation.Z - GetActorLocation().Z) <= WarmHalfSize && IsPowered();
}
