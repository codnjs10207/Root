#include "Building/RootBuildZone.h"

#include "Components/BoxComponent.h"
#include "EngineUtils.h"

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

bool ARootBuildZone::AllowsBuildingAt(const UWorld* World, const FVector& Point)
{
	bool bHasZone = false;
	for (const ARootBuildZone* Zone : TActorRange<ARootBuildZone>(World))
	{
		if (Zone->ContainsPoint(Point))
		{
			return true;
		}
		// 집 안의 구역은 농장에 지을 수 있는지와 관계없음
		bHasZone |= !Zone->bIndoors;
	}

	return !bHasZone;
}

bool ARootBuildZone::IsIndoorsAt(const UWorld* World, const FVector& Point)
{
	for (const ARootBuildZone* Zone : TActorRange<ARootBuildZone>(World))
	{
		if (Zone->bIndoors && Zone->ContainsPoint(Point))
		{
			return true;
		}
	}

	return false;
}

void ARootBuildZone::SetIndoorArea(const FVector& HalfSize)
{
	bIndoors = true;
	Area->SetBoxExtent(HalfSize);
}
