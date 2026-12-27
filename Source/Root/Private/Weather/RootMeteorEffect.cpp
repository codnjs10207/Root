#include "Weather/RootMeteorEffect.h"

#include "Camera/PlayerCameraManager.h"
#include "CollisionQueryParams.h"
#include "CollisionShape.h"
#include "Core/RootGameMode.h"
#include "Core/RootGameState.h"
#include "Dungeon/RootMineral.h"
#include "Engine/HitResult.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Inventory/RootInventoryComponent.h"
#include "Math/RandomStream.h"
#include "Player/RootPlayerController.h"
#include "UObject/ConstructorHelpers.h"
#include "Weather/RootWeatherData.h"
#include "Weather/RootWeatherParticleComponent.h"

#define LOCTEXT_NAMESPACE "RootMeteorEffect"

namespace
{
	// 저장된 건물이 모두 놓인 뒤에 빈자리를 찾기 위해 기다리는 시간(초)
	constexpr float RootMeteorPlaceDelay = 1.0f;

	// 별똥별이 보이는 거리(cm). 별이 뜬 하늘보다 가깝고 구름 바다보다 높음
	constexpr float RootStreakDistance = 42000.0f;

	constexpr int32 RootStreakCount = 20;

	// 꼬리의 길이에 대한 굵기
	constexpr double RootStreakThickness = 0.087;

	constexpr int32 RootFallAttempts = 40;

	// 광석 메시는 원점이 바닥에서 50cm 위에 있음
	constexpr float RootMineralOriginHeight = 50.0f;

	// 운석과 다른 물건 사이에 두는 거리의 절반(cm)
	const FVector RootMeteorClearance(75.0, 75.0, 45.0);
	constexpr float RootMeteorSpacing = 220.0f;

	// 베이스캠프의 바닥과 이만큼 넘게 차이 나는 곳(지붕, 테두리)에는 놓지 않음
	constexpr float RootMeteorMaxStep = 40.0f;
}

ARootMeteorEffect::ARootMeteorEffect()
{
	static ConstructorHelpers::FObjectFinder<UStaticMesh> DustMesh(TEXT("/Engine/BasicShapes/Sphere.Sphere"));

	// 천천히 내려앉는 별가루
	Particles->SetStaticMesh(DustMesh.Object);
	FRootWeatherParticleSettings& Dust = Particles->Settings;
	Dust.Count = 110;
	Dust.Velocity = FVector(12.0f, 6.0f, -38.0f);
	Dust.Scale = FVector(0.016f);
	Dust.ScaleVariation = 0.6f;
	Dust.SwayDistance = 25.0f;
	Dust.Color = FLinearColor(0.55f, 0.68f, 1.0f);
	Dust.Glow = 3.0f;

	// 자리와 크기는 UpdateStreaks에서 월드 좌표로 정함
	Streaks = CreateDefaultSubobject<URootShootingStarComponent>(TEXT("Streaks"));
	Streaks->SetupAttachment(SceneRoot);
	Streaks->SetUsingAbsoluteLocation(true);
	Streaks->SetUsingAbsoluteRotation(true);
	Streaks->SetUsingAbsoluteScale(true);
}

void ARootMeteorEffect::BeginPlay()
{
	Super::BeginPlay();

	Streaks->SpawnStars(RootStreakCount, StreakColor, StreakGlow);
	StreakStates.SetNum(RootStreakCount);
	for (FStreak& Streak : StreakStates)
	{
		RestartStreak(Streak);
	}

	GetWorldTimerManager().SetTimer(PlaceTimerHandle, this, &ARootMeteorEffect::PlaceMeteorites, RootMeteorPlaceDelay, false);
}

void ARootMeteorEffect::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	// 캐지 않은 운석은 다음 날 식어서 사라짐
	for (ARootMineral* Meteorite : Meteorites)
	{
		if (IsValid(Meteorite))
		{
			Meteorite->Destroy();
		}
	}
	Meteorites.Reset();

	Super::EndPlay(EndPlayReason);
}

void ARootMeteorEffect::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	const ARootGameState* RootGameState = GetWorld()->GetGameState<ARootGameState>();
	const bool bShowStreaks = RootGameState && RootGameState->IsNight() && !IsUnderRoof();
	Streaks->SetVisibility(bShowStreaks);
	if (bShowStreaks)
	{
		UpdateStreaks(DeltaTime);
	}
}

void ARootMeteorEffect::RestartStreak(FStreak& Streak) const
{
	// 카메라를 둘러싼 하늘에서 모두 같은 쪽으로 비스듬히 떨어짐
	const FRotator Direction(FMath::FRandRange(24.0f, 54.0f), FMath::FRandRange(0.0f, 360.0f), 0.0f);
	const double Size = FMath::FRandRange(0.0, 1.0);
	Streak.Path.Start = Direction.Vector() * RootStreakDistance;
	Streak.Path.Direction = FVector(0.62, 0.35, -0.55).GetSafeNormal();
	Streak.Path.Travel = FMath::Lerp(14000.0, 24000.0, Size);
	Streak.Path.Length = FMath::Lerp(7000.0, 17000.0, Size);
	Streak.Path.Width = Streak.Path.Length * RootStreakThickness;
	Streak.Path.Brightness = FMath::Lerp(0.5, 1.0, Size);
	Streak.Age = -FMath::FRandRange(0.0f, MaxStreakWait);
}

void ARootMeteorEffect::UpdateStreaks(float DeltaTime)
{
	const APlayerController* PlayerController = GetWorld()->GetFirstPlayerController();
	const FVector Eye = PlayerController && PlayerController->PlayerCameraManager
		? PlayerController->PlayerCameraManager->GetCameraLocation() : GetActorLocation();
	for (int32 Index = 0; Index < StreakStates.Num(); ++Index)
	{
		FStreak& Streak = StreakStates[Index];
		Streak.Age += DeltaTime;
		if (Streak.Age >= StreakDuration)
		{
			RestartStreak(Streak);
		}

		FRootShootingStar Path = Streak.Path;
		Path.Start += GetActorLocation();
		Streaks->PlaceStar(Index, Path, Streak.Age / StreakDuration, Eye);
	}
	Streaks->Commit();
}

void ARootMeteorEffect::PlaceMeteorites()
{
	ARootGameState* RootGameState = GetWorld()->GetGameState<ARootGameState>();
	const URootWeatherData* Weather = RootGameState ? RootGameState->GetCurrentWeather() : nullptr;
	ARootGameMode* RootGameMode = GetWorld()->GetAuthGameMode<ARootGameMode>();
	APlayerController* Player = GetWorld()->GetFirstPlayerController();
	const AActor* Start = RootGameMode && Player ? RootGameMode->FindPlayerStart(Player) : nullptr;
	if (!Weather || !Weather->FallenOre || !Start)
	{
		return;
	}

	FRandomStream Random(HashCombine(RootGameState->GetWorldSeed(), RootGameState->GetCurrentDay()));

	// 다시 불러왔을 때 캐릭터나 떨어진 물건 때문에 자리가 바뀌지 않도록 한 번 정한 자리를 저장해 둠
	TArray<FVector> Spots = RootGameState->GetMeteorSpots();
	if (Spots.IsEmpty())
	{
		for (int32 Index = 0; Index < Weather->FallenOreCount; ++Index)
		{
			FVector Location;
			if (FindFallSpot(Random, Start->GetActorLocation(), Spots, Location))
			{
				Spots.Add(Location);
			}
		}
		RootGameState->SetMeteorSpots(Spots);
		Random.Reset();
	}

	for (int32 Index = 0; Index < Spots.Num(); ++Index)
	{
		const float Yaw = Random.FRandRange(0.0f, 360.0f);
		FRootItemStack Stack;
		Stack.Item = Weather->FallenOre;
		Stack.Count = Random.RandRange(1, 2);
		if (RootGameState->IsMeteorMined(Index))
		{
			continue;
		}

		ARootMineral* Meteorite = ARootMineral::SpawnAt(GetWorld(), Stack, FTransform(FRotator(0.0f, Yaw, 0.0f), Spots[Index]));
		if (Meteorite)
		{
			Meteorite->OnMined.AddWeakLambda(RootGameState, [RootGameState, Index]()
			{
				RootGameState->SetMeteorMined(Index);
			});
			Meteorites.Add(Meteorite);
		}
	}

	if (!Meteorites.IsEmpty())
	{
		ARootPlayerController::ShowMessageTo(Player->GetPawn(),
			FText::Format(LOCTEXT("Fallen", "농장에 운석이 {0}개 떨어졌습니다"), FText::AsNumber(Meteorites.Num())));
	}
}

bool ARootMeteorEffect::FindFallSpot(FRandomStream& Random, const FVector& Center, const TArray<FVector>& Spots, FVector& OutLocation) const
{
	const FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(RootMeteorSpot), false);
	FHitResult Floor;
	if (!GetWorld()->LineTraceSingleByObjectType(Floor, Center, Center - FVector(0.0f, 0.0f, 400.0f),
		FCollisionObjectQueryParams(ECC_WorldStatic), QueryParams))
	{
		return false;
	}

	for (int32 Attempt = 0; Attempt < RootFallAttempts; ++Attempt)
	{
		const float Angle = Random.FRandRange(0.0f, 360.0f);
		const float Distance = Random.FRandRange(FallDistanceRange.X, FallDistanceRange.Y);
		const FVector Offset = FRotator(0.0f, Angle, 0.0f).Vector() * Distance;
		const FVector Top = Floor.ImpactPoint + Offset + FVector(0.0f, 0.0f, 1500.0f);

		// 지붕이나 나무에 먼저 닿으면 다른 자리를 찾음
		FHitResult Hit;
		if (!GetWorld()->LineTraceSingleByChannel(Hit, Top, Top - FVector(0.0f, 0.0f, 1700.0f), ECC_Visibility, QueryParams)
			|| FMath::Abs(Hit.ImpactPoint.Z - Floor.ImpactPoint.Z) > RootMeteorMaxStep || Hit.ImpactNormal.Z < 0.9f
			|| Spots.ContainsByPredicate([&Hit](const FVector& Spot) { return FVector::Dist2D(Spot, Hit.ImpactPoint) < RootMeteorSpacing; }))
		{
			continue;
		}

		const FVector BoxCenter = Hit.ImpactPoint + FVector(0.0f, 0.0f, RootMeteorClearance.Z + 15.0f);
		if (!GetWorld()->OverlapAnyTestByObjectType(BoxCenter, FQuat::Identity, FCollisionObjectQueryParams::AllObjects,
			FCollisionShape::MakeBox(RootMeteorClearance), QueryParams))
		{
			OutLocation = Hit.ImpactPoint + FVector(0.0f, 0.0f, RootMineralOriginHeight);
			return true;
		}
	}

	return false;
}

#undef LOCTEXT_NAMESPACE
