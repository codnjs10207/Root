#include "Dungeon/RootMineralDebris.h"

#include "Dungeon/RootMineralBreakData.h"
#include "Effect/RootEmitterComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Materials/MaterialInterface.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	constexpr int32 RootPieceKinds = 3;

	// 바닥에 멈춘 조각이 반쯤 묻히지 않도록 띄우는 높이
	constexpr float RootPieceRestHeight = 4.0f;

	// 때린 쪽 겉면에서 조각이 나오는 자리
	constexpr float RootHitForward = 28.0f;
	constexpr float RootDebrisHitHeight = 36.0f;
}

ARootMineralDebris::ARootMineralDebris()
{
	PrimaryActorTick.bCanEverTick = false;

	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot")));

	for (int32 Index = 0; Index < RootPieceKinds; ++Index)
	{
		URootEmitterComponent* Piece = CreateDefaultSubobject<URootEmitterComponent>(*FString::Printf(TEXT("Piece%d"), Index));
		Piece->SetupAttachment(RootComponent);
		Piece->Settings.Count = 0;
		Pieces.Add(Piece);
	}

	static ConstructorHelpers::FObjectFinder<UStaticMesh> SphereMesh(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	Dust = CreateDefaultSubobject<URootEmitterComponent>(TEXT("Dust"));
	Dust->SetupAttachment(RootComponent);
	Dust->SetStaticMesh(SphereMesh.Object);
}

void ARootMineralDebris::Spawn(UWorld& World, const URootMineralBreakData& Data, const FVector& FloorLocation,
	const FVector& Direction, bool bShattered)
{
	const FTransform Transform(FRotator(0.0f, Direction.Rotation().Yaw, 0.0f), FloorLocation);
	if (ARootMineralDebris* Debris = World.SpawnActorDeferred<ARootMineralDebris>(StaticClass(), Transform, nullptr, nullptr,
		ESpawnActorCollisionHandlingMethod::AlwaysSpawn))
	{
		Debris->Configure(Data, bShattered);
		Debris->FinishSpawning(Transform);
	}
}

void ARootMineralDebris::Configure(const URootMineralBreakData& Data, bool bShattered)
{
	const FVector HitPoint(RootHitForward, 0.0f, RootDebrisHitHeight);
	for (int32 Index = 0; Index < Pieces.Num(); ++Index)
	{
		UStaticMesh* Mesh = Data.PieceMeshes.IsValidIndex(Index) ? Data.PieceMeshes[Index].Get() : nullptr;
		if (!Mesh)
		{
			continue;
		}

		Pieces[Index]->SetStaticMesh(Mesh);
		FRootEmitterSettings& Piece = Pieces[Index]->Settings;
		Piece.Material = Mesh->GetMaterial(0);
		if (Piece.Material)
		{
			// 이미터가 색과 밝기를 덮어쓰므로 광석 재질의 값을 그대로 넘겨 줌
			Piece.Material->GetVectorParameterValue(TEXT("Color"), Piece.Color);
			Piece.Material->GetScalarParameterValue(TEXT("Glow"), Piece.Glow);
		}
		Piece.Count = bShattered ? 8 : 3;
		if (bShattered)
		{
			// 몸통 여기저기에서 위쪽으로 솟아 사방으로 흩어짐
			for (int32 Nozzle = 0; Nozzle < Piece.Count; ++Nozzle)
			{
				const FRotator Outward(FMath::FRandRange(30.0f, 75.0f), 360.0f * Nozzle / Piece.Count, 0.0f);
				const FVector Offset = FRotator(0.0f, Outward.Yaw, 0.0f).Vector() * FMath::FRandRange(6.0f, 26.0f);
				Piece.Nozzles.Add(FTransform(Outward, Offset + FVector(0.0f, 0.0f, FMath::FRandRange(15.0f, 50.0f))));
			}
			Piece.YawSpread = 20.0f;
			Piece.PitchSpread = 12.0f;
		}
		else
		{
			Piece.Nozzles = { FTransform(FRotator(40.0f, 0.0f, 0.0f), HitPoint) };
			Piece.YawSpread = 60.0f;
			Piece.PitchSpread = 25.0f;
		}
		Piece.MinSpeed = 180.0f;
		Piece.MaxSpeed = bShattered ? 430.0f : 340.0f;
		Piece.Life = bShattered ? 1.9f : 1.1f;
		Piece.StartScale = Piece.EndScale = FVector(bShattered ? 0.75f : 0.4f);
		Piece.SpinSpeed = 460.0f;
		Piece.Bounciness = 0.35f;
		Piece.FloorOffset = RootPieceRestHeight;
	}

	FRootEmitterSettings& Puff = Dust->Settings;
	Puff.Count = bShattered ? 14 : 5;
	Puff.Nozzles = { FTransform(FRotator(90.0f, 0.0f, 0.0f), bShattered ? FVector(0.0f, 0.0f, 20.0f) : HitPoint) };
	Puff.MinSpeed = 30.0f;
	Puff.MaxSpeed = bShattered ? 110.0f : 60.0f;
	Puff.YawSpread = 80.0f;
	Puff.PitchSpread = 80.0f;
	Puff.Gravity = -40.0f;
	Puff.Life = bShattered ? 0.8f : 0.5f;
	Puff.StartScale = FVector(0.12f);
	Puff.EndScale = FVector(bShattered ? 0.5f : 0.25f);
	Puff.Color = Data.DustColor;
	// 빛을 받지 않는 재질이라 어두운 던전에서 공처럼 또렷해지지 않도록 옅고 어둡게 함
	Puff.Glow = 0.4f;
	Puff.Opacity = 0.06f;

	SetLifeSpan((bShattered ? 1.9f : 1.1f) + 0.1f);
}

void ARootMineralDebris::BeginPlay()
{
	Super::BeginPlay();

	for (URootEmitterComponent* Piece : Pieces)
	{
		Piece->Burst();
	}
	Dust->Burst();
}
