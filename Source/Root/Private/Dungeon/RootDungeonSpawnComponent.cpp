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
#include "TimerManager.h"

namespace
{
	constexpr float RootSpawnEdgeMargin = 160.0f;
	// 문이 있는 벽 앞을 막지 않도록 비워 두는 거리
	constexpr float RootSpawnDividerMargin = 260.0f;
	constexpr float RootMineralRadius = 95.0f;
	constexpr float RootEnemyRadius = 75.0f;
	// 적의 캡슐 가운데 높이
	constexpr float RootEnemySpawnHeight = 60.0f;
	constexpr int32 RootSpawnAttempts = 80;
}

URootDungeonSpawnComponent::URootDungeonSpawnComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void URootDungeonSpawnComponent::SetLayout(const FVector2D& NewHalfSize, TConstArrayView<float> NewDividers)
{
	HalfSize = NewHalfSize;
	Dividers.Reset();
	Dividers.Append(NewDividers);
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

	PlaceMinerals();
	PlaceEnemies();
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
		const FVector Local(FMath::FRandRange(MinX, MaxX), FMath::FRandRange(-MaxY, MaxY), 0.0);
		const bool bNearDivider = Dividers.ContainsByPredicate([&Local](float DividerX)
		{
			return FMath::Abs(Local.X - DividerX) < RootSpawnDividerMargin;
		});
		const FVector Location = GetOwner()->GetActorTransform().TransformPosition(Local);
		if (!bNearDivider && IsSpotAllowed(Location, Radius))
		{
			OutLocation = Location;
			return true;
		}
	}
	return false;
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

	// 바닥은 빼고 그 위의 장식, 장치, 이미 놓인 것과 겹치는지 확인
	FCollisionObjectQueryParams ObjectParams;
	ObjectParams.AddObjectTypesToQuery(ECC_WorldStatic);
	ObjectParams.AddObjectTypesToQuery(ECC_WorldDynamic);
	ObjectParams.AddObjectTypesToQuery(ECC_Pawn);
	constexpr float HalfHeight = 60.0f;
	TArray<FOverlapResult> Overlaps;
	GetWorld()->OverlapMultiByObjectType(Overlaps, Location + FVector(0.0, 0.0, HalfHeight + 10.0), FQuat::Identity,
		ObjectParams, FCollisionShape::MakeBox(FVector(Radius, Radius, HalfHeight)));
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
