#include "Building/RootBuildZone.h"

#include "Components/BoxComponent.h"

ARootBuildZone::ARootBuildZone()
{
	PrimaryActorTick.bCanEverTick = false;

	Area = CreateDefaultSubobject<UBoxComponent>(TEXT("Area"));
	SetRootComponent(Area);
	Area->SetBoxExtent(FVector(2000.0f, 2000.0f, 500.0f));
	Area->SetCollisionEnabled(ECollisionEnabled::NoCollision);
}

bool ARootBuildZone::ContainsPoint(const FVector& Point) const
{
	const FVector LocalPoint = Area->GetComponentTransform().InverseTransformPosition(Point);
	return FBox::BuildAABB(FVector::ZeroVector, Area->GetUnscaledBoxExtent()).IsInsideOrOn(LocalPoint);
}
