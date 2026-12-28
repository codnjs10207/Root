#include "Dungeon/RootHeartRoom.h"

#include "Achievement/RootAchievements.h"
#include "Combat/RootBoilerBoss.h"
#include "Components/BoxComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/PostProcessComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Effect/RootEffect.h"
#include "Engine/StaticMesh.h"
#include "Engine/TextureCube.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInterface.h"
#include "TimerManager.h"
#include "UObject/ConstructorHelpers.h"

// 다른 파일의 이름과 겹치지 않도록 이름을 붙인 네임스페이스 사용
namespace RootHeartLayout
{
	constexpr float HalfSize = 1600.0f;
	constexpr float Height = 1400.0f;
	constexpr float ModuleSize = 400.0f;
	constexpr float WallHeight = 700.0f;
	constexpr float WallDepth = 40.0f;

	// 가운데 섬의 끝과 쇳물 바깥쪽 끝
	constexpr float IslandHalfSize = 400.0f;
	constexpr float LavaHalfSize = 800.0f;
	constexpr float LavaHeight = -110.0f;

	// 벽에 달린 톱니바퀴의 자리. 앞의 셋은 -X 벽, 나머지는 -Y 벽
	struct FGearSpot
	{
		FVector Location;
		bool bLarge;
	};
	const FGearSpot GearSpots[] =
	{
		{ FVector(-1520.0, -330.0, 760.0), true }, { FVector(-1520.0, 38.0, 700.0), false }, { FVector(-1500.0, -640.0, 1010.0), false },
		{ FVector(420.0, -1510.0, 800.0), true }, { FVector(60.0, -1500.0, 930.0), false }
	};
	constexpr int32 SideWallGearCount = 3;
}

ARootHeartRoom::ARootHeartRoom()
{
	using namespace RootHeartLayout;

	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false;

	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	SceneRoot->SetMobility(EComponentMobility::Static);
	SetRootComponent(SceneRoot);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMesh(TEXT("/Engine/BasicShapes/Cube.Cube"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> PlaneMesh(TEXT("/Engine/BasicShapes/Plane.Plane"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> PlainWallMesh(TEXT("/Game/Root/Art/Dungeon/SM_Dungeon_WallA.SM_Dungeon_WallA"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> GearWallMesh(TEXT("/Game/Root/Art/Dungeon/SM_Dungeon_WallB.SM_Dungeon_WallB"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> PlainFloorMesh(TEXT("/Game/Root/Art/Dungeon/SM_Dungeon_FloorA.SM_Dungeon_FloorA"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> GrateFloorMesh(TEXT("/Game/Root/Art/Dungeon/SM_Dungeon_FloorB.SM_Dungeon_FloorB"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CeilingMesh(TEXT("/Game/Root/Art/Dungeon/SM_Dungeon_Ceiling.SM_Dungeon_Ceiling"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> PillarMesh(TEXT("/Game/Root/Art/Dungeon/SM_Dungeon_Pillar.SM_Dungeon_Pillar"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> GearPileMesh(TEXT("/Game/Root/Art/Dungeon/SM_Dungeon_GearPile.SM_Dungeon_GearPile"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> PipeMesh(TEXT("/Game/Root/Art/Dungeon/SM_Dungeon_BigPipe.SM_Dungeon_BigPipe"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> DrumMesh(TEXT("/Game/Root/Art/Dungeon/SM_Dungeon_Drum.SM_Dungeon_Drum"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CoreMesh(TEXT("/Game/Root/Art/Dungeon/SM_HeartCore.SM_HeartCore"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> BridgeMesh(TEXT("/Game/Root/Art/Dungeon/SM_HeartBridge.SM_HeartBridge"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> LargeGearMesh(TEXT("/Game/Root/Art/Dungeon/SM_BigGearA.SM_BigGearA"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> SmallGearMesh(TEXT("/Game/Root/Art/Dungeon/SM_BigGearB.SM_BigGearB"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> LavaMaterial(TEXT("/Game/Root/Art/Dungeon/M_Lava.M_Lava"));

	Blockers = CreatePart(TEXT("Blockers"), CubeMesh.Object);
	Blockers->SetCollisionProfileName(TEXT("BlockAll"));
	Blockers->SetCanEverAffectNavigation(true);
	Blockers->SetVisibility(false);
	Blockers->SetCastShadow(false);

	PlainWalls = CreatePart(TEXT("PlainWalls"), PlainWallMesh.Object);
	GearWalls = CreatePart(TEXT("GearWalls"), GearWallMesh.Object);
	PlainFloors = CreatePart(TEXT("PlainFloors"), PlainFloorMesh.Object);
	GrateFloors = CreatePart(TEXT("GrateFloors"), GrateFloorMesh.Object);
	Ceilings = CreatePart(TEXT("Ceilings"), CeilingMesh.Object);
	Pillars = CreatePart(TEXT("Pillars"), PillarMesh.Object);
	GearPiles = CreatePart(TEXT("GearPiles"), GearPileMesh.Object);
	Pipes = CreatePart(TEXT("Pipes"), PipeMesh.Object);
	Drums = CreatePart(TEXT("Drums"), DrumMesh.Object);

	// 다리에는 길을 만들지 않아서, 몸집이 큰 보스가 난간에 끼지 않고 섬은 숨을 돌리는 자리가 됨
	Bridges = CreatePart(TEXT("Bridges"), BridgeMesh.Object);
	Bridges->SetCollisionProfileName(TEXT("BlockAll"));

	const auto CreateMesh = [this](FName Name, UStaticMesh* PartMesh)
	{
		UStaticMeshComponent* Part = CreateDefaultSubobject<UStaticMeshComponent>(Name);
		Part->SetupAttachment(SceneRoot);
		Part->SetStaticMesh(PartMesh);
		Part->SetCollisionProfileName(TEXT("NoCollision"));
		Part->SetCanEverAffectNavigation(false);
		return Part;
	};
	Core = CreateMesh(TEXT("Core"), CoreMesh.Object);
	Core->SetMobility(EComponentMobility::Static);
	Core->SetCollisionProfileName(TEXT("BlockAll"));

	Lava = CreateMesh(TEXT("Lava"), PlaneMesh.Object);
	Lava->SetMaterial(0, LavaMaterial.Object);
	Lava->SetMobility(EComponentMobility::Static);
	Lava->SetRelativeLocation(FVector(0.0f, 0.0f, LavaHeight));
	Lava->SetRelativeScale3D(FVector(LavaHalfSize * 2.0f / 100.0f, LavaHalfSize * 2.0f / 100.0f, 1.0f));
	Lava->SetCastShadow(false);

	for (int32 Index = 0; Index < UE_ARRAY_COUNT(GearSpots); ++Index)
	{
		const FGearSpot& Spot = GearSpots[Index];
		UStaticMeshComponent* Gear = CreateMesh(*FString::Printf(TEXT("Gear%d"), Index),
			Spot.bLarge ? LargeGearMesh.Object : SmallGearMesh.Object);

		// 누워 있는 톱니바퀴를 앞면이 방을 보도록 벽에 맞춰 세움
		Gear->SetRelativeLocationAndRotation(Spot.Location,
			Index < SideWallGearCount ? FRotator(-90.0f, 0.0f, 0.0f) : FRotator(0.0f, 0.0f, 90.0f));
		Gears.Add(Gear);
	}

	const auto CreateLight = [this](FName Name, const FVector& Location, const FLinearColor& Color, float Radius)
	{
		UPointLightComponent* Light = CreateDefaultSubobject<UPointLightComponent>(Name);
		Light->SetupAttachment(SceneRoot);
		Light->SetRelativeLocation(Location);
		Light->SetIntensityUnits(ELightUnits::Candelas);
		Light->SetLightColor(Color);
		Light->SetAttenuationRadius(Radius);
		Light->SetSourceRadius(20.0f);
		Light->SetCastShadows(false);
		// 던전처럼 화면이 뿌옇게 되지 않도록 산란을 줄임
		Light->SetVolumetricScatteringIntensity(0.15f);
		return Light;
	};
	FillLights.Add(CreateLight(TEXT("FillLight0"), FVector(-800.0f, 500.0f, 1000.0f), FLinearColor(0.90f, 0.93f, 1.0f), 3200.0f));
	FillLights.Add(CreateLight(TEXT("FillLight1"), FVector(800.0f, -500.0f, 1000.0f), FLinearColor(0.90f, 0.93f, 1.0f), 3200.0f));
	FillLights[0]->SetCastShadows(true);
	FillLights[1]->SetCastShadows(true);

	int32 LightIndex = 0;
	for (const FVector& Location : { FVector(600.0f, 600.0f, 60.0f), FVector(-600.0f, 600.0f, 60.0f), FVector(600.0f, -600.0f, 60.0f), FVector(-600.0f, -600.0f, 60.0f) })
	{
		LavaLights.Add(CreateLight(*FString::Printf(TEXT("LavaLight%d"), LightIndex++), Location, FLinearColor(1.0f, 0.33f, 0.08f), 1500.0f));
	}
	HeartLight = CreateLight(TEXT("HeartLight"), FVector(0.0f, 0.0f, 480.0f), FLinearColor(1.0f, 0.62f, 0.30f), 2200.0f);

	LavaArea = CreateDefaultSubobject<UBoxComponent>(TEXT("LavaArea"));
	LavaArea->SetupAttachment(SceneRoot);
	LavaArea->SetRelativeLocation(FVector(0.0f, 0.0f, LavaHeight - 40.0f));
	LavaArea->SetBoxExtent(FVector(LavaHalfSize, LavaHalfSize, 50.0f));
	LavaArea->SetCollisionProfileName(TEXT("OverlapAllDynamic"));
	LavaArea->SetCanEverAffectNavigation(false);

	// 후처리 컴포넌트는 부모 상자 안에서만 적용됨. 거리 계산에 필요하므로 충돌은 켜고 모든 채널을 무시
	RoomBounds = CreateDefaultSubobject<UBoxComponent>(TEXT("RoomBounds"));
	RoomBounds->SetupAttachment(SceneRoot);
	RoomBounds->SetMobility(EComponentMobility::Static);
	RoomBounds->SetRelativeLocation(FVector(0.0f, 0.0f, Height * 0.5f - 100.0f));
	RoomBounds->SetBoxExtent(FVector(HalfSize + 90.0f, HalfSize + 90.0f, Height * 0.5f + 150.0f));
	RoomBounds->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	RoomBounds->SetCollisionResponseToAllChannels(ECR_Ignore);
	RoomBounds->SetGenerateOverlapEvents(false);
	RoomBounds->SetCanEverAffectNavigation(false);

	Exposure = CreateDefaultSubobject<UPostProcessComponent>(TEXT("Exposure"));
	Exposure->SetupAttachment(RoomBounds);
	Exposure->bUnbound = false;
	Exposure->BlendRadius = 0.0f;
	Exposure->Priority = 10.0f;
	static ConstructorHelpers::FObjectFinder<UTextureCube> AmbientCube(TEXT("/Engine/EngineResources/GrayTextureCube.GrayTextureCube"));
	Exposure->Settings.AmbientCubemap = AmbientCube.Object;
}

UInstancedStaticMeshComponent* ARootHeartRoom::CreatePart(FName Name, UStaticMesh* PartMesh)
{
	UInstancedStaticMeshComponent* Part = CreateDefaultSubobject<UInstancedStaticMeshComponent>(Name);
	Part->SetupAttachment(SceneRoot);
	Part->SetMobility(EComponentMobility::Static);
	Part->SetStaticMesh(PartMesh);
	Part->SetCollisionProfileName(TEXT("NoCollision"));
	Part->SetCanEverAffectNavigation(false);
	return Part;
}

void ARootHeartRoom::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);

	for (UInstancedStaticMeshComponent* Part : { Blockers.Get(), PlainWalls.Get(), GearWalls.Get(), PlainFloors.Get(), GrateFloors.Get(),
		Ceilings.Get(), Pillars.Get(), GearPiles.Get(), Pipes.Get(), Drums.Get(), Bridges.Get() })
	{
		Part->ClearInstances();
	}
	PlaceShell();

	for (UPointLightComponent* Light : FillLights)
	{
		Light->SetIntensity(FillIntensity);
	}
	for (UPointLightComponent* Light : LavaLights)
	{
		Light->SetIntensity(LavaIntensity);
	}
	HeartLight->SetIntensity(0.0f);

	// 던전과 같은 밝기로 보이도록 노출을 고정
	FPostProcessSettings& Settings = Exposure->Settings;
	Settings.bOverride_AutoExposureMethod = true;
	Settings.AutoExposureMethod = AEM_Manual;
	Settings.bOverride_AutoExposureApplyPhysicalCameraExposure = true;
	Settings.AutoExposureApplyPhysicalCameraExposure = false;
	Settings.bOverride_AutoExposureBias = true;
	Settings.AutoExposureBias = FMath::Log2(Brightness);

	// 벽에서 튕긴 빛을 대신하는 주변광
	Settings.bOverride_AmbientCubemapIntensity = true;
	Settings.AmbientCubemapIntensity = 0.6f;
	Settings.bOverride_AmbientCubemapTint = true;
	Settings.AmbientCubemapTint = FLinearColor(1.0f, 0.92f, 0.84f);
	Settings.bOverride_AmbientOcclusionIntensity = true;
	Settings.AmbientOcclusionIntensity = 1.0f;
	Settings.bOverride_AmbientOcclusionRadius = true;
	Settings.AmbientOcclusionRadius = 120.0f;
}

void ARootHeartRoom::PlaceShell()
{
	using namespace RootHeartLayout;

	const int32 Count = FMath::RoundToInt(HalfSize * 2.0f / ModuleSize);
	for (int32 X = 0; X < Count; ++X)
	{
		const float CenterX = -HalfSize + ModuleSize * (X + 0.5f);
		for (int32 Y = 0; Y < Count; ++Y)
		{
			const float CenterY = -HalfSize + ModuleSize * (Y + 0.5f);
			Ceilings->AddInstance(FTransform(FVector(CenterX, CenterY, Height)));

			// 섬과 바깥 둘레에만 바닥을 깖
			const float Ring = FMath::Max(FMath::Abs(CenterX), FMath::Abs(CenterY));
			if (Ring < IslandHalfSize || Ring > LavaHalfSize)
			{
				UInstancedStaticMeshComponent* Floor = (X * 3 + Y) % 5 == 0 ? GrateFloors : PlainFloors;
				const float Yaw = 90.0f * ((X * 3 + Y * 7 + X * Y) % 4);
				Floor->AddInstance(FTransform(FRotator(0.0f, Yaw, 0.0f), FVector(CenterX, CenterY, 0.0f)));
			}
		}

		// 두 층으로 쌓은 벽
		for (int32 Story = 0; Story < 2; ++Story)
		{
			const float Z = WallHeight * Story;
			UInstancedStaticMeshComponent* Wall = (X + Story) % 3 == 0 ? GearWalls : PlainWalls;
			Wall->AddInstance(FTransform(FRotator(0.0f, 0.0f, 0.0f), FVector(-HalfSize, CenterX, Z)));
			Wall->AddInstance(FTransform(FRotator(0.0f, 180.0f, 0.0f), FVector(HalfSize, CenterX, Z)));
			Wall->AddInstance(FTransform(FRotator(0.0f, 90.0f, 0.0f), FVector(CenterX, -HalfSize, Z)));
			Wall->AddInstance(FTransform(FRotator(0.0f, -90.0f, 0.0f), FVector(CenterX, HalfSize, Z)));
		}

		// 쇳물이 흐르는 도랑의 옆면. 벽을 바닥 아래로 내려서 씀
		if (FMath::Abs(CenterX) < LavaHalfSize)
		{
			PlainWalls->AddInstance(FTransform(FRotator(0.0f, 0.0f, 0.0f), FVector(-LavaHalfSize, CenterX, -WallHeight)));
			PlainWalls->AddInstance(FTransform(FRotator(0.0f, 180.0f, 0.0f), FVector(LavaHalfSize, CenterX, -WallHeight)));
			PlainWalls->AddInstance(FTransform(FRotator(0.0f, 90.0f, 0.0f), FVector(CenterX, -LavaHalfSize, -WallHeight)));
			PlainWalls->AddInstance(FTransform(FRotator(0.0f, -90.0f, 0.0f), FVector(CenterX, LavaHalfSize, -WallHeight)));
		}
		if (FMath::Abs(CenterX) < IslandHalfSize)
		{
			PlainWalls->AddInstance(FTransform(FRotator(0.0f, 0.0f, 0.0f), FVector(IslandHalfSize, CenterX, -WallHeight)));
			PlainWalls->AddInstance(FTransform(FRotator(0.0f, 180.0f, 0.0f), FVector(-IslandHalfSize, CenterX, -WallHeight)));
			PlainWalls->AddInstance(FTransform(FRotator(0.0f, 90.0f, 0.0f), FVector(CenterX, IslandHalfSize, -WallHeight)));
			PlainWalls->AddInstance(FTransform(FRotator(0.0f, -90.0f, 0.0f), FVector(CenterX, -IslandHalfSize, -WallHeight)));
		}
	}

	const float BridgeOffset = (IslandHalfSize + LavaHalfSize) * 0.5f;
	for (const float Yaw : { 0.0f, 90.0f, 180.0f, 270.0f })
	{
		const FRotator Facing(0.0f, Yaw, 0.0f);
		Bridges->AddInstance(FTransform(Facing, Facing.RotateVector(FVector(BridgeOffset, 0.0f, 2.0f)), FVector(1.08f, 1.0f, 1.0f)));
	}

	for (const float Side : { -1.0f, 1.0f })
	{
		for (const float Offset : { -900.0f, 900.0f })
		{
			Pillars->AddInstance(FTransform(FRotator(0.0f, Side < 0.0f ? 0.0f : 180.0f, 0.0f), FVector(Side * 1590.0f, Offset, 0.0f)));
			Pillars->AddInstance(FTransform(FRotator(0.0f, Side < 0.0f ? 0.0f : 180.0f, 0.0f), FVector(Side * 1590.0f, Offset, WallHeight)));
		}
	}

	// 심장 엔진의 굴뚝을 천장까지 잇는 관. 옆으로 누운 메시라 세워서 쓰고, 축에서 벗어난 원점만큼 X로 밀어 맞춤
	for (const float Z : { 880.0f, 1230.0f })
	{
		Pipes->AddInstance(FTransform(FRotator(90.0f, 0.0f, 0.0f), FVector(61.0f, 0.0f, Z), FVector(0.98f, 1.25f, 1.25f)));
	}

	// 위치의 Z 대신 회전 각도를 담음
	for (const FVector& Spot : { FVector(1350.0f, 1350.0f, -30.0f), FVector(-1350.0f, 1350.0f, -70.0f), FVector(-1350.0f, -1350.0f, 160.0f) })
	{
		GearPiles->AddInstance(FTransform(FRotator(0.0f, Spot.Z, 0.0f), FVector(Spot.X, Spot.Y, 0.0f)));
		AddBlocker(FVector(Spot.X, Spot.Y, 60.0f), FVector(190.0f, 190.0f, 120.0f));
	}
	for (const FVector& Spot : { FVector(1440.0f, -1400.0f, 10.0f), FVector(1500.0f, -1330.0f, 70.0f) })
	{
		Drums->AddInstance(FTransform(FRotator(0.0f, Spot.Z, 0.0f), FVector(Spot.X, Spot.Y, 0.0f)));
		AddBlocker(FVector(Spot.X, Spot.Y, 44.0f), FVector(56.0f, 56.0f, 88.0f));
	}

	// 바깥 둘레의 바닥 네 장, 섬, 쇳물 밑바닥
	const float RingWidth = HalfSize + 100.0f - LavaHalfSize;
	const float RingCenter = LavaHalfSize + RingWidth * 0.5f;
	constexpr float FloorDepth = 300.0f;
	for (const float Side : { -1.0f, 1.0f })
	{
		AddBlocker(FVector(Side * RingCenter, 0.0f, FloorDepth * -0.5f), FVector(RingWidth, HalfSize * 2.0f + 200.0f, FloorDepth));
		AddBlocker(FVector(0.0f, Side * RingCenter, FloorDepth * -0.5f), FVector(LavaHalfSize * 2.0f, RingWidth, FloorDepth));
	}
	AddBlocker(FVector(0.0f, 0.0f, FloorDepth * -0.5f), FVector(IslandHalfSize * 2.0f, IslandHalfSize * 2.0f, FloorDepth));
	AddBlocker(FVector(0.0f, 0.0f, -FloorDepth - 50.0f), FVector(LavaHalfSize * 2.0f, LavaHalfSize * 2.0f, 100.0f));

	// 바깥 벽과 천장
	const float Thickness = 100.0f + WallDepth;
	const float WallCenter = HalfSize + 100.0f - Thickness * 0.5f;
	AddBlocker(FVector(0.0f, 0.0f, Height + 50.0f), FVector(HalfSize * 2.0f + 200.0f, HalfSize * 2.0f + 200.0f, 100.0f));
	for (const float Side : { -1.0f, 1.0f })
	{
		AddBlocker(FVector(Side * WallCenter, 0.0f, Height * 0.5f), FVector(Thickness, HalfSize * 2.0f + 200.0f, Height));
		AddBlocker(FVector(0.0f, Side * WallCenter, Height * 0.5f), FVector(HalfSize * 2.0f + 200.0f, Thickness, Height));
	}
}

void ARootHeartRoom::AddBlocker(const FVector& Center, const FVector& Size)
{
	Blockers->AddInstance(FTransform(FQuat::Identity, Center, Size / 100.0f));
}

void ARootHeartRoom::BeginPlay()
{
	Super::BeginPlay();

	LavaArea->OnComponentBeginOverlap.AddDynamic(this, &ARootHeartRoom::HandleLavaOverlap);
}

bool ARootHeartRoom::Contains(const AActor& Actor) const
{
	return RoomBounds->Bounds.GetBox().IsInsideOrOn(Actor.GetActorLocation());
}

FVector ARootHeartRoom::PickFloorLocation() const
{
	using namespace RootHeartLayout;

	constexpr float EdgeMargin = 150.0f;
	const float Across = FMath::FRandRange(LavaHalfSize + EdgeMargin, HalfSize - EdgeMargin);
	const float Along = FMath::FRandRange(EdgeMargin - HalfSize, HalfSize - EdgeMargin);
	const FRotator Side(0.0f, 90.0f * FMath::RandHelper(4), 0.0f);
	return GetActorTransform().TransformPosition(Side.RotateVector(FVector(Across, Along, 0.0f)));
}

FText ARootHeartRoom::GetPlaceName() const
{
	return IsGuarded()
		? NSLOCTEXT("RootHeartRoom", "Stopped", "멈춘 심장 엔진")
		: NSLOCTEXT("RootHeartRoom", "Running", "다시 뛰는 심장 엔진");
}

void ARootHeartRoom::SetOccupied(bool bOccupied)
{
	SetActorTickEnabled(bOccupied);
	if (bOccupied)
	{
		GetWorldTimerManager().SetTimer(GuardTimerHandle, FTimerDelegate::CreateWeakLambda(this, [this]()
		{
			bGuarded = IsGuarded();
		}), 0.5f, true, 0.0f);
	}
	else
	{
		GetWorldTimerManager().ClearTimer(GuardTimerHandle);
	}
}

bool ARootHeartRoom::IsGuarded() const
{
	for (const ARootBoilerBoss* Boss : TActorRange<ARootBoilerBoss>(GetWorld()))
	{
		if (Contains(*Boss))
		{
			return true;
		}
	}

	return false;
}

void ARootHeartRoom::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	ElapsedTime += DeltaSeconds;
	Power = FMath::FInterpConstantTo(Power, bGuarded ? 0.0f : 1.0f, DeltaSeconds, 0.35f);

	for (int32 Index = 0; Index < Gears.Num(); ++Index)
	{
		// 작은 톱니바퀴는 큰 것과 맞물려 반대로 더 빨리 돎
		const float Speed = RootHeartLayout::GearSpots[Index].bLarge ? 16.0f : -26.0f;
		Gears[Index]->AddLocalRotation(FRotator(0.0f, Speed * Power * DeltaSeconds, 0.0f));
	}

	for (int32 Index = 0; Index < LavaLights.Num(); ++Index)
	{
		LavaLights[Index]->SetIntensity(LavaIntensity * (1.0f + 0.12f * FMath::Sin(ElapsedTime * 1.9f + Index * 1.7f)));
	}

	// 두 번 연달아 뛰고 쉬는 심장 박동
	const float Beat = FMath::Frac(ElapsedTime * 0.9f);
	const float Pulse = FMath::Exp(-FMath::Square((Beat - 0.12f) / 0.06f)) + 0.7f * FMath::Exp(-FMath::Square((Beat - 0.34f) / 0.07f));
	HeartLight->SetIntensity(Power * (160.0f + 420.0f * Pulse));
}

void ARootHeartRoom::HandleLavaOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp,
	int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	using namespace RootHeartLayout;

	ACharacter* Character = Cast<ACharacter>(OtherActor);
	if (!Character)
	{
		return;
	}

	// 빠진 자리에서 가장 가까운 바깥쪽 바닥으로 옮김
	FVector Local = GetActorTransform().InverseTransformPosition(Character->GetActorLocation());
	constexpr float SafeDistance = LavaHalfSize + 110.0f;
	double& Axis = FMath::Abs(Local.X) > FMath::Abs(Local.Y) ? Local.X : Local.Y;
	Axis = Axis < 0.0 ? -SafeDistance : SafeDistance;
	Local.Z = Character->GetSimpleCollisionHalfHeight() + 5.0f;

	ARootEffect::Spawn(this, ERootEffect::Hit, Character->GetActorLocation());
	Character->GetCharacterMovement()->StopMovementImmediately();
	Character->TeleportTo(GetActorTransform().TransformPosition(Local), Character->GetActorRotation());
	if (Character->IsPlayerControlled())
	{
		URootAchievements::Report(*this, RootDeed::LavaDip);
		UGameplayStatics::ApplyDamage(Character, LavaDamage, nullptr, this, nullptr);
	}
}
