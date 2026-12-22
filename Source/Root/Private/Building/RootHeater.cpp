#include "Building/RootHeater.h"

#include "Components/StaticMeshComponent.h"

ARootHeater::ARootHeater()
{
	PowerDemand = 1.0f;

	Mesh->SetRelativeScale3D(FVector(0.5f, 0.5f, 0.9f));
	Mesh->SetRelativeLocation(FVector(0.0f, 0.0f, 45.0f));
}

bool ARootHeater::IsWarming(const AActor& Target) const
{
	return GetDistanceTo(&Target) <= WarmRadius && IsPowered();
}
