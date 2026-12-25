#include "Building/RootCabinInterior.h"

#include "Building/RootBuildZone.h"
#include "Building/RootCommunicator.h"
#include "Building/RootDoor.h"
#include "Building/RootMirror.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Core/RootGameState.h"
#include "Core/RootPlayerState.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Materials/MaterialInterface.h"
#include "UObject/ConstructorHelpers.h"

#define LOCTEXT_NAMESPACE "RootCabinInterior"

namespace
{
	constexpr float RootIndoorStandDistance = 260.0f;
	constexpr double RootRoomTileSize = 200.0;
	constexpr double RootRoomHeight = 340.0;

	// 통신기의 가운데가 구석에서 떨어진 거리. X는 뒷벽, Y는 옆벽에서 잼
	const FVector2D RootCommunicatorOffset(70.0, 112.0);

	// 거울의 가운데가 앞벽(X)과 옆벽(Y)에서 떨어진 거리
	const FVector2D RootMirrorOffset(35.0, 100.0);

	const TCHAR* RootRoomMeshNames[] =
	{
		TEXT("Floor"), TEXT("Wall"), TEXT("WallPipe"), TEXT("WallWindow"), TEXT("WindowPane"),
		TEXT("WallDoor"), TEXT("Post"), TEXT("Ceiling"), TEXT("Beam"), TEXT("Lamp")
	};

	const FLinearColor RootDayWindowColor(0.75f, 0.88f, 1.0f);
	const FLinearColor RootNightWindowColor(0.25f, 0.35f, 0.7f);
	constexpr float RootDayWindowIntensity = 6000.0f;
	constexpr float RootNightWindowIntensity = 500.0f;
}

ARootCabinInterior::ARootCabinInterior()
{
	PrimaryActorTick.bCanEverTick = false;

	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	SetRootComponent(SceneRoot);

	static_assert(UE_ARRAY_COUNT(RootRoomMeshNames) == static_cast<int32>(EPiece::Count));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> MaterialFinder(TEXT("/Game/Root/Art/Props/M_Home3.M_Home3"));
	for (const TCHAR* Name : RootRoomMeshNames)
	{
		const FString Path = FString::Printf(TEXT("/Game/Root/Art/Props/SM_Room%s.SM_Room%s"), Name, Name);
		const ConstructorHelpers::FObjectFinder<UStaticMesh> MeshFinder(*Path);

		UInstancedStaticMeshComponent* Piece = CreateDefaultSubobject<UInstancedStaticMeshComponent>(Name);
		Piece->SetupAttachment(SceneRoot);
		Piece->SetStaticMesh(MeshFinder.Object);
		Piece->SetMaterial(0, MaterialFinder.Object);
		Piece->SetCollisionProfileName(TEXT("BlockAll"));
		Pieces.Add(Piece);
	}
	// 머리 위의 등은 카메라를 막지 않음
	Pieces[static_cast<int32>(EPiece::Lamp)]->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	for (int32 Index = 0; Index < MaxLampCount; ++Index)
	{
		UPointLightComponent* Light = CreateDefaultSubobject<UPointLightComponent>(*FString::Printf(TEXT("LampLight%d"), Index));
		Light->SetupAttachment(SceneRoot);
		Light->SetLightColor(FLinearColor(1.0f, 0.68f, 0.36f));
		Light->SetIntensity(9000.0f);
		Light->SetAttenuationRadius(900.0f);
		Light->SetSourceRadius(20.0f);
		LampLights.Add(Light);
	}

	WindowLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("WindowLight"));
	WindowLight->SetupAttachment(SceneRoot);
	WindowLight->SetAttenuationRadius(700.0f);
	WindowLight->SetCastShadows(false);

	Stages.SetNum(3);
	Stages[1].Tiles = FIntPoint(4, 5);
	Stages[1].Coins = 1500;
	Stages[2].Tiles = FIntPoint(5, 7);
	Stages[2].Coins = 5000;
}

ARootCabinInterior* ARootCabinInterior::Find(const UWorld* World)
{
	TActorIterator<ARootCabinInterior> Interior(World);
	return Interior ? *Interior : nullptr;
}

FVector2D ARootCabinInterior::GetHalfSize() const
{
	return FVector2D(Stages[Stage].Tiles) * RootRoomTileSize * 0.5;
}

bool ARootCabinInterior::Contains(const AActor& Target) const
{
	const FVector Location = GetActorTransform().InverseTransformPosition(Target.GetActorLocation());
	const FVector2D HalfSize = GetHalfSize();
	return FMath::Abs(Location.X) <= HalfSize.X && FMath::Abs(Location.Y) <= HalfSize.Y
		&& Location.Z >= -50.0 && Location.Z <= RootRoomHeight;
}

void ARootCabinInterior::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);

	BuildRoom();
}

void ARootCabinInterior::BeginPlay()
{
	Super::BeginPlay();

	Door = ARootDoor::Spawn(*this, FTransform::Identity, LOCTEXT("Leave", "밖으로 나가기"));
	Door->SetStandDistance(RootIndoorStandDistance);

	FActorSpawnParameters SpawnParameters;
	SpawnParameters.Owner = this;
	SpawnParameters.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	Communicator = GetWorld()->SpawnActor<ARootCommunicator>(ARootCommunicator::StaticClass(), GetActorTransform(), SpawnParameters);
	Mirror = GetWorld()->SpawnActor<ARootMirror>(ARootMirror::StaticClass(), GetActorTransform(), SpawnParameters);
	BuildZone = GetWorld()->SpawnActor<ARootBuildZone>(ARootBuildZone::StaticClass(), GetActorTransform(), SpawnParameters);
	BuildRoom();
	PlaceFixtures();

	if (ARootGameState* RootGameState = GetWorld()->GetGameState<ARootGameState>())
	{
		RootGameState->OnNightChanged.AddDynamic(this, &ARootCabinInterior::HandleNightChanged);
		HandleNightChanged(RootGameState->IsNight());
	}
}

void ARootCabinInterior::AddPiece(EPiece Piece, const FVector& Location, float Yaw)
{
	Pieces[static_cast<int32>(Piece)]->AddInstance(FTransform(FRotator(0.0f, Yaw, 0.0f), Location));
	if (Piece == EPiece::WindowWall)
	{
		AddPiece(EPiece::WindowPane, Location, Yaw);
	}
}

void ARootCabinInterior::BuildRoom()
{
	for (UInstancedStaticMeshComponent* Piece : Pieces)
	{
		Piece->ClearInstances();
	}

	const FIntPoint Tiles = Stages[Stage].Tiles;
	const FVector2D HalfSize = GetHalfSize();
	const auto GetTileX = [&HalfSize](int32 Index) { return -HalfSize.X + (Index + 0.5) * RootRoomTileSize; };
	const auto GetTileY = [&HalfSize](int32 Index) { return -HalfSize.Y + (Index + 0.5) * RootRoomTileSize; };

	for (int32 X = 0; X < Tiles.X; ++X)
	{
		for (int32 Y = 0; Y < Tiles.Y; ++Y)
		{
			AddPiece(EPiece::Floor, FVector(GetTileX(X), GetTileY(Y), 0.0), 0.0f);
			AddPiece(EPiece::Ceiling, FVector(GetTileX(X), GetTileY(Y), 0.0), 0.0f);
			if (X > 0)
			{
				AddPiece(EPiece::Beam, FVector(-HalfSize.X + X * RootRoomTileSize, GetTileY(Y), 0.0), 0.0f);
			}
		}
	}

	// 벽 조각은 +X가 방 안쪽. 통신기가 서는 뒷벽의 +Y 끝에는 관이 지나는 벽을 둠
	for (int32 Y = 0; Y < Tiles.Y; ++Y)
	{
		const EPiece BackPiece = Y == Tiles.Y - 1 ? EPiece::PipeWall : (Y % 2 == 0 ? EPiece::WindowWall : EPiece::Wall);
		AddPiece(BackPiece, FVector(-HalfSize.X, GetTileY(Y), 0.0), 0.0f);
		AddPiece(Y % 2 == 1 ? EPiece::WindowWall : EPiece::Wall, FVector(HalfSize.X, GetTileY(Y), 0.0), 180.0f);
	}
	for (int32 X = 0; X < Tiles.X; ++X)
	{
		AddPiece(X == Tiles.X / 2 ? EPiece::WindowWall : EPiece::Wall, FVector(GetTileX(X), -HalfSize.Y, 0.0), 90.0f);
		AddPiece(X == Tiles.X - 1 ? EPiece::DoorWall : EPiece::Wall, FVector(GetTileX(X), HalfSize.Y, 0.0), -90.0f);
	}
	for (const double X : { -HalfSize.X, HalfSize.X })
	{
		for (const double Y : { -HalfSize.Y, HalfSize.Y })
		{
			AddPiece(EPiece::Post, FVector(X, Y, 0.0), 0.0f);
		}
	}

	// 등은 넓어질 때마다 하나씩 늘어남
	const int32 LampCount = FMath::Min(Stage + 1, MaxLampCount);
	for (int32 Index = 0; Index < MaxLampCount; ++Index)
	{
		const bool bUsed = Index < LampCount;
		LampLights[Index]->SetVisibility(bUsed);
		if (bUsed)
		{
			const double Y = -HalfSize.Y + (Index + 0.5) * HalfSize.Y * 2.0 / LampCount;
			AddPiece(EPiece::Lamp, FVector(0.0, Y, RootRoomHeight - 10.0), 0.0f);
			LampLights[Index]->SetRelativeLocation(FVector(0.0, Y, 225.0));
		}
	}
	WindowLight->SetRelativeLocation(FVector(GetTileX(Tiles.X / 2), -HalfSize.Y + 70.0, 190.0));
}

void ARootCabinInterior::PlaceFixtures()
{
	const FVector2D HalfSize = GetHalfSize();
	const FTransform& Origin = GetActorTransform();

	Door->SetActorTransform(FTransform(FRotator(0.0f, -90.0f, 0.0f),
		FVector(HalfSize.X - RootRoomTileSize * 0.5, HalfSize.Y - 20.0, 110.0)) * Origin);
	Communicator->SetActorTransform(FTransform(
		FVector(-HalfSize.X + RootCommunicatorOffset.X, HalfSize.Y - RootCommunicatorOffset.Y, 0.0)) * Origin);

	SetMirrorPlacement(GetDefaultMirrorPlacement());

	BuildZone->SetActorTransform(FTransform(FVector(0.0, 0.0, RootRoomHeight * 0.5)) * Origin);
	BuildZone->SetIndoorArea(FVector(HalfSize, RootRoomHeight * 0.5 + 20.0));
}

FTransform ARootCabinInterior::GetDefaultMirrorPlacement() const
{
	// 앞벽의 -Y 끝, 창이 없는 벽에 기대어 방 안쪽을 봄
	const FVector2D HalfSize = GetHalfSize();
	return FTransform(FRotator(0.0f, 180.0f, 0.0f),
		FVector(HalfSize.X - RootMirrorOffset.X, -HalfSize.Y + RootMirrorOffset.Y, 0.0));
}

bool ARootCabinInterior::IsMirrorMoved() const
{
	return Mirror && !GetMirrorPlacement().Equals(GetDefaultMirrorPlacement(), 1.0);
}

FTransform ARootCabinInterior::GetMirrorPlacement() const
{
	return Mirror ? Mirror->GetActorTransform().GetRelativeTransform(GetActorTransform()) : FTransform::Identity;
}

void ARootCabinInterior::SetMirrorPlacement(const FTransform& Placement)
{
	Mirror->SetActorTransform(Placement * GetActorTransform());
}

void ARootCabinInterior::RestoreStage(int32 SavedStage)
{
	Stage = FMath::Clamp(SavedStage, 0, Stages.Num() - 1);
	BuildRoom();
	PlaceFixtures();
}

bool ARootCabinInterior::CanUpgrade(const ARootPlayerState& User) const
{
	const FRootCabinStage* NextStage = GetNextStage();
	return NextStage && User.GetCoins() >= NextStage->Coins && User.GetInventory()->HasItems(NextStage->Cost);
}

bool ARootCabinInterior::Upgrade(ARootPlayerState& User)
{
	if (!CanUpgrade(User))
	{
		return false;
	}

	User.GetInventory()->RemoveItems(GetNextStage()->Cost);
	User.SpendCoins(GetNextStage()->Coins);

	const bool bMirrorMoved = IsMirrorMoved();
	const FTransform MirrorPlacement = GetMirrorPlacement();
	RestoreStage(Stage + 1);
	if (bMirrorMoved)
	{
		SetMirrorPlacement(MirrorPlacement);
	}
	return true;
}

void ARootCabinInterior::HandleNightChanged(bool bNewNight)
{
	WindowLight->SetLightColor(bNewNight ? RootNightWindowColor : RootDayWindowColor);
	WindowLight->SetIntensity(bNewNight ? RootNightWindowIntensity : RootDayWindowIntensity);
}

#undef LOCTEXT_NAMESPACE
