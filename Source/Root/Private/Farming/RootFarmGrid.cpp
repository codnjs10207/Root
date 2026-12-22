#include "Farming/RootFarmGrid.h"

#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Farming/RootFarmTile.h"
#include "UObject/ConstructorHelpers.h"

ARootFarmGrid::ARootFarmGrid()
{
	PrimaryActorTick.bCanEverTick = false;

	TileClass = ARootFarmTile::StaticClass();

	Preview = CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("Preview"));
	SetRootComponent(Preview);
	Preview->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Preview->SetHiddenInGame(true);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMesh(TEXT("/Engine/BasicShapes/Cube.Cube"));
	Preview->SetStaticMesh(CubeMesh.Object);
}

void ARootFarmGrid::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);

	Preview->ClearInstances();
	for (int32 Row = 0; Row < Rows; ++Row)
	{
		for (int32 Column = 0; Column < Columns; ++Column)
		{
			const FVector Location = GetTileOffset(Column, Row) + FVector(0.0f, 0.0f, 2.5f);
			Preview->AddInstance(FTransform(FQuat::Identity, Location, FVector(0.95f, 0.95f, 0.05f)));
		}
	}
}

void ARootFarmGrid::BeginPlay()
{
	Super::BeginPlay();

	if (!TileClass)
	{
		return;
	}

	FActorSpawnParameters SpawnParameters;
	SpawnParameters.Owner = this;
	SpawnParameters.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	const FTransform GridTransform(GetActorRotation(), GetActorLocation());
	for (int32 Row = 0; Row < Rows; ++Row)
	{
		for (int32 Column = 0; Column < Columns; ++Column)
		{
			const FTransform TileTransform(GridTransform.GetRotation(),
				GridTransform.TransformPosition(GetTileOffset(Column, Row)));
			GetWorld()->SpawnActor<ARootFarmTile>(TileClass, TileTransform, SpawnParameters);
		}
	}
}

FVector ARootFarmGrid::GetTileOffset(int32 Column, int32 Row) const
{
	return FVector(
		(Row - (Rows - 1) * 0.5f) * ARootFarmTile::TileSize,
		(Column - (Columns - 1) * 0.5f) * ARootFarmTile::TileSize,
		0.0f);
}
