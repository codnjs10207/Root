#include "Building/RootRangePreviewComponent.h"

#include "Building/RootBuilding.h"
#include "CollisionQueryParams.h"
#include "Engine/HitResult.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Farming/RootFarmTile.h"
#include "GameFramework/Pawn.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	const FLinearColor RootRangeColor(0.0f, 0.8f, 0.2f);

	// 엔진 기본 판은 한 변이 100cm. 칸 사이에 틈을 둠
	const FVector RootRangeCellScale(0.94, 0.94, 1.0);

	// 밭 타일의 윗면과 바닥에서 띄우는 높이
	constexpr double RootRangeTileHeight = 9.0;
	constexpr double RootRangeFloorHeight = 1.5;

	// 이만큼 위아래까지 바닥을 찾음. 이보다 높이가 다르면 바닥이 아니라 다른 것의 윗면으로 봄
	constexpr double RootRangeTraceDistance = 50.0;
	constexpr double RootRangeMaxStep = 30.0;

	// 밭 타일의 중심이 가로세로 모두 이보다 가까우면 겹친 칸으로 봄
	constexpr double RootRangeOverlapDistance = 90.0;
}

URootRangePreviewComponent::URootRangePreviewComponent()
{
	static ConstructorHelpers::FObjectFinder<UStaticMesh> PlaneFinder(TEXT("/Engine/BasicShapes/Plane.Plane"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> MaterialFinder(
		TEXT("/Game/Root/Art/Materials/M_RangeTile.M_RangeTile"));
	SetStaticMesh(PlaneFinder.Object);
	CellMaterial = MaterialFinder.Object;

	// 일할 밭이면 1, 그냥 바닥이면 0
	NumCustomDataFloats = 1;
	SetCollisionProfileName(TEXT("NoCollision"));
	SetCastShadow(false);
	SetCanEverAffectNavigation(false);
}

void URootRangePreviewComponent::SetBuilding(const ARootBuilding& Building)
{
	HalfSize = Building.GetRangeHalfSize();
	bWorksOnFarmTiles = Building.WorksOnFarmTiles();
	bShowCenter = Building.LeavesRoomForCrop(FVector::ZeroVector);
	ShownLocation.Reset();

	if (UMaterialInstanceDynamic* Material = CreateDynamicMaterialInstance(0, CellMaterial))
	{
		Material->SetVectorParameterValue(TEXT("Color"), RootRangeColor);
		Material->SetScalarParameterValue(TEXT("Opacity"), 1.0f);
	}
}

void URootRangePreviewComponent::ShowAt(const FVector& Location, FCollisionQueryParams QueryParams)
{
	if (ShownLocation.IsSet() && ShownLocation->Equals(Location, 0.1))
	{
		return;
	}
	ShownLocation = Location;

	TArray<FTransform> Cells;
	TArray<FVector2D> NearbyTiles;
	if (bWorksOnFarmTiles)
	{
		AddFarmTiles(Location, Cells, NearbyTiles);
	}
	const int32 FarmCellCount = Cells.Num();
	AddFloorCells(Location, QueryParams, NearbyTiles, Cells);

	ClearInstances();
	SetWorldLocation(Location);
	AddInstances(Cells, false, true);
	for (int32 Index = 0; Index < FarmCellCount; ++Index)
	{
		SetCustomDataValue(Index, 0, 1.0f);
	}
	MarkRenderStateDirty();
}

void URootRangePreviewComponent::AddFarmTiles(const FVector& Location, TArray<FTransform>& OutCells,
	TArray<FVector2D>& OutNearbyTiles) const
{
	for (const ARootFarmTile* Tile : TActorRange<ARootFarmTile>(GetWorld()))
	{
		const FVector TileLocation = Tile->GetActorLocation();
		if (ARootBuilding::IsInRange(Location, TileLocation, HalfSize + ARootFarmTile::TileSize))
		{
			OutNearbyTiles.Add(FVector2D(TileLocation));
		}

		// 시설이 올라선 칸에는 심을 수 없으므로 뺌
		const bool bUnderBuilding = !bShowCenter && ARootBuilding::IsInRange(Location, TileLocation, ARootBuilding::GridSize * 0.5f);
		if (!bUnderBuilding && ARootBuilding::IsInRange(Location, TileLocation, HalfSize))
		{
			OutCells.Emplace(Tile->GetActorQuat(), TileLocation + FVector(0.0, 0.0, RootRangeTileHeight), RootRangeCellScale);
		}
	}
}

void URootRangePreviewComponent::AddFloorCells(const FVector& Location, FCollisionQueryParams& QueryParams,
	const TArray<FVector2D>& NearbyTiles, TArray<FTransform>& OutCells) const
{
	const int32 CellCount = FMath::FloorToInt32(HalfSize / ARootBuilding::GridSize);
	for (int32 X = -CellCount; X <= CellCount; ++X)
	{
		for (int32 Y = -CellCount; Y <= CellCount; ++Y)
		{
			// 가운데는 시설이 서 있는 칸
			if (X == 0 && Y == 0 && !bShowCenter)
			{
				continue;
			}

			FVector Center = Location + FVector(X * ARootBuilding::GridSize, Y * ARootBuilding::GridSize, 0.0);
			const bool bOnFarm = NearbyTiles.ContainsByPredicate([&Center](const FVector2D& Tile)
			{
				return FMath::Abs(Tile.X - Center.X) < RootRangeOverlapDistance && FMath::Abs(Tile.Y - Center.Y) < RootRangeOverlapDistance;
			});
			if (!bOnFarm && FindFloor(Center, QueryParams, Center.Z))
			{
				Center.Z += RootRangeFloorHeight;
				OutCells.Emplace(FQuat::Identity, Center, RootRangeCellScale);
			}
		}
	}
}

bool URootRangePreviewComponent::FindFloor(const FVector& Center, FCollisionQueryParams& QueryParams, double& OutHeight) const
{
	const FVector Reach(0.0, 0.0, RootRangeTraceDistance);
	FHitResult Hit;
	while (GetWorld()->LineTraceSingleByChannel(Hit, Center + Reach, Center - Reach, ECC_Camera, QueryParams))
	{
		// 돌아다니는 펫이나 상인은 바닥이 아님
		if (const APawn* Pawn = Cast<APawn>(Hit.GetActor()))
		{
			QueryParams.AddIgnoredActor(Pawn);
			continue;
		}

		// 다른 건물이 서 있는 칸도 범위에 들므로, 놓을 자리와 같은 높이에 그림
		const bool bFloor = !Hit.bStartPenetrating && FMath::Abs(Hit.ImpactPoint.Z - Center.Z) <= RootRangeMaxStep;
		OutHeight = bFloor ? Hit.ImpactPoint.Z : Center.Z;
		return true;
	}
	return false;
}
