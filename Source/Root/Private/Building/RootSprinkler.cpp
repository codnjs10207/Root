#include "Building/RootSprinkler.h"

#include "Effect/RootEmitterComponent.h"
#include "Engine/StaticMesh.h"
#include "Farming/RootFarmTile.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	// SM_Sprinkler의 분사구 자리: 높이 105cm의 축에서 양옆으로 두 개씩, 위아래 30도로 뻗음
	constexpr float RootNozzleHeight = 105.0f;
	constexpr float RootNozzleLength = 15.5f;
	constexpr float RootNozzlePitch = 30.0f;
}

ARootSprinkler::ARootSprinkler()
{
	SetBuildingArt(TEXT("SM_Sprinkler"), TEXT("M_Facility"));

	static ConstructorHelpers::FObjectFinder<UStaticMesh> DropMesh(TEXT("/Game/Root/Art/Weather/SM_Weather_Rain.SM_Weather_Rain"));
	Spray = CreateDefaultSubobject<URootEmitterComponent>(TEXT("Spray"));
	Spray->SetupAttachment(SceneRoot);
	Spray->SetRelativeLocation(FVector(0.0f, 0.0f, RootNozzleHeight));
	Spray->SetStaticMesh(DropMesh.Object);

	// 노즐 하나가 좌우로 넓게 퍼뜨려, 넷이 합쳐 둥근 범위를 덮음
	FRootEmitterSettings& Drops = Spray->Settings;
	for (const float Yaw : {-90.0f, 90.0f})
	{
		for (const float Pitch : {-RootNozzlePitch, RootNozzlePitch})
		{
			const FRotator Direction(Pitch, Yaw, 0.0f);
			Drops.Nozzles.Emplace(Direction, Direction.Vector() * RootNozzleLength);
		}
	}
	Drops.Count = 200;
	Drops.MinSpeed = 220.0f;
	Drops.MaxSpeed = 430.0f;
	Drops.YawSpread = 85.0f;
	Drops.PitchSpread = 8.0f;
	Drops.Gravity = 980.0f;
	Drops.Life = 0.9f;
	Drops.StartScale = FVector(1.0f, 1.0f, 0.12f);
	Drops.EndScale = FVector(1.3f, 1.3f, 0.22f);
	Drops.AlignAxis = FVector::UpVector;
	Drops.bStopAtFloor = true;
	Drops.Color = FLinearColor(1.0f, 0.52f, 0.10f);
	Drops.Glow = 0.9f;
	Drops.Opacity = 0.75f;
}

void ARootSprinkler::OnWorkStarted()
{
	Spray->SetEmitting(true);
	GetWorldTimerManager().SetTimer(SprayTimerHandle, this, &ARootSprinkler::StopSpray, SprayDuration, false);
}

void ARootSprinkler::StopSpray()
{
	Spray->SetEmitting(false);
}

void ARootSprinkler::WorkOnTile(ARootFarmTile& Tile)
{
	Tile.WaterIfNeeded();
}
