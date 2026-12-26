#include "Dungeon/RootDungeonInterior.h"

#include "Components/BoxComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/PostProcessComponent.h"
#include "Components/SceneComponent.h"
#include "Dungeon/RootDungeonSpawnComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInterface.h"
#include "Math/RandomStream.h"
#include "UObject/ConstructorHelpers.h"
#include "Weather/RootWeatherParticleComponent.h"

// 다른 파일의 이름과 겹치지 않도록 이름을 붙인 네임스페이스 사용
namespace RootDungeonLayout
{
	// 던전 안쪽 공간의 절반 길이, 절반 폭, 높이
	constexpr float HalfLength = 3200.0f;
	constexpr float HalfWidth = 1600.0f;
	constexpr float Height = 700.0f;

	constexpr float ModuleSize = 400.0f;

	// 구역을 나누는 벽의 X 위치와 문이 지나가는 폭의 절반
	constexpr float DividerX[] = { 100.0f, 1400.0f };
	constexpr float HalfGateWidth = 150.0f;
	constexpr float HalfDividerDepth = 45.0f;

	// 문에서 이만큼 벗어나야 다음 구역에 들어선 것으로 봄
	constexpr float PlaceNameMargin = 120.0f;

	// 천장 철골의 아랫면. 전선과 매달린 등을 여기에 붙임
	constexpr float BeamHeight = 652.0f;

	// 장식이 튀어나온 벽 안쪽까지의 두께
	constexpr float WallDepth = 40.0f;

	// 등이 붙는 세로 철골의 앞면까지의 두께
	constexpr float RibDepth = 36.0f;

	const FVector FillLocations[] =
	{
		{ -2600.0f, 0.0f, 400.0f }, { -1500.0f, 0.0f, 400.0f }, { -450.0f, 0.0f, 400.0f },
		{ 750.0f, 0.0f, 400.0f }, { 1900.0f, 0.0f, 400.0f }, { 2800.0f, 0.0f, 400.0f }
	};

	const FVector RedLampLocations[] =
	{
		{ -2400.0f, -650.0f, BeamHeight }, { -1250.0f, 650.0f, BeamHeight }, { -350.0f, -650.0f, BeamHeight },
		{ 750.0f, -600.0f, BeamHeight }, { 2050.0f, 650.0f, BeamHeight }, { 2850.0f, -650.0f, BeamHeight }
	};

	// X 위치와 바라보는 방향(1이면 왼쪽 벽, -1이면 오른쪽 벽). 벽의 세로 철골에 붙음
	const FVector2D AmberLampSpots[] =
	{
		{ -2786.0f, 1.0f }, { -1186.0f, 1.0f }, { -2014.0f, -1.0f }, { -814.0f, -1.0f },
		{ 414.0f, 1.0f }, { 786.0f, -1.0f }, { 2014.0f, 1.0f }, { 2386.0f, -1.0f }
	};
	constexpr float AmberLampHeight = 440.0f;

	// 아래 네 목록은 위치의 Z 대신 회전 각도를 담음
	const FVector HeapSpots[] =
	{
		{ -2420.0f, 1400.0f, -90.0f }, { -1330.0f, -1400.0f, 90.0f }, { -300.0f, 1380.0f, -100.0f },
		{ 1130.0f, 1390.0f, -80.0f }, { 1720.0f, 1390.0f, -90.0f }, { 2880.0f, -1390.0f, 95.0f }, { -3010.0f, 700.0f, 0.0f }
	};
	const FVector FallenBeamSpots[] =
	{
		{ -640.0f, -1600.0f, 90.0f }, { -1500.0f, 1600.0f, -90.0f }, { 620.0f, 1600.0f, -90.0f },
		{ 1860.0f, -1600.0f, 90.0f }, { 3200.0f, 500.0f, 180.0f }, { 98.0f, -900.0f, 180.0f }
	};
	const FVector BigPipeSpots[] =
	{
		{ -1980.0f, -1090.0f, 12.0f }, { -930.0f, 1100.0f, -14.0f }, { 2400.0f, 1060.0f, 8.0f }
	};
	const FVector StandingDrumSpots[] =
	{
		{ -2700.0f, -1500.0f, 10.0f }, { -2630.0f, -1440.0f, 70.0f }, { -420.0f, -1480.0f, 30.0f }, { 260.0f, 1490.0f, 0.0f },
		{ 330.0f, 1450.0f, 50.0f }, { 1540.0f, -1500.0f, 20.0f }, { 1610.0f, -1440.0f, 80.0f }, { 2560.0f, 1500.0f, 40.0f }
	};
	const FVector FallenDrumSpots[] =
	{
		{ -2560.0f, -1330.0f, 35.0f }, { -520.0f, -1390.0f, 110.0f }, { 400.0f, 1340.0f, 160.0f }, { 1690.0f, -1310.0f, 65.0f }, { 2480.0f, 1390.0f, 130.0f }
	};

	// 광석, 적, 문, 장치가 있어 잔해로 가리면 안 되는 자리. Z는 비워 둘 반지름
	const FVector KeepClearSpots[] =
	{
		{ -2700.0f, 0.0f, 260.0f }, { -2400.0f, 0.0f, 120.0f }, { -1900.0f, -500.0f, 130.0f }, { -1900.0f, 500.0f, 130.0f },
		{ -1600.0f, -500.0f, 130.0f }, { -1600.0f, 500.0f, 130.0f }, { -100.0f, -300.0f, 130.0f }, { 100.0f, 0.0f, 200.0f },
		{ 600.0f, 0.0f, 150.0f }, { 900.0f, 400.0f, 130.0f }, { 900.0f, 600.0f, 130.0f }, { 900.0f, 800.0f, 130.0f },
		{ 1400.0f, 0.0f, 200.0f }, { 2600.0f, 0.0f, 130.0f }, { 2980.0f, 0.0f, 260.0f }
	};
}

ARootDungeonInterior::ARootDungeonInterior()
{
	using namespace RootDungeonLayout;

	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false;

	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	SceneRoot->SetMobility(EComponentMobility::Static);
	SetRootComponent(SceneRoot);

	Spawner = CreateDefaultSubobject<URootDungeonSpawnComponent>(TEXT("Spawner"));

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMesh(TEXT("/Engine/BasicShapes/Cube.Cube"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> PlainWallMesh(TEXT("/Game/Root/Art/Dungeon/SM_Dungeon_WallA.SM_Dungeon_WallA"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> GearWallMesh(TEXT("/Game/Root/Art/Dungeon/SM_Dungeon_WallB.SM_Dungeon_WallB"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> PlainFloorMesh(TEXT("/Game/Root/Art/Dungeon/SM_Dungeon_FloorA.SM_Dungeon_FloorA"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> GrateFloorMesh(TEXT("/Game/Root/Art/Dungeon/SM_Dungeon_FloorB.SM_Dungeon_FloorB"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CeilingMesh(TEXT("/Game/Root/Art/Dungeon/SM_Dungeon_Ceiling.SM_Dungeon_Ceiling"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> PillarMesh(TEXT("/Game/Root/Art/Dungeon/SM_Dungeon_Pillar.SM_Dungeon_Pillar"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> FrameMesh(TEXT("/Game/Root/Art/Dungeon/SM_Dungeon_Frame.SM_Dungeon_Frame"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CableMesh(TEXT("/Game/Root/Art/Dungeon/SM_Dungeon_Cable.SM_Dungeon_Cable"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> RedLampMesh(TEXT("/Game/Root/Art/Dungeon/SM_Dungeon_LampRed.SM_Dungeon_LampRed"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> AmberLampMesh(TEXT("/Game/Root/Art/Dungeon/SM_Dungeon_LampAmber.SM_Dungeon_LampAmber"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> GearPileMesh(TEXT("/Game/Root/Art/Dungeon/SM_Dungeon_GearPile.SM_Dungeon_GearPile"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> ConsoleMesh(TEXT("/Game/Root/Art/Dungeon/SM_Dungeon_Console.SM_Dungeon_Console"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> HeapMesh(TEXT("/Game/Root/Art/Dungeon/SM_Dungeon_Heap.SM_Dungeon_Heap"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> FallenBeamMesh(TEXT("/Game/Root/Art/Dungeon/SM_Dungeon_FallenBeam.SM_Dungeon_FallenBeam"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> BigPipeMesh(TEXT("/Game/Root/Art/Dungeon/SM_Dungeon_BigPipe.SM_Dungeon_BigPipe"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> DrumMesh(TEXT("/Game/Root/Art/Dungeon/SM_Dungeon_Drum.SM_Dungeon_Drum"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> DirtEdgeMesh(TEXT("/Game/Root/Art/Dungeon/SM_Dungeon_DirtEdge.SM_Dungeon_DirtEdge"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> ScatterAMesh(TEXT("/Game/Root/Art/Dungeon/SM_Dungeon_ScatterA.SM_Dungeon_ScatterA"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> ScatterBMesh(TEXT("/Game/Root/Art/Dungeon/SM_Dungeon_ScatterB.SM_Dungeon_ScatterB"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> FloorCableMesh(TEXT("/Game/Root/Art/Dungeon/SM_Dungeon_FloorCable.SM_Dungeon_FloorCable"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> OilMesh(TEXT("/Game/Root/Art/Dungeon/SM_Dungeon_Oil.SM_Dungeon_Oil"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> HangWireMesh(TEXT("/Game/Root/Art/Dungeon/SM_Dungeon_HangWire.SM_Dungeon_HangWire"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> LoosePanelMesh(TEXT("/Game/Root/Art/Dungeon/SM_Dungeon_LoosePanel.SM_Dungeon_LoosePanel"));

	// 모든 부품이 텍스처 한 벌을 함께 쓰므로 머티리얼도 하나만 사용
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> DungeonMaterial(TEXT("/Game/Root/Art/Dungeon/M_Dungeon.M_Dungeon"));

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
	GateFrames = CreatePart(TEXT("GateFrames"), FrameMesh.Object);
	Cables = CreatePart(TEXT("Cables"), CableMesh.Object);
	RedLamps = CreatePart(TEXT("RedLamps"), RedLampMesh.Object);
	AmberLamps = CreatePart(TEXT("AmberLamps"), AmberLampMesh.Object);
	GearPiles = CreatePart(TEXT("GearPiles"), GearPileMesh.Object);
	Consoles = CreatePart(TEXT("Consoles"), ConsoleMesh.Object);
	Heaps = CreatePart(TEXT("Heaps"), HeapMesh.Object);
	FallenBeams = CreatePart(TEXT("FallenBeams"), FallenBeamMesh.Object);
	BigPipes = CreatePart(TEXT("BigPipes"), BigPipeMesh.Object);
	Drums = CreatePart(TEXT("Drums"), DrumMesh.Object);
	DirtEdges = CreatePart(TEXT("DirtEdges"), DirtEdgeMesh.Object);
	MetalScraps = CreatePart(TEXT("MetalScraps"), ScatterAMesh.Object);
	Rubble = CreatePart(TEXT("Rubble"), ScatterBMesh.Object);
	FloorCables = CreatePart(TEXT("FloorCables"), FloorCableMesh.Object);
	OilPuddles = CreatePart(TEXT("OilPuddles"), OilMesh.Object);
	HangingWires = CreatePart(TEXT("HangingWires"), HangWireMesh.Object);
	LoosePanels = CreatePart(TEXT("LoosePanels"), LoosePanelMesh.Object);

	UInstancedStaticMeshComponent* VisibleParts[] =
	{
		PlainWalls, GearWalls, PlainFloors, GrateFloors, Ceilings, Pillars,
		GateFrames, Cables, RedLamps, AmberLamps, GearPiles, Consoles,
		Heaps, FallenBeams, BigPipes, Drums, DirtEdges, MetalScraps, Rubble,
		FloorCables, OilPuddles, HangingWires, LoosePanels
	};
	for (UInstancedStaticMeshComponent* Part : VisibleParts)
	{
		Part->SetMaterial(0, DungeonMaterial.Object);
	}

	for (int32 Index = 0; Index < UE_ARRAY_COUNT(FillLocations); ++Index)
	{
		UPointLightComponent* Light = CreateLight(*FString::Printf(TEXT("FillLight%d"), Index), FillLocations[Index], FLinearColor(0.50f, 0.68f, 1.0f), 2600.0f);
		Light->SetCastShadows(true);
		FillLights.Add(Light);
	}
	for (int32 Index = 0; Index < UE_ARRAY_COUNT(RedLampLocations); ++Index)
	{
		const FVector Location = RedLampLocations[Index] - FVector(0.0f, 0.0f, 165.0f);
		RedLights.Add(CreateLight(*FString::Printf(TEXT("RedLight%d"), Index), Location, FLinearColor(1.0f, 0.07f, 0.03f), 1200.0f));
	}
	for (int32 Index = 0; Index < UE_ARRAY_COUNT(AmberLampSpots); ++Index)
	{
		const FVector2D& Spot = AmberLampSpots[Index];
		const FVector Location(Spot.X, -Spot.Y * (HalfWidth - 110.0f), AmberLampHeight);
		AmberLights.Add(CreateLight(*FString::Printf(TEXT("AmberLight%d"), Index), Location, FLinearColor(1.0f, 0.46f, 0.12f), 1000.0f));
	}

	static ConstructorHelpers::FObjectFinder<UStaticMesh> DustMesh(TEXT("/Game/Root/Art/Weather/SM_Weather_Ember.SM_Weather_Ember"));
	Dust = CreateDefaultSubobject<URootWeatherParticleComponent>(TEXT("Dust"));
	Dust->SetupAttachment(SceneRoot);
	Dust->SetStaticMesh(DustMesh.Object);
	Dust->Settings.Count = 260;
	Dust->Settings.Velocity = FVector(9.0f, 5.0f, -4.0f);
	Dust->Settings.Scale = FVector(0.022f);
	Dust->Settings.ScaleVariation = 0.6f;
	Dust->Settings.Extent = FVector(1100.0f, 1100.0f, 350.0f);
	Dust->Settings.SwayDistance = 22.0f;
	Dust->Settings.SpinSpeed = 30.0f;
	Dust->Settings.Color = FLinearColor(0.9f, 0.62f, 0.38f);
	Dust->Settings.Glow = 0.35f;
	Dust->Settings.Opacity = 0.5f;

	// 후처리 컴포넌트는 부모 상자 안에서만 적용됨. 거리 계산에 필요하므로 충돌은 켜고 모든 채널을 무시
	ExposureBounds = CreateDefaultSubobject<UBoxComponent>(TEXT("ExposureBounds"));
	ExposureBounds->SetupAttachment(SceneRoot);
	ExposureBounds->SetMobility(EComponentMobility::Static);
	ExposureBounds->SetRelativeLocation(FVector(0.0f, 0.0f, Height * 0.5f));
	ExposureBounds->SetBoxExtent(FVector(HalfLength + 100.0f, HalfWidth + 100.0f, Height * 0.5f + 50.0f));
	ExposureBounds->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	ExposureBounds->SetCollisionResponseToAllChannels(ECR_Ignore);
	ExposureBounds->SetGenerateOverlapEvents(false);
	ExposureBounds->SetCanEverAffectNavigation(false);

	Exposure = CreateDefaultSubobject<UPostProcessComponent>(TEXT("Exposure"));
	Exposure->SetupAttachment(ExposureBounds);
	Exposure->bUnbound = false;
	Exposure->BlendRadius = 0.0f;
	Exposure->Priority = 10.0f;
}

UInstancedStaticMeshComponent* ARootDungeonInterior::CreatePart(FName Name, UStaticMesh* PartMesh)
{
	UInstancedStaticMeshComponent* Part = CreateDefaultSubobject<UInstancedStaticMeshComponent>(Name);
	Part->SetupAttachment(SceneRoot);
	Part->SetMobility(EComponentMobility::Static);
	Part->SetStaticMesh(PartMesh);
	Part->SetCollisionProfileName(TEXT("NoCollision"));
	Part->SetCanEverAffectNavigation(false);
	return Part;
}

UPointLightComponent* ARootDungeonInterior::CreateLight(FName Name, const FVector& Location, const FLinearColor& Color, float Radius)
{
	UPointLightComponent* Light = CreateDefaultSubobject<UPointLightComponent>(Name);
	Light->SetupAttachment(SceneRoot);
	Light->SetRelativeLocation(Location);
	Light->SetIntensityUnits(ELightUnits::Candelas);
	Light->SetLightColor(Color);
	Light->SetAttenuationRadius(Radius);
	Light->SetSourceRadius(12.0f);
	Light->SetCastShadows(false);
	return Light;
}

void ARootDungeonInterior::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);

	UInstancedStaticMeshComponent* Parts[] =
	{
		Blockers, PlainWalls, GearWalls, PlainFloors, GrateFloors, Ceilings, Pillars,
		GateFrames, Cables, RedLamps, AmberLamps, GearPiles, Consoles,
		Heaps, FallenBeams, BigPipes, Drums, DirtEdges, MetalScraps, Rubble,
		FloorCables, OilPuddles, HangingWires, LoosePanels
	};
	for (UInstancedStaticMeshComponent* Part : Parts)
	{
		Part->ClearInstances();
	}

	PlaceShell();
	PlaceDecorations();
	PlaceWreckage();
	ScatterClutter();

	for (UPointLightComponent* Light : FillLights)
	{
		Light->SetIntensity(FillIntensity);
	}
	for (UPointLightComponent* Light : RedLights)
	{
		Light->SetIntensity(RedIntensity);
	}
	for (UPointLightComponent* Light : AmberLights)
	{
		Light->SetIntensity(AmberIntensity);
	}

	// 어두운 곳을 자동으로 밝히지 않도록 노출을 고정. 자동 노출의 최소, 최대 값은 프로젝트 설정에 따라 단위가 달라지므로 수동 방식을 사용
	FPostProcessSettings& Settings = Exposure->Settings;
	Settings.bOverride_AutoExposureMethod = true;
	Settings.AutoExposureMethod = AEM_Manual;
	Settings.bOverride_AutoExposureApplyPhysicalCameraExposure = true;
	Settings.AutoExposureApplyPhysicalCameraExposure = false;
	Settings.bOverride_AutoExposureBias = true;
	Settings.AutoExposureBias = FMath::Log2(Brightness);
}

void ARootDungeonInterior::BeginPlay()
{
	Spawner->SetLayout(FVector2D(RootDungeonLayout::HalfLength, RootDungeonLayout::HalfWidth), RootDungeonLayout::DividerX);

	Super::BeginPlay();

	Dust->SpawnParticles();
	SetOccupied(false);
}

void ARootDungeonInterior::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	const APlayerController* PlayerController = GetWorld()->GetFirstPlayerController();
	if (const APawn* PlayerPawn = PlayerController ? PlayerController->GetPawn() : nullptr)
	{
		FVector Center = PlayerPawn->GetActorLocation();
		Center.Z = GetActorLocation().Z + Dust->Settings.Extent.Z;
		Dust->SetWorldLocation(Center);
		Dust->Advance(DeltaSeconds);
	}
}

bool ARootDungeonInterior::Contains(const AActor& Actor) const
{
	return ExposureBounds->Bounds.GetBox().IsInsideOrOn(Actor.GetActorLocation());
}

FText ARootDungeonInterior::GetPlaceName(const AActor& Actor) const
{
	using namespace RootDungeonLayout;

	const double LocalX = GetActorTransform().InverseTransformPosition(Actor.GetActorLocation()).X;
	for (const float CenterX : DividerX)
	{
		if (FMath::Abs(LocalX - CenterX) < PlaceNameMargin)
		{
			return FText::GetEmpty();
		}
	}

	if (LocalX < DividerX[0])
	{
		return NSLOCTEXT("RootDungeonInterior", "Dock", "녹슨 하역장");
	}
	return LocalX < DividerX[1]
		? NSLOCTEXT("RootDungeonInterior", "Circuit", "회로 정비실")
		: NSLOCTEXT("RootDungeonInterior", "Power", "동력 제어실");
}

void ARootDungeonInterior::SetOccupied(bool bOccupied)
{
	SetActorTickEnabled(bOccupied);
	Dust->SetVisibility(bOccupied);
	Spawner->SetOccupied(bOccupied);
}

void ARootDungeonInterior::PlaceShell()
{
	using namespace RootDungeonLayout;

	const int32 CountX = FMath::RoundToInt(HalfLength * 2.0f / ModuleSize);
	const int32 CountY = FMath::RoundToInt(HalfWidth * 2.0f / ModuleSize);

	for (int32 X = 0; X < CountX; ++X)
	{
		const float CenterX = -HalfLength + ModuleSize * (X + 0.5f);
		for (int32 Y = 0; Y < CountY; ++Y)
		{
			const float CenterY = -HalfWidth + ModuleSize * (Y + 0.5f);

			// 같은 무늬가 줄지어 보이지 않도록 판마다 돌리고 철망 바닥을 드문드문 섞음
			UInstancedStaticMeshComponent* Floor = (X * 5 + Y * 3) % 11 == 0 ? GrateFloors : PlainFloors;
			const float Yaw = 90.0f * ((X * 3 + Y * 7 + X * Y) % 4);
			Floor->AddInstance(FTransform(FRotator(0.0f, Yaw, 0.0f), FVector(CenterX, CenterY, 0.0f)));
			Ceilings->AddInstance(FTransform(FVector(CenterX, CenterY, Height)));
		}

		(X % 3 == 1 ? GearWalls : PlainWalls)->AddInstance(FTransform(FRotator(0.0f, 90.0f, 0.0f), FVector(CenterX, -HalfWidth, 0.0f)));
		(X % 3 == 2 ? GearWalls : PlainWalls)->AddInstance(FTransform(FRotator(0.0f, -90.0f, 0.0f), FVector(CenterX, HalfWidth, 0.0f)));
	}

	for (int32 Y = 0; Y < CountY; ++Y)
	{
		const float CenterY = -HalfWidth + ModuleSize * (Y + 0.5f);
		UInstancedStaticMeshComponent* Wall = Y % 3 == 1 ? GearWalls : PlainWalls;
		Wall->AddInstance(FTransform(FVector(-HalfLength, CenterY, 0.0f)));
		Wall->AddInstance(FTransform(FRotator(0.0f, 180.0f, 0.0f), FVector(HalfLength, CenterY, 0.0f)));
	}

	// 바깥을 막는 바닥, 천장, 벽
	const float OuterThickness = 100.0f + WallDepth;
	const float OuterOffset = 100.0f - OuterThickness * 0.5f;
	AddBlocker(FVector(0.0f, 0.0f, -50.0f), FVector(HalfLength * 2.0f + 200.0f, HalfWidth * 2.0f + 200.0f, 100.0f));
	AddBlocker(FVector(0.0f, 0.0f, Height + 50.0f), FVector(HalfLength * 2.0f + 200.0f, HalfWidth * 2.0f + 200.0f, 100.0f));
	for (const float Side : { -1.0f, 1.0f })
	{
		AddBlocker(FVector(0.0f, Side * (HalfWidth + OuterOffset), Height * 0.5f), FVector(HalfLength * 2.0f + 200.0f, OuterThickness, Height));
		AddBlocker(FVector(Side * (HalfLength + OuterOffset), 0.0f, Height * 0.5f), FVector(OuterThickness, HalfWidth * 2.0f + 200.0f, Height));
	}

	// 문이 있는 칸막이 벽. 앞뒤 양쪽에 벽을 붙이고 문 둘레는 틀로 덮음
	constexpr int32 PanelsPerSide = 4;
	const float SideWidth = HalfWidth - HalfGateWidth;
	const float PanelWidth = SideWidth / PanelsPerSide;
	const FVector PanelScale(1.0f, PanelWidth / ModuleSize, 1.0f);
	for (const float CenterX : DividerX)
	{
		GateFrames->AddInstance(FTransform(FVector(CenterX, 0.0f, 0.0f)));
		AddBlocker(FVector(CenterX, 0.0f, (Height + 300.0f) * 0.5f), FVector(HalfDividerDepth * 2.0f, HalfGateWidth * 2.0f, Height - 300.0f));

		for (const float Side : { -1.0f, 1.0f })
		{
			AddBlocker(FVector(CenterX, Side * (HalfGateWidth + SideWidth * 0.5f), Height * 0.5f), FVector(HalfDividerDepth * 2.0f, SideWidth, Height));
			for (int32 Panel = 0; Panel < PanelsPerSide; ++Panel)
			{
				const float CenterY = Side * (HalfGateWidth + PanelWidth * (Panel + 0.5f));
				UInstancedStaticMeshComponent* Wall = Panel == 2 ? GearWalls : PlainWalls;
				Wall->AddInstance(FTransform(FRotator(0.0f, 180.0f, 0.0f), FVector(CenterX - 2.0f, CenterY, 0.0f), PanelScale));
				Wall->AddInstance(FTransform(FRotator::ZeroRotator, FVector(CenterX + 2.0f, CenterY, 0.0f), PanelScale));
			}
		}
	}
}

void ARootDungeonInterior::PlaceDecorations()
{
	using namespace RootDungeonLayout;

	for (const float X : { -2500.0f, -1450.0f, -400.0f, 750.0f, 2000.0f, 2800.0f })
	{
		for (const float Side : { -1.0f, 1.0f })
		{
			Pillars->AddInstance(FTransform(FRotator(0.0f, Side * -90.0f, 0.0f), FVector(X, Side * 1050.0f, 0.0f)));
			AddBlocker(FVector(X, Side * 1050.0f, Height * 0.5f), FVector(110.0f, 110.0f, Height));
		}
	}

	// 위치의 Z 대신 회전 각도를 담음
	for (const FVector& Spot : { FVector(-2950.0f, -1250.0f, 45.0f), FVector(-1900.0f, -1380.0f, 80.0f), FVector(-950.0f, 1370.0f, -95.0f),
		FVector(-150.0f, -1330.0f, 125.0f), FVector(1130.0f, -1330.0f, 110.0f), FVector(2350.0f, -1370.0f, 85.0f), FVector(2950.0f, 1250.0f, -135.0f) })
	{
		GearPiles->AddInstance(FTransform(FRotator(0.0f, Spot.Z, 0.0f), FVector(Spot.X, Spot.Y, 0.0f)));
		AddBlocker(FVector(Spot.X, Spot.Y, 60.0f), FVector(170.0f, 190.0f, 120.0f), Spot.Z);
	}

	for (const FVector& Spot : { FVector(-1950.0f, 1548.0f, -90.0f), FVector(480.0f, -1548.0f, 90.0f), FVector(3148.0f, -600.0f, 180.0f) })
	{
		const FRotator Facing(0.0f, Spot.Z, 0.0f);
		Consoles->AddInstance(FTransform(Facing, FVector(Spot.X, Spot.Y, 0.0f)));
		AddBlocker(FVector(Spot.X, Spot.Y, 90.0f) + Facing.Vector() * 38.0f, FVector(80.0f, 180.0f, 180.0f), Spot.Z);
	}

	for (const FVector& Spot : { FVector(-2150.0f, -500.0f, 10.0f), FVector(-1950.0f, 560.0f, -15.0f), FVector(-1000.0f, -150.0f, 25.0f),
		FVector(-650.0f, 750.0f, 5.0f), FVector(450.0f, 500.0f, -10.0f), FVector(1050.0f, -450.0f, 15.0f), FVector(1800.0f, -550.0f, -12.0f), FVector(2500.0f, 350.0f, 20.0f) })
	{
		Cables->AddInstance(FTransform(FRotator(0.0f, Spot.Z, 0.0f), FVector(Spot.X, Spot.Y, BeamHeight)));
	}

	for (const FVector& Location : RedLampLocations)
	{
		RedLamps->AddInstance(FTransform(Location));
	}
	for (const FVector2D& Spot : AmberLampSpots)
	{
		AmberLamps->AddInstance(FTransform(FRotator(0.0f, Spot.Y * 90.0f, 0.0f), FVector(Spot.X, -Spot.Y * (HalfWidth - RibDepth), AmberLampHeight)));
	}
}

void ARootDungeonInterior::PlaceWreckage()
{
	using namespace RootDungeonLayout;

	for (const FVector& Spot : HeapSpots)
	{
		Heaps->AddInstance(FTransform(FRotator(0.0f, Spot.Z, 0.0f), FVector(Spot.X, Spot.Y, 0.0f)));
		AddBlocker(FVector(Spot.X, Spot.Y, 45.0f), FVector(220.0f, 330.0f, 90.0f), Spot.Z);
	}
	for (const FVector& Spot : FallenBeamSpots)
	{
		const FRotator Facing(0.0f, Spot.Z, 0.0f);
		FallenBeams->AddInstance(FTransform(Facing, FVector(Spot.X, Spot.Y, 0.0f)));
		AddBlocker(FVector(Spot.X, Spot.Y, 150.0f) + Facing.Vector() * 150.0f, FVector(260.0f, 200.0f, 300.0f), Spot.Z);
	}
	for (const FVector& Spot : BigPipeSpots)
	{
		BigPipes->AddInstance(FTransform(FRotator(0.0f, Spot.Z, 0.0f), FVector(Spot.X, Spot.Y, 0.0f)));
		AddBlocker(FVector(Spot.X, Spot.Y, 48.0f), FVector(370.0f, 96.0f, 96.0f), Spot.Z);
	}

	for (const FVector& Spot : StandingDrumSpots)
	{
		Drums->AddInstance(FTransform(FRotator(0.0f, Spot.Z, 0.0f), FVector(Spot.X, Spot.Y, 0.0f)));
		AddBlocker(FVector(Spot.X, Spot.Y, 44.0f), FVector(52.0f, 52.0f, 88.0f), Spot.Z);
	}
	// 옆으로 눕히면 반지름만큼 떠야 바닥에 닿음
	constexpr float DrumRadius = 29.0f;
	for (const FVector& Spot : FallenDrumSpots)
	{
		const FRotator Lying(90.0f, Spot.Z, 0.0f);
		Drums->AddInstance(FTransform(Lying, FVector(Spot.X, Spot.Y, DrumRadius)));
		AddBlocker(FVector(Spot.X, Spot.Y, DrumRadius) - FRotator(0.0f, Spot.Z, 0.0f).Vector() * 44.0f, FVector(88.0f, 56.0f, 58.0f), Spot.Z);
	}

	// 벽과 바닥이 만나는 곳에 먼지를 쌓음. 벽 한 칸씩 건너뛰며 좌우 폭을 바꿔 반복이 덜 보이게 함
	const int32 CountX = FMath::RoundToInt(HalfLength * 2.0f / ModuleSize);
	for (int32 X = 0; X < CountX; ++X)
	{
		const float CenterX = -HalfLength + ModuleSize * (X + 0.5f);
		const FVector Scale(0.8f + 0.1f * (X * 3 % 5), 0.9f + 0.05f * (X % 3), 0.7f + 0.15f * (X * 2 % 5));
		if (X % 5 != 3)
		{
			DirtEdges->AddInstance(FTransform(FRotator(0.0f, 90.0f, 0.0f), FVector(CenterX, -HalfWidth, 0.0f), Scale));
		}
		if (X % 5 != 1)
		{
			DirtEdges->AddInstance(FTransform(FRotator(0.0f, -90.0f, 0.0f), FVector(CenterX, HalfWidth, 0.0f), Scale));
		}
	}
	for (const float CenterY : { -1200.0f, -760.0f, 420.0f, 1180.0f })
	{
		DirtEdges->AddInstance(FTransform(FVector(-HalfLength, CenterY, 0.0f)));
		DirtEdges->AddInstance(FTransform(FRotator(0.0f, 180.0f, 0.0f), FVector(HalfLength, -CenterY, 0.0f)));
		if (FMath::Abs(CenterY) > 500.0f)
		{
			for (const float WallX : DividerX)
			{
				DirtEdges->AddInstance(FTransform(FRotator(0.0f, 180.0f, 0.0f), FVector(WallX, CenterY, 0.0f)));
				DirtEdges->AddInstance(FTransform(FVector(WallX, -CenterY, 0.0f)));
			}
		}
	}
}

void ARootDungeonInterior::ScatterClutter()
{
	using namespace RootDungeonLayout;

	FRandomStream Random(ClutterSeed);
	Scatter(MetalScraps, Random, 46, 0.0f, 0.0f, 0.8f, 1.2f);
	Scatter(Rubble, Random, 60, 0.0f, 0.0f, 0.8f, 1.4f);
	Scatter(FloorCables, Random, 16, 0.0f, 120.0f, 0.8f, 1.1f);
	Scatter(OilPuddles, Random, 18, 0.5f, 0.0f, 0.6f, 1.5f);
	Scatter(HangingWires, Random, 30, BeamHeight, 0.0f, 0.7f, 1.2f);
	Scatter(LoosePanels, Random, 12, BeamHeight, 60.0f, 0.9f, 1.1f);
}

void ARootDungeonInterior::Scatter(UInstancedStaticMeshComponent* Part, FRandomStream& Random, int32 Count, float Z, float Clearance, float MinScale, float MaxScale)
{
	using namespace RootDungeonLayout;

	constexpr float EdgeMargin = 200.0f;
	const int32 Total = FMath::RoundToInt(Count * ClutterAmount);
	for (int32 Index = 0; Index < Total; ++Index)
	{
		// 비워 둘 자리와 겹쳐도 난수를 쓰는 횟수는 같아서 나머지 배치가 바뀌지 않음
		const float X = Random.FRandRange(-HalfLength + EdgeMargin, HalfLength - EdgeMargin);
		const float Y = Random.FRandRange(-HalfWidth + EdgeMargin, HalfWidth - EdgeMargin);
		const float Yaw = Random.FRandRange(0.0f, 360.0f);
		const float Scale = Random.FRandRange(MinScale, MaxScale);

		bool bBlocked = false;
		for (const FVector& Spot : KeepClearSpots)
		{
			bBlocked |= FVector2D::Distance(FVector2D(X, Y), FVector2D(Spot.X, Spot.Y)) < Spot.Z + Clearance;
		}
		for (const float WallX : DividerX)
		{
			bBlocked |= FMath::Abs(X - WallX) < 160.0f + Clearance;
		}
		if (!bBlocked)
		{
			Part->AddInstance(FTransform(FRotator(0.0f, Yaw, 0.0f), FVector(X, Y, Z), FVector(Scale)));
		}
	}
}

void ARootDungeonInterior::AddBlocker(const FVector& Center, const FVector& Size, float Yaw)
{
	Blockers->AddInstance(FTransform(FRotator(0.0f, Yaw, 0.0f), Center, Size / 100.0f));
}
