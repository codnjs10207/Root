#include "Building/RootCabinInterior.h"

#include "Building/RootBuildZone.h"
#include "Building/RootCommunicator.h"
#include "Building/RootDoor.h"
#include "Building/RootFurniture.h"
#include "Building/RootMirror.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Core/RootGameState.h"
#include "Core/RootPlayerState.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Materials/MaterialInstanceDynamic.h"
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

	// 회벽은 벽 조각의 기준면보다 조금 뒤에 있음. 거는 것과 벽지는 그 바로 앞에 둠
	constexpr double RootPlasterDepth = 3.0;

	// 벽지를 바르고 물건을 거는 높이. 아래는 나무 판, 위는 천장 테두리
	constexpr double RootPlasterBottom = 117.0;
	constexpr double RootPlasterTop = 322.0;

	// 창과 문의 절반 너비와 위쪽 끝. Frame은 벽지가 닿는 테두리, Clear는 커튼까지 비워 둘 자리
	constexpr double RootWindowFrameHalfWidth = 54.0;
	constexpr double RootDoorFrameHalfWidth = 58.0;
	constexpr double RootFrameTop = 262.0;
	constexpr double RootWindowClearHalfWidth = 80.0;
	constexpr double RootDoorClearHalfWidth = 72.0;
	constexpr double RootClearTop = 290.0;

	// 구석 기둥에서 띄우는 거리
	constexpr double RootPostClearance = 14.0;
	constexpr double RootWallSnapSize = 10.0;

	// 바닥 무늬를 나무 바닥에서 띄우는 높이(못 머리가 0.7)와 덧씌우는 면의 메시 크기
	constexpr double RootFlooringHeight = 1.0;
	constexpr double RootPlaneSize = 100.0;

	const FName RootPatternParameter(TEXT("Pattern"));
	const FName RootOriginParameter(TEXT("Origin"));
	const FName RootFloorAmountParameter(TEXT("FloorAmount"));
	const FName RootRoughnessParameter(TEXT("Roughness"));

	const TCHAR* RootRoomMeshNames[] =
	{
		TEXT("Floor"), TEXT("Wall"), TEXT("WallPipe"), TEXT("WallWindow"), TEXT("WindowPane"),
		TEXT("WallDoor"), TEXT("Post"), TEXT("Ceiling"), TEXT("Beam"), TEXT("Lamp")
	};

	const FLinearColor RootDayWindowColor(0.75f, 0.88f, 1.0f);
	const FLinearColor RootNightWindowColor(0.25f, 0.35f, 0.7f);
	constexpr float RootDayWindowIntensity = 6000.0f;
	constexpr float RootNightWindowIntensity = 500.0f;

	// 창밖 하늘의 바탕색과 스스로 내는 빛. M_Home3의 Color와 Glow. 방의 등불이 바탕색을 비추므로 밤에는 둘 다 낮춤
	const FName RootSkyColorParameter(TEXT("Color"));
	const FName RootSkyGlowParameter(TEXT("Glow"));
	const FLinearColor RootNightSkyColor(0.01f, 0.015f, 0.04f);
	constexpr float RootDaySkyGlow = 0.7f;
	constexpr float RootNightSkyGlow = 0.01f;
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

	static ConstructorHelpers::FObjectFinder<UStaticMesh> PlaneFinder(TEXT("/Engine/BasicShapes/Plane.Plane"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> SurfaceFinder(
		TEXT("/Game/Root/Art/Props/M_RoomSurface.M_RoomSurface"));
	SurfaceMaterial = SurfaceFinder.Object;
	const auto CreateCover = [this](const TCHAR* Name)
	{
		UInstancedStaticMeshComponent* Cover = CreateDefaultSubobject<UInstancedStaticMeshComponent>(Name);
		Cover->SetupAttachment(SceneRoot);
		Cover->SetStaticMesh(PlaneFinder.Object);
		Cover->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Cover->SetCanEverAffectNavigation(false);
		Cover->SetCastShadow(false);
		Cover->SetVisibility(false);
		return Cover;
	};
	WallCover = CreateCover(TEXT("WallCover"));
	FloorCover = CreateCover(TEXT("FloorCover"));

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
		WindowSky = Pieces[static_cast<int32>(EPiece::WindowPane)]->CreateDynamicMaterialInstance(0);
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

int32 ARootCabinInterior::GetWallTileCount(EWall Wall) const
{
	const FIntPoint Tiles = Stages[Stage].Tiles;
	return Wall == EWall::Back || Wall == EWall::Front ? Tiles.Y : Tiles.X;
}

ARootCabinInterior::EPiece ARootCabinInterior::GetWallPiece(EWall Wall, int32 Index) const
{
	const int32 TileCount = GetWallTileCount(Wall);
	switch (Wall)
	{
	case EWall::Back:
		// 통신기가 서는 뒷벽의 +Y 끝에는 관이 지나는 벽을 둠
		return Index == TileCount - 1 ? EPiece::PipeWall : (Index % 2 == 0 ? EPiece::WindowWall : EPiece::Wall);
	case EWall::Front:
		return Index % 2 == 1 ? EPiece::WindowWall : EPiece::Wall;
	case EWall::Left:
		return Index == TileCount / 2 ? EPiece::WindowWall : EPiece::Wall;
	default:
		return Index == TileCount - 1 ? EPiece::DoorWall : EPiece::Wall;
	}
}

FTransform ARootCabinInterior::GetWallFrame(EWall Wall) const
{
	const FVector2D HalfSize = GetHalfSize();
	switch (Wall)
	{
	case EWall::Back:
		return FTransform(FRotator::ZeroRotator, FVector(-HalfSize.X, 0.0, 0.0));
	case EWall::Front:
		return FTransform(FRotator(0.0f, 180.0f, 0.0f), FVector(HalfSize.X, 0.0, 0.0));
	case EWall::Left:
		return FTransform(FRotator(0.0f, 90.0f, 0.0f), FVector(0.0, -HalfSize.Y, 0.0));
	default:
		return FTransform(FRotator(0.0f, -90.0f, 0.0f), FVector(0.0, HalfSize.Y, 0.0));
	}
}

FTransform ARootCabinInterior::GetWallPieceTransform(EWall Wall, int32 Index) const
{
	// 번호는 X나 Y가 작은 쪽부터 셈
	FTransform Piece = GetWallFrame(Wall);
	const double Offset = (Index + 0.5 - GetWallTileCount(Wall) * 0.5) * RootRoomTileSize;
	const bool bAlongY = Wall == EWall::Back || Wall == EWall::Front;
	Piece.AddToTranslation(bAlongY ? FVector(0.0, Offset, 0.0) : FVector(Offset, 0.0, 0.0));
	return Piece;
}

void ARootCabinInterior::CoverWallPiece(EPiece Piece, const FTransform& PieceTransform)
{
	const auto AddStrip = [this, &PieceTransform](double MinY, double MaxY, double MinZ)
	{
		const FTransform Strip(FRotationMatrix::MakeFromZX(FVector::ForwardVector, FVector::UpVector).ToQuat(),
			FVector(-RootPlasterDepth, (MinY + MaxY) * 0.5, (MinZ + RootPlasterTop) * 0.5),
			FVector((RootPlasterTop - MinZ) / RootPlaneSize, (MaxY - MinY) / RootPlaneSize, 1.0));
		WallCover->AddInstance(Strip * PieceTransform);
	};

	const double HalfTile = RootRoomTileSize * 0.5;
	if (Piece != EPiece::WindowWall && Piece != EPiece::DoorWall)
	{
		AddStrip(-HalfTile, HalfTile, RootPlasterBottom);
		return;
	}

	// 창과 문은 옆과 위의 회벽만 덮음
	const double Frame = Piece == EPiece::WindowWall ? RootWindowFrameHalfWidth : RootDoorFrameHalfWidth;
	AddStrip(-HalfTile, -Frame, RootPlasterBottom);
	AddStrip(Frame, HalfTile, RootPlasterBottom);
	AddStrip(-Frame, Frame, RootFrameTop);
}

void ARootCabinInterior::BuildRoom()
{
	WallCover->ClearInstances();
	FloorCover->ClearInstances();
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
			FloorCover->AddInstance(FTransform(FQuat::Identity, FVector(GetTileX(X), GetTileY(Y), RootFlooringHeight),
				FVector(RootRoomTileSize / RootPlaneSize)));
			AddPiece(EPiece::Ceiling, FVector(GetTileX(X), GetTileY(Y), 0.0), 0.0f);
			if (X > 0)
			{
				AddPiece(EPiece::Beam, FVector(-HalfSize.X + X * RootRoomTileSize, GetTileY(Y), 0.0), 0.0f);
			}
		}
	}

	for (uint8 WallIndex = 0; WallIndex < static_cast<uint8>(EWall::Count); ++WallIndex)
	{
		const EWall Wall = static_cast<EWall>(WallIndex);
		for (int32 Index = 0; Index < GetWallTileCount(Wall); ++Index)
		{
			const EPiece Piece = GetWallPiece(Wall, Index);
			const FTransform PieceTransform = GetWallPieceTransform(Wall, Index);
			AddPiece(Piece, PieceTransform.GetLocation(), static_cast<float>(PieceTransform.Rotator().Yaw));
			CoverWallPiece(Piece, PieceTransform);
		}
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
	// 벽에 건 것의 원점은 회벽 위에 있으므로 벽 두께만큼 넓게 잡음
	BuildZone->SetIndoorArea(FVector(HalfSize + FVector2D(RootPlasterDepth * 2.0), RootRoomHeight * 0.5 + 20.0));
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
	RehangWallItems(User);
	return true;
}

bool ARootCabinInterior::FindWallMount(const FVector& Point, const FVector& Normal, const FBox& Bounds, FTransform& OutPlacement) const
{
	const FVector LocalNormal = GetActorTransform().InverseTransformVectorNoScale(Normal);
	EWall Wall = LocalNormal.Y > 0.0 ? EWall::Left : EWall::Right;
	if (FMath::Abs(LocalNormal.X) > FMath::Abs(LocalNormal.Y))
	{
		Wall = LocalNormal.X > 0.0 ? EWall::Back : EWall::Front;
	}

	// 벽지가 있는 높이와 두 기둥 사이를 벗어나지 않게 함
	const FTransform Frame = GetWallFrame(Wall);
	const FVector OnWall = Frame.InverseTransformPosition(GetActorTransform().InverseTransformPosition(Point));
	const double HalfWidth = GetWallTileCount(Wall) * RootRoomTileSize * 0.5 - RootPostClearance;
	const double Along = FMath::Clamp(FMath::GridSnap(OnWall.Y, RootWallSnapSize), -HalfWidth - Bounds.Min.Y, HalfWidth - Bounds.Max.Y);
	const double Height = FMath::Clamp(FMath::GridSnap(OnWall.Z, RootWallSnapSize),
		RootPlasterBottom - Bounds.Min.Z, RootPlasterTop - Bounds.Max.Z);
	OutPlacement = FTransform(FVector(-RootPlasterDepth, Along, Height)) * Frame * GetActorTransform();

	for (int32 Index = 0; Index < GetWallTileCount(Wall); ++Index)
	{
		const EPiece Piece = GetWallPiece(Wall, Index);
		if (Piece == EPiece::Wall)
		{
			continue;
		}

		double ClearHalfWidth = RootRoomTileSize * 0.5;
		if (Piece != EPiece::PipeWall)
		{
			ClearHalfWidth = Piece == EPiece::WindowWall ? RootWindowClearHalfWidth : RootDoorClearHalfWidth;
		}
		const double Center = Frame.InverseTransformPosition(GetWallPieceTransform(Wall, Index).GetLocation()).Y;
		if (Along + Bounds.Max.Y > Center - ClearHalfWidth && Along + Bounds.Min.Y < Center + ClearHalfWidth
			&& Height + Bounds.Min.Z < RootClearTop)
		{
			return false;
		}
	}
	return true;
}

void ARootCabinInterior::RehangWallItems(ARootPlayerState& User)
{
	for (ARootFurniture* Item : TActorRange<ARootFurniture>(GetWorld()))
	{
		URootBuildableData* Data = Item->GetData();
		if (!Data || !Data->IsWallItem() || !Data->Mesh)
		{
			continue;
		}

		FTransform Placement;
		if (FindWallMount(Item->GetActorLocation(), Item->GetActorForwardVector(), Data->Mesh->GetBoundingBox(), Placement))
		{
			Item->SetActorTransform(Placement);
		}
		else
		{
			User.AddFurniture(Data, 1);
			Item->Destroy();
		}
	}
}

URootBuildableData* ARootCabinInterior::GetSurface(ERootRoomSurface Surface) const
{
	return Surface == ERootRoomSurface::Wallpaper ? Wallpaper : Flooring;
}

URootBuildableData* ARootCabinInterior::SetSurface(ERootRoomSurface Surface, URootBuildableData* NewData)
{
	URootBuildableData* Previous = GetSurface(Surface);
	if (Surface == ERootRoomSurface::Wallpaper)
	{
		Wallpaper = NewData;
		CoverWith(*WallCover, NewData);
	}
	else
	{
		Flooring = NewData;
		CoverWith(*FloorCover, NewData);
	}
	return Previous;
}

void ARootCabinInterior::CoverWith(UInstancedStaticMeshComponent& Cover, const URootBuildableData* Data)
{
	Cover.SetVisibility(Data && SurfaceMaterial);
	if (!Data || !SurfaceMaterial)
	{
		return;
	}

	UMaterialInstanceDynamic* Material = UMaterialInstanceDynamic::Create(SurfaceMaterial, this);
	Material->SetTextureParameterValue(RootPatternParameter, Data->SurfaceTexture);
	Material->SetVectorParameterValue(RootOriginParameter, FLinearColor(GetActorLocation()));
	Material->SetScalarParameterValue(RootFloorAmountParameter, Data->Surface == ERootRoomSurface::Flooring ? 1.0f : 0.0f);
	Material->SetScalarParameterValue(RootRoughnessParameter, Data->SurfaceRoughness);
	Cover.SetMaterial(0, Material);
}

void ARootCabinInterior::HandleNightChanged(bool bNewNight)
{
	WindowLight->SetLightColor(bNewNight ? RootNightWindowColor : RootDayWindowColor);
	WindowLight->SetIntensity(bNewNight ? RootNightWindowIntensity : RootDayWindowIntensity);
	if (WindowSky)
	{
		WindowSky->SetVectorParameterValue(RootSkyColorParameter, bNewNight ? RootNightSkyColor : FLinearColor::White);
		WindowSky->SetScalarParameterValue(RootSkyGlowParameter, bNewNight ? RootNightSkyGlow : RootDaySkyGlow);
	}
}

#undef LOCTEXT_NAMESPACE
