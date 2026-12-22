#include "Farming/RootFarmGrid.h"

#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Farming/RootFarmTile.h"
#include "Map/RootMapMarkerComponent.h"
#include "Save/RootSaveGame.h"
#include "UObject/ConstructorHelpers.h"

DEFINE_LOG_CATEGORY_STATIC(LogRootFarm, Log, All);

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

	MapMarker = CreateDefaultSubobject<URootMapMarkerComponent>(TEXT("MapMarker"));
	MapMarker->SetMarker(NSLOCTEXT("RootFarmGrid", "MapLabel", "농장"), FLinearColor(0.4f, 0.9f, 0.4f));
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
			Tiles.Add(GetWorld()->SpawnActor<ARootFarmTile>(TileClass, TileTransform, SpawnParameters));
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

FRootFarmGridSave ARootFarmGrid::GetState() const
{
	FRootFarmGridSave State;
	State.Columns = Columns;
	State.Rows = Rows;
	for (const ARootFarmTile* Tile : Tiles)
	{
		State.Tiles.Add(Tile ? Tile->GetState() : FRootFarmTileState());
	}

	return State;
}

void ARootFarmGrid::RestoreState(const FRootFarmGridSave& State)
{
	if (State.Columns != Columns || State.Rows != Rows || State.Tiles.Num() != Tiles.Num())
	{
		UE_LOG(LogRootFarm, Warning, TEXT("%s was resized after saving. Its crops are not restored."), *GetName());
		return;
	}

	for (int32 Index = 0; Index < Tiles.Num(); ++Index)
	{
		if (Tiles[Index])
		{
			Tiles[Index]->RestoreState(State.Tiles[Index]);
		}
	}
}
