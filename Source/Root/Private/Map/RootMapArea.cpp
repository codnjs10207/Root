#include "Map/RootMapArea.h"

#include "Components/BoxComponent.h"
#include "Engine/Texture2D.h"

#define LOCTEXT_NAMESPACE "RootMapArea"

ARootMapArea::ARootMapArea()
{
	PrimaryActorTick.bCanEverTick = false;
	AreaName = LOCTEXT("DefaultName", "거신의 머리");

	Bounds = CreateDefaultSubobject<UBoxComponent>(TEXT("Bounds"));
	SetRootComponent(Bounds);
	Bounds->SetCollisionEnabled(ECollisionEnabled::NoCollision);
}

void ARootMapArea::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);

	Bounds->SetBoxExtent(FVector(Size.X * 0.5, Size.Y * 0.5, 100.0));
}

bool ARootMapArea::ContainsLocation(const FVector& Location) const
{
	const FVector2D MapPosition = GetMapPosition(Location);
	return MapPosition.X >= 0.0 && MapPosition.X <= 1.0 && MapPosition.Y >= 0.0 && MapPosition.Y <= 1.0;
}

FVector2D ARootMapArea::GetMapPosition(const FVector& Location) const
{
	const FVector Offset = Location - GetActorLocation();
	return FVector2D(0.5 + Offset.Y / Size.Y, 0.5 - Offset.X / Size.X);
}

#undef LOCTEXT_NAMESPACE
