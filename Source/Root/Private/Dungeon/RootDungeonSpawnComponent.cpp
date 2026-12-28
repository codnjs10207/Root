#include "Dungeon/RootDungeonSpawnComponent.h"

#include "Algo/RandomShuffle.h"
#include "CollisionQueryParams.h"
#include "CollisionShape.h"
#include "Combat/RootEnemySpawner.h"
#include "Components/PrimitiveComponent.h"
#include "Core/RootGameState.h"
#include "Dungeon/RootDungeonInterior.h"
#include "Dungeon/RootLaserTrap.h"
#include "Dungeon/RootMineral.h"
#include "Dungeon/RootPortal.h"
#include "Dungeon/RootPowerGate.h"
#include "Engine/OverlapResult.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Inventory/RootItemData.h"
#include "Memory/RootMemoryFragment.h"
#include "TimerManager.h"

namespace
{
	constexpr float RootSpawnEdgeMargin = 160.0f;
	// 문이 있는 벽 앞을 막지 않도록 비워 두는 거리
	constexpr float RootSpawnDividerMargin = 260.0f;
	constexpr float RootMineralRadius = 95.0f;
	// 광맥의 밑동이 바닥에 묻히는 깊이
	constexpr double RootMineralSink = 6.0;

	// 광맥 모델은 원점이 가운데인 것도 있어, 바닥에 놓은 뒤 밑동만 조금 묻히게 높이를 맞춤
	void SetMineralOnFloor(ARootMineral& Mineral, double FloorZ)
	{
		const double Bottom = Mineral.GetComponentsBoundingBox(true).Min.Z;
		Mineral.AddActorWorldOffset(FVector(0.0, 0.0, FloorZ - Bottom - RootMineralSink));
	}
	constexpr float RootEnemyRadius = 90.0f;
	// 적의 캡슐 가운데 높이
	constexpr float RootEnemySpawnHeight = 60.0f;
	constexpr int32 RootSpawnAttempts = 80;
	// 떨어져 있는 기억 조각 둘레에 비워 두는 거리
	constexpr float RootFragmentClearance = 80.0f;
	// 저장된 자리가 바닥 위인지 볼 때 허용하는 높이 차이
	constexpr double RootFloorTolerance = 60.0;
}

URootDungeonSpawnComponent::URootDungeonSpawnComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void URootDungeonSpawnComponent::SetLayout(const FVector2D& NewHalfSize, TConstArrayView<float> NewDividers,
	TConstArrayView<FRootDungeonFloor> NewFloors, TConstArrayView<FBox2D> NewHoles)
{
	HalfSize = NewHalfSize;
	Dividers.Reset();
	Dividers.Append(NewDividers);
	Floors.Reset();
	Floors.Append(NewFloors);
	Holes.Reset();
	Holes.Append(NewHoles);
}

void URootDungeonSpawnComponent::BeginPlay()
{
	Super::BeginPlay();

	if (ARootGameState* RootGameState = GetWorld()->GetGameState<ARootGameState>())
	{
		RootGameState->OnDayChanged.AddDynamic(this, &URootDungeonSpawnComponent::HandleDayChanged);
	}

	// 다른 액터의 BeginPlay와 저장 불러오기가 끝난 뒤에 놓음
	GetWorld()->GetTimerManager().SetTimerForNextTick(FTimerDelegate::CreateWeakLambda(this, [this]()
	{
		CollectActors();
		Shuffle();
	}));
}

void URootDungeonSpawnComponent::HandleDayChanged(int32 NewDay)
{
	// 날씨는 날짜보다 늦게 바뀌므로 다음 틱에 놓음
	GetWorld()->GetTimerManager().SetTimerForNextTick(FTimerDelegate::CreateWeakLambda(this, [this]()
	{
		if (bOccupied)
		{
			bShufflePending = true;
			return;
		}
		Shuffle();
	}));
}

void URootDungeonSpawnComponent::SetOccupied(bool bNewOccupied)
{
	bOccupied = bNewOccupied;
	if (!bOccupied && bShufflePending)
	{
		Shuffle();
	}
}

void URootDungeonSpawnComponent::CollectActors()
{
	const ARootDungeonInterior* Dungeon = CastChecked<ARootDungeonInterior>(GetOwner());
	for (ARootMineral* Mineral : TActorRange<ARootMineral>(GetWorld()))
	{
		if (Dungeon->Contains(*Mineral))
		{
			Minerals.Add(Mineral);
		}
	}
	for (ARootEnemySpawner* Enemy : TActorRange<ARootEnemySpawner>(GetWorld()))
	{
		if (Dungeon->Contains(*Enemy))
		{
			Enemies.Add(Enemy);
		}
	}

	// 맵에 놓은 것만으로 모자라면 같은 종류를 골고루 복제함
	const int32 PlacedMinerals = Minerals.Num();
	for (int32 Index = PlacedMinerals; PlacedMinerals > 0 && Index < PlacedMinerals + MaxMinerals; ++Index)
	{
		FActorSpawnParameters SpawnParameters;
		SpawnParameters.Template = Minerals[Index % PlacedMinerals];
		SpawnParameters.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		if (ARootMineral* Copy = GetWorld()->SpawnActor<ARootMineral>(SpawnParameters.Template->GetClass(), FTransform::Identity, SpawnParameters))
		{
			Minerals.Add(Copy);
		}
	}

	const int32 PlacedEnemies = Enemies.Num();
	for (int32 Index = PlacedEnemies; PlacedEnemies > 0 && Index < MaxEnemies; ++Index)
	{
		FActorSpawnParameters SpawnParameters;
		SpawnParameters.Template = Enemies[Index % PlacedEnemies];
		SpawnParameters.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		if (ARootEnemySpawner* Copy = GetWorld()->SpawnActor<ARootEnemySpawner>(SpawnParameters.Template->GetClass(), FTransform::Identity, SpawnParameters))
		{
			Enemies.Add(Copy);
		}
	}
}

void URootDungeonSpawnComponent::Shuffle()
{
	bShufflePending = false;

	// 먼저 모두 치워야 어제의 자리가 오늘의 빈자리 검사를 막지 않음
	for (ARootMineral* Mineral : Minerals)
	{
		if (IsValid(Mineral))
		{
			Mineral->SetPresent(false);
		}
	}
	for (ARootEnemySpawner* Enemy : Enemies)
	{
		if (IsValid(Enemy))
		{
			Enemy->SetPresent(false);
		}
	}

	if (RareMineral)
	{
		RareMineral->Destroy();
		RareMineral = nullptr;
	}

	PlaceMinerals();
	PlaceRareMineral();
	PlaceEnemies();
}

void URootDungeonSpawnComponent::PlaceRareMineral()
{
	FVector Location;
	if (!RareMineralItem || FMath::FRand() >= RareMineralChance || !FindFreeSpot(RootMineralRadius, true, Location))
	{
		return;
	}

	FActorSpawnParameters SpawnParameters;
	SpawnParameters.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	RareMineral = GetWorld()->SpawnActor<ARootMineral>(Location, FRotator(0.0f, FMath::FRandRange(0.0f, 360.0f), 0.0f), SpawnParameters);
	if (RareMineral)
	{
		RareMineral->MakeRare(*RareMineralItem);
		SetMineralOnFloor(*RareMineral, Location.Z);
	}
}

void URootDungeonSpawnComponent::PlaceMinerals()
{
	const ARootGameState* RootGameState = GetWorld()->GetGameState<ARootGameState>();
	const URootWeatherData* Weather = RootGameState ? RootGameState->GetCurrentWeather() : nullptr;
	TArray<ARootMineral*> Candidates;
	for (ARootMineral* Mineral : Minerals)
	{
		if (IsValid(Mineral) && Mineral->CanAppearIn(Weather))
		{
			Candidates.Add(Mineral);
		}
	}
	Algo::RandomShuffle(Candidates);

	const int32 Count = FMath::Min(FMath::RandRange(MinMinerals, FMath::Max(MinMinerals, MaxMinerals)), Candidates.Num());
	for (int32 Index = 0; Index < Count; ++Index)
	{
		// 최소 개수만큼은 지금 갈 수 있는 구역에 놓음
		FVector Location;
		if (FindFreeSpot(RootMineralRadius, Index < MinMinerals, Location))
		{
			Candidates[Index]->SetActorLocationAndRotation(Location, FRotator(0.0f, FMath::FRandRange(0.0f, 360.0f), 0.0f));
			SetMineralOnFloor(*Candidates[Index], Location.Z);
			Candidates[Index]->SetPresent(true);
		}
	}
}

void URootDungeonSpawnComponent::PlaceEnemies()
{
	TArray<ARootEnemySpawner*> Candidates;
	for (ARootEnemySpawner* Enemy : Enemies)
	{
		if (IsValid(Enemy))
		{
			Candidates.Add(Enemy);
		}
	}
	Algo::RandomShuffle(Candidates);

	const int32 Count = FMath::Min(FMath::RandRange(MinEnemies, FMath::Max(MinEnemies, MaxEnemies)), Candidates.Num());
	for (int32 Index = 0; Index < Count; ++Index)
	{
		FVector Location;
		if (FindFreeSpot(RootEnemyRadius, Index < MinEnemies, Location))
		{
			Location.Z += RootEnemySpawnHeight;
			Candidates[Index]->SetActorLocationAndRotation(Location, FRotator(0.0f, FMath::FRandRange(0.0f, 360.0f), 0.0f));
			Candidates[Index]->SetPresent(true);
		}
	}
}

bool URootDungeonSpawnComponent::FindFreeSpot(float Radius, bool bReachableOnly, FVector& OutLocation) const
{
	const double MinX = -HalfSize.X + RootSpawnEdgeMargin;
	const double MaxX = (bReachableOnly ? GetReachableEnd() : HalfSize.X) - RootSpawnEdgeMargin;
	const double MaxY = HalfSize.Y - RootSpawnEdgeMargin;
	for (int32 Attempt = 0; Attempt < RootSpawnAttempts; ++Attempt)
	{
		FVector Local(FMath::FRandRange(MinX, MaxX), FMath::FRandRange(-MaxY, MaxY), 0.0);
		const bool bNearDivider = Dividers.ContainsByPredicate([&Local](float DividerX)
		{
			return FMath::Abs(Local.X - DividerX) < RootSpawnDividerMargin;
		});
		const bool bHasFloor = PickFloorHeight(FVector2D(Local), Radius, Local.Z);
		const FVector Location = GetOwner()->GetActorTransform().TransformPosition(Local);
		if (!bNearDivider && bHasFloor && IsSpotAllowed(Location, Radius))
		{
			OutLocation = Location;
			return true;
		}
	}
	return false;
}

bool URootDungeonSpawnComponent::IsSpotFree(const FVector& Location, float Radius) const
{
	const FVector Local = GetOwner()->GetActorTransform().InverseTransformPosition(Location);
	const FVector2D Spot(Local);
	const bool bOnGround = FMath::Abs(Local.Z) < RootFloorTolerance
		&& !Holes.ContainsByPredicate([&Spot](const FBox2D& Hole) { return Hole.IsInside(Spot); });
	const bool bOnFloor = bOnGround || Floors.ContainsByPredicate([&Spot, &Local](const FRootDungeonFloor& Floor)
	{
		return Floor.Area.IsInside(Spot) && FMath::Abs(Local.Z - Floor.Height) < RootFloorTolerance;
	});
	return bOnFloor && IsSpotAllowed(Location, Radius);
}

bool URootDungeonSpawnComponent::PickFloorHeight(const FVector2D& Spot, float Radius, double& OutHeight) const
{
	TArray<double, TInlineAllocator<4>> Heights;
	if (!Holes.ContainsByPredicate([&Spot, Radius](const FBox2D& Hole) { return Hole.ExpandBy(Radius).IsInside(Spot); }))
	{
		Heights.Add(0.0);
	}
	for (const FRootDungeonFloor& Floor : Floors)
	{
		// 가장자리에 걸치지 않도록 반지름만큼 안쪽만 씀
		if (Floor.Area.ExpandBy(-Radius).IsInside(Spot))
		{
			Heights.Add(Floor.Height);
		}
	}
	if (Heights.IsEmpty())
	{
		return false;
	}

	OutHeight = Heights[FMath::RandHelper(Heights.Num())];
	return true;
}

bool URootDungeonSpawnComponent::IsSpotAllowed(const FVector& Location, float Radius) const
{
	// 포털이 있는 칸의 가운데를 포털로 보고 앞뒤, 양옆, 대각선 한 칸씩을 비움
	const FTransform& OwnerTransform = GetOwner()->GetActorTransform();
	const double PortalReach = PortalTileSize * 1.5 + Radius;
	for (const ARootPortal* Portal : TActorRange<ARootPortal>(GetWorld()))
	{
		const FVector Offset = OwnerTransform.InverseTransformVectorNoScale(Location - Portal->GetActorLocation());
		if (FMath::Abs(Offset.X) < PortalReach && FMath::Abs(Offset.Y) < PortalReach && FMath::Abs(Offset.Z) < PortalTileSize)
		{
			return false;
		}
	}
	for (const ARootLaserTrap* Trap : TActorRange<ARootLaserTrap>(GetWorld()))
	{
		if (Trap->GetComponentsBoundingBox(true).ExpandBy(Radius).IsInsideOrOn(Location + FVector(0.0, 0.0, 50.0)))
		{
			return false;
		}
	}

	for (const ARootMemoryFragment* Fragment : TActorRange<ARootMemoryFragment>(GetWorld()))
	{
		if (FVector::Dist(Fragment->GetActorLocation(), Location) < Radius + RootFragmentClearance)
		{
			return false;
		}
	}

	// 바닥은 빼고 그 위의 장식, 장치, 이미 놓인 것과 겹치는지 확인
	FCollisionObjectQueryParams ObjectParams;
	ObjectParams.AddObjectTypesToQuery(ECC_WorldStatic);
	ObjectParams.AddObjectTypesToQuery(ECC_WorldDynamic);
	ObjectParams.AddObjectTypesToQuery(ECC_Pawn);
	constexpr float HalfHeight = 60.0f;
	TArray<FOverlapResult> Overlaps;
	// 기본값은 삼각형으로 검사해서 큰 상자의 속을 빈 곳으로 보므로, 속이 찬 단순 충돌로 검사
	const FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(RootDungeonSpot), false);
	GetWorld()->OverlapMultiByObjectType(Overlaps, Location + FVector(0.0, 0.0, HalfHeight + 10.0), FQuat::Identity,
		ObjectParams, FCollisionShape::MakeBox(FVector(Radius, Radius, HalfHeight)), QueryParams);
	return !Overlaps.ContainsByPredicate([](const FOverlapResult& Overlap)
	{
		// 던전 전체를 덮는 후처리 상자처럼 막지 않는 영역은 무시
		const UPrimitiveComponent* Component = Overlap.GetComponent();
		return Component && Component->GetCollisionResponseToChannel(ECC_Pawn) == ECR_Block;
	});
}

float URootDungeonSpawnComponent::GetReachableEnd() const
{
	const FTransform& OwnerTransform = GetOwner()->GetActorTransform();
	float End = HalfSize.X;
	for (const ARootPowerGate* Gate : TActorRange<ARootPowerGate>(GetWorld()))
	{
		if (!Gate->IsPowered())
		{
			const double GateX = OwnerTransform.InverseTransformPosition(Gate->GetActorLocation()).X;
			for (const float DividerX : Dividers)
			{
				if (FMath::Abs(GateX - DividerX) < RootSpawnDividerMargin)
				{
					End = FMath::Min(End, DividerX);
				}
			}
		}
	}
	return End;
}
