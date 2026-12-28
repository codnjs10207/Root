#include "Dungeon/RootDungeonInterior.h"

#include "Components/BoxComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/PostProcessComponent.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Dungeon/RootDungeonSpawnComponent.h"
#include "Dungeon/RootPowerLine.h"
#include "Engine/StaticMesh.h"
#include "Engine/TextureCube.h"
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
	// 던전 안쪽 공간의 절반 길이와 절반 폭
	constexpr float HalfLength = 3200.0f;
	constexpr float HalfWidth = 1600.0f;

	constexpr float ModuleSize = 400.0f;

	// 벽 한 층의 높이. 하역장과 동력 제어실은 두 층으로 쌓음
	constexpr float StoryHeight = 700.0f;

	// 구역마다 다른 천장 높이. 하역장은 높고, 회로 정비실은 낮고, 동력 제어실이 가장 높음
	constexpr float DockHeight = 1200.0f;
	constexpr float CircuitHeight = 430.0f;
	constexpr float HallHeight = 1400.0f;

	// 구역을 나누는 벽의 X 위치와 문이 지나가는 폭의 절반
	constexpr float DividerX[] = { 100.0f, 1400.0f };
	constexpr float HalfGateWidth = 150.0f;
	constexpr float HalfDividerDepth = 45.0f;

	// 문에서 이만큼 벗어나야 다음 구역에 들어선 것으로 봄
	constexpr float PlaceNameMargin = 120.0f;

	// 천장 철골의 두께. 전선과 매달린 등을 철골 아랫면에 붙임
	constexpr float CeilingBeamDepth = 48.0f;

	// 장식이 튀어나온 벽 안쪽까지의 두께
	constexpr float WallDepth = 40.0f;

	// 등이 붙는 세로 철골의 앞면까지의 두께
	constexpr float RibDepth = 36.0f;

	// 계단 한 개가 오르는 높이와 바닥에서 차지하는 길이, 폭
	constexpr float StairRise = 300.0f;
	constexpr float StairRun = 520.0f;
	constexpr float StairWidth = 200.0f;

	// 철제 발판의 두께와 난간이 막는 높이. 뛰어오르는 높이(약 103)에 캡슐의 둥근 바닥이 타고 넘는 만큼을 더해 점프로 넘지 못함
	constexpr float DeckDepth = 22.0f;
	constexpr float RailingHeight = 180.0f;

	// 동력 제어실의 구덩이. 가운데에는 다리가 지나가고 다리 밑으로 양쪽이 이어짐
	constexpr float PitMinX = 2000.0f;
	constexpr float PitMaxX = 2800.0f;
	constexpr float PitHalfWidth = 1200.0f;
	constexpr float CausewayHalfWidth = 400.0f;
	constexpr float PitDepth = 300.0f;

	// 구덩이에서 천장까지 솟은 발전기 두 대. Y는 양쪽에 대칭으로 놓음
	constexpr float TurbineX = 2400.0f;
	constexpr float TurbineY = 830.0f;
	constexpr float TurbineRadius = 210.0f;
	constexpr float RotorHeight = 485.0f;

	enum class EStructure : uint8
	{
		Container,
		ContainerOpen,
		Deck,
		DeckNarrow,
		Railing,
		Stair,
		Post,
		Track,
		Cart,
		Crane,
		Hoist,
		Rack,
		Tray,
		Strip,
		Turbine,
		Arch,
		Coil,
		Count
	};
	const TCHAR* const StructureNames[] =
	{
		TEXT("Container"), TEXT("ContainerOpen"), TEXT("Deck"), TEXT("DeckNarrow"), TEXT("Railing"), TEXT("Stair"),
		TEXT("Post"), TEXT("Track"), TEXT("Cart"), TEXT("Crane"), TEXT("Hoist"), TEXT("Rack"), TEXT("Tray"), TEXT("Strip"),
		TEXT("Turbine"), TEXT("Arch"), TEXT("Coil")
	};
	static_assert(UE_ARRAY_COUNT(StructureNames) == static_cast<int32>(EStructure::Count));

	const FLinearColor FillColor(1.0f, 0.93f, 0.85f);
	const FLinearColor RedColor(1.0f, 0.12f, 0.05f);
	const FLinearColor AmberColor(1.0f, 0.58f, 0.27f);
	const FLinearColor CircuitColor(0.50f, 1.0f, 0.72f);
	const FLinearColor TurbineColor(1.0f, 0.66f, 0.34f);

	const FVector FillLocations[] =
	{
		{ -2550.0f, 200.0f, 820.0f }, { -1550.0f, -150.0f, 1000.0f }, { -420.0f, -520.0f, 900.0f },
		{ 1650.0f, 0.0f, 900.0f }, { 2400.0f, 0.0f, 1150.0f }, { 3000.0f, 0.0f, 900.0f }
	};

	// 정비실은 낮은 천장 밑에서 초록빛으로 비춤
	const FVector CircuitLightLocations[] =
	{
		{ 255.0f, 0.0f, 340.0f }, { 1010.0f, 0.0f, 340.0f }, { 900.0f, 600.0f, 340.0f }, { 400.0f, 1330.0f, 330.0f },
		{ 1240.0f, 1250.0f, 330.0f }, { 300.0f, -520.0f, 330.0f }, { 1100.0f, -480.0f, 330.0f }, { 700.0f, -1350.0f, 330.0f }
	};

	// 구덩이 바닥에서 올라오는 빛과 발전기 창 안의 빛
	const FVector TurbineLightLocations[] =
	{
		{ 2130.0f, 700.0f, -130.0f }, { 2690.0f, 900.0f, -130.0f }, { 2130.0f, -700.0f, -130.0f }, { 2690.0f, -900.0f, -130.0f },
		{ 2200.0f, 0.0f, -150.0f }, { 2600.0f, 0.0f, -150.0f }, { TurbineX, TurbineY, 190.0f }, { TurbineX, -TurbineY, 190.0f }
	};

	const FVector RedLampLocations[] =
	{
		{ -1300.0f, -520.0f, 250.0f }, { -1300.0f, 640.0f, 250.0f }, { -1900.0f, -1330.0f, 246.0f }, { -700.0f, 1330.0f, 246.0f }
	};

	// X 위치, 바라보는 방향(1이면 왼쪽 벽, -1이면 오른쪽 벽), 높이. 벽의 세로 철골에 붙음
	const FVector AmberLampSpots[] =
	{
		{ -2786.0f, 1.0f, 470.0f }, { -1186.0f, 1.0f, 540.0f }, { -414.0f, 1.0f, 205.0f }, { -2414.0f, -1.0f, 470.0f }, { -1214.0f, -1.0f, 205.0f },
		{ -814.0f, -1.0f, 540.0f }, { 1986.0f, 1.0f, 560.0f }, { 2814.0f, 1.0f, 205.0f }, { 2014.0f, -1.0f, 560.0f }, { 2786.0f, -1.0f, 205.0f }
	};

	// 아래 목록들은 위치의 Z 대신 회전 각도를 담음
	const FVector ContainerSpots[] =
	{
		{ -1960.0f, -660.0f, 6.0f }, { -740.0f, -660.0f, 88.0f }, { -560.0f, 610.0f, -12.0f }
	};
	const FVector StackedContainerSpots[] =
	{
		{ -1935.0f, -668.0f, -5.0f }, { -600.0f, 600.0f, 7.0f }
	};
	// 문이 열려 있어 가운데로 지나갈 수 있는 컨테이너
	const FVector OpenContainerSpots[] =
	{
		{ -1780.0f, 640.0f, 4.0f }
	};

	// 정비실의 미로를 이루는 캐비닛
	const FVector RackSpots[] =
	{
		{ 560.0f, 300.0f, 0.0f }, { 560.0f, -300.0f, 180.0f }, { 350.0f, 700.0f, 180.0f }, { 1140.0f, 640.0f, 90.0f }, { 1140.0f, 1040.0f, -90.0f },
		{ 700.0f, 1110.0f, 0.0f }, { 750.0f, -720.0f, 0.0f }, { 1150.0f, -720.0f, 180.0f }, { 350.0f, -1130.0f, 0.0f }, { 1010.0f, -1130.0f, 180.0f }, { 1140.0f, -60.0f, 90.0f }
	};
	const FVector StripSpots[] =
	{
		{ 360.0f, 0.0f, 0.0f }, { 860.0f, 0.0f, 0.0f }, { 900.0f, 600.0f, 90.0f }, { 255.0f, 440.0f, 90.0f }, { 255.0f, -500.0f, 90.0f },
		{ 460.0f, 905.0f, 0.0f }, { 880.0f, 1330.0f, 0.0f }, { 560.0f, -930.0f, 0.0f }, { 1010.0f, -930.0f, 0.0f }, { 1010.0f, -480.0f, 0.0f }
	};
	const FVector TraySpots[] =
	{
		{ 350.0f, 120.0f, 0.0f }, { 750.0f, 120.0f, 0.0f }, { 1150.0f, 250.0f, 0.0f }, { 260.0f, -700.0f, 90.0f },
		{ 970.0f, 420.0f, 90.0f }, { 970.0f, 820.0f, 90.0f }, { 970.0f, 1220.0f, 90.0f }, { 750.0f, -500.0f, 0.0f }, { 1150.0f, -500.0f, 0.0f }
	};
	const FVector CoilSpots[] =
	{
		{ 1530.0f, 1290.0f, 200.0f }, { 1530.0f, -1290.0f, 160.0f }, { 3070.0f, 1090.0f, 250.0f }, { 3070.0f, -1090.0f, 110.0f }
	};

	const FVector HeapSpots[] =
	{
		{ -3010.0f, 700.0f, 0.0f }, { -2990.0f, -820.0f, 10.0f }, { -300.0f, 1380.0f, -100.0f }, { -1330.0f, -1420.0f, 90.0f }
	};
	const FVector FallenBeamSpots[] =
	{
		{ -2620.0f, 1600.0f, -90.0f }, { 98.0f, -960.0f, 180.0f }, { 3200.0f, 760.0f, 180.0f }
	};
	const FVector BigPipeSpots[] =
	{
		{ -1080.0f, 1010.0f, -14.0f }, { -330.0f, -990.0f, 12.0f }
	};
	const FVector StandingDrumSpots[] =
	{
		{ -2700.0f, -1500.0f, 10.0f }, { -2630.0f, -1440.0f, 70.0f }, { -420.0f, -1480.0f, 30.0f }, { 220.0f, 1490.0f, 0.0f },
		{ -1500.0f, 1500.0f, 50.0f }, { -1440.0f, 1440.0f, 20.0f }, { -1190.0f, -1060.0f, 80.0f }, { 2760.0f, 1500.0f, 40.0f }
	};
	const FVector FallenDrumSpots[] =
	{
		{ -2560.0f, -1330.0f, 35.0f }, { -520.0f, -1390.0f, 110.0f }, { -1360.0f, 1360.0f, 160.0f }, { 2690.0f, 1440.0f, 130.0f }
	};

	// 광석, 적, 문, 장치가 있어 잔해로 가리면 안 되는 자리. Z는 비워 둘 반지름
	const FVector KeepClearSpots[] =
	{
		{ -2700.0f, 0.0f, 260.0f }, { -2400.0f, 0.0f, 120.0f }, { -100.0f, -300.0f, 130.0f }, { 100.0f, 0.0f, 200.0f },
		{ 600.0f, 0.0f, 150.0f }, { 900.0f, 400.0f, 130.0f }, { 900.0f, 600.0f, 130.0f }, { 900.0f, 800.0f, 130.0f },
		{ 1400.0f, 0.0f, 200.0f }, { 2600.0f, 0.0f, 130.0f }, { 2980.0f, 0.0f, 260.0f }
	};

	float GetCeilingHeight(float X)
	{
		if (X < DividerX[0])
		{
			return DockHeight;
		}
		return X < DividerX[1] ? CircuitHeight : HallHeight;
	}

	bool IsInPit(float X, float Y)
	{
		return X > PitMinX && X < PitMaxX && FMath::Abs(Y) < PitHalfWidth;
	}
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
	static ConstructorHelpers::FObjectFinder<UStaticMesh> HangWireMesh(TEXT("/Game/Root/Art/Dungeon/SM_Dungeon_HangWire.SM_Dungeon_HangWire"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> LoosePanelMesh(TEXT("/Game/Root/Art/Dungeon/SM_Dungeon_LoosePanel.SM_Dungeon_LoosePanel"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> RotorMesh(TEXT("/Game/Root/Art/Dungeon/SM_Dungeon_Rotor.SM_Dungeon_Rotor"));

	Blockers = CreatePart(TEXT("Blockers"), CubeMesh.Object);
	Blockers->SetCollisionProfileName(TEXT("BlockAll"));
	Blockers->SetCanEverAffectNavigation(true);
	Blockers->SetVisibility(false);
	Blockers->SetCastShadow(false);

	// 난간은 사람과 적만 막고, 카메라와 화살은 지나가게 함
	LowBlockers = CreatePart(TEXT("LowBlockers"), CubeMesh.Object);
	LowBlockers->SetCollisionProfileName(TEXT("BlockAll"));
	LowBlockers->SetCollisionResponseToAllChannels(ECR_Ignore);
	LowBlockers->SetCollisionResponseToChannel(ECC_Pawn, ECR_Block);
	LowBlockers->SetCanEverAffectNavigation(true);
	LowBlockers->SetVisibility(false);
	LowBlockers->SetCastShadow(false);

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
	// 바닥에 흩어진 작은 조각은 등마다 그림자를 그리는 값에 비해 보이는 차이가 없음
	for (UInstancedStaticMeshComponent* Part : { MetalScraps, Rubble, FloorCables })
	{
		Part->SetCastShadow(false);
	}
	HangingWires = CreatePart(TEXT("HangingWires"), HangWireMesh.Object);
	LoosePanels = CreatePart(TEXT("LoosePanels"), LoosePanelMesh.Object);

	// 지도는 위에서 찍으므로, 구역마다 높이가 다른 천장이 다른 구역을 가리지 않게 함
	Ceilings->SetHiddenInSceneCapture(true);

	for (const TCHAR* StructureName : StructureNames)
	{
		const FString MeshName = FString::Printf(TEXT("SM_Dungeon_%s"), StructureName);
		ConstructorHelpers::FObjectFinder<UStaticMesh> StructureMesh(*FString::Printf(TEXT("/Game/Root/Art/Dungeon/%s.%s"), *MeshName, *MeshName));
		UInstancedStaticMeshComponent* Structure = CreatePart(*FString::Printf(TEXT("Structure%s"), StructureName), StructureMesh.Object);
		Structures.Add(Structure);
	}

	for (const float Side : { -1.0f, 1.0f })
	{
		UStaticMeshComponent* Rotor = CreateDefaultSubobject<UStaticMeshComponent>(Side < 0.0f ? TEXT("LeftRotor") : TEXT("RightRotor"));
		Rotor->SetupAttachment(SceneRoot);
		Rotor->SetMobility(EComponentMobility::Movable);
		Rotor->SetRelativeLocation(FVector(TurbineX, Side * TurbineY, RotorHeight - PitDepth));
		Rotor->SetStaticMesh(RotorMesh.Object);
		Rotor->SetCollisionProfileName(TEXT("NoCollision"));
		Rotor->SetCanEverAffectNavigation(false);
		Rotors.Add(Rotor);
	}

	const auto CreateLights = [this](const TCHAR* Prefix, TConstArrayView<FVector> Locations, const FLinearColor& Color, float Radius,
		TArray<TObjectPtr<UPointLightComponent>>& OutLights)
	{
		for (int32 Index = 0; Index < Locations.Num(); ++Index)
		{
			OutLights.Add(CreateLight(*FString::Printf(TEXT("%s%d"), Prefix, Index), Locations[Index], Color, Radius));
		}
	};
	CreateLights(TEXT("FillLight"), FillLocations, FillColor, 2600.0f, FillLights);
	CreateLights(TEXT("CircuitLight"), CircuitLightLocations, CircuitColor, 950.0f, CircuitLights);
	CreateLights(TEXT("TurbineLight"), TurbineLightLocations, TurbineColor, 1300.0f, TurbineLights);
	for (int32 Index = 0; Index < UE_ARRAY_COUNT(RedLampLocations); ++Index)
	{
		const FVector Location = RedLampLocations[Index] - FVector(0.0f, 0.0f, 165.0f);
		RedLights.Add(CreateLight(*FString::Printf(TEXT("RedLight%d"), Index), Location, RedColor, 1000.0f));
	}
	for (int32 Index = 0; Index < UE_ARRAY_COUNT(AmberLampSpots); ++Index)
	{
		const FVector& Spot = AmberLampSpots[Index];
		const FVector Location(Spot.X, -Spot.Y * (HalfWidth - 110.0f), Spot.Z);
		AmberLights.Add(CreateLight(*FString::Printf(TEXT("AmberLight%d"), Index), Location, AmberColor, 1000.0f));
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
	ExposureBounds->SetRelativeLocation(FVector(0.0f, 0.0f, (HallHeight - PitDepth) * 0.5f));
	ExposureBounds->SetBoxExtent(FVector(HalfLength + 100.0f, HalfWidth + 100.0f, (HallHeight + PitDepth) * 0.5f + 50.0f));
	ExposureBounds->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	ExposureBounds->SetCollisionResponseToAllChannels(ECR_Ignore);
	ExposureBounds->SetGenerateOverlapEvents(false);
	ExposureBounds->SetCanEverAffectNavigation(false);

	Exposure = CreateDefaultSubobject<UPostProcessComponent>(TEXT("Exposure"));
	Exposure->SetupAttachment(ExposureBounds);
	Exposure->bUnbound = false;
	Exposure->BlendRadius = 0.0f;
	Exposure->Priority = 10.0f;
	static ConstructorHelpers::FObjectFinder<UTextureCube> AmbientCube(TEXT("/Engine/EngineResources/GrayTextureCube.GrayTextureCube"));
	Exposure->Settings.AmbientCubemap = AmbientCube.Object;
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
	// 빛이 안개를 물들이면 화면이 뿌옇게 되어 산란을 줄임
	Light->SetVolumetricScatteringIntensity(0.05f);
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
		FloorCables, HangingWires, LoosePanels
	};
	for (UInstancedStaticMeshComponent* Part : Parts)
	{
		Part->ClearInstances();
	}
	LowBlockers->ClearInstances();
	for (UInstancedStaticMeshComponent* Structure : Structures)
	{
		Structure->ClearInstances();
	}

	PlaceShell();
	PlaceDock();
	PlaceCircuitRoom();
	PlacePowerHall();
	PlaceDecorations();
	PlaceWreckage();
	ScatterClutter();
	TintZones();

	for (UPointLightComponent* Light : FillLights)
	{
		// 동력 제어실은 칠이 밝아 조금 덜 비춤
		const bool bInHall = Light->GetRelativeLocation().X > RootDungeonLayout::DividerX[1];
		Light->SetIntensity(bInHall ? FillIntensity * 0.8f : FillIntensity);
	}
	for (UPointLightComponent* Light : RedLights)
	{
		Light->SetIntensity(RedIntensity);
	}
	for (UPointLightComponent* Light : AmberLights)
	{
		Light->SetIntensity(AmberIntensity);
	}
	for (UPointLightComponent* Light : CircuitLights)
	{
		Light->SetIntensity(CircuitIntensity);
	}
	for (UPointLightComponent* Light : TurbineLights)
	{
		Light->SetIntensity(TurbineIntensity);
	}

	// 어두운 곳을 자동으로 밝히지 않도록 노출을 고정. 자동 노출의 최소, 최대 값은 프로젝트 설정에 따라 단위가 달라지므로 수동 방식을 사용
	FPostProcessSettings& Settings = Exposure->Settings;
	Settings.bOverride_AutoExposureMethod = true;
	Settings.AutoExposureMethod = AEM_Manual;
	Settings.bOverride_AutoExposureApplyPhysicalCameraExposure = true;
	Settings.AutoExposureApplyPhysicalCameraExposure = false;
	Settings.bOverride_AutoExposureBias = true;
	Settings.AutoExposureBias = FMath::Log2(Brightness);

	Settings.bOverride_AmbientCubemapIntensity = true;
	Settings.AmbientCubemapIntensity = AmbientIntensity;
	Settings.bOverride_AmbientCubemapTint = true;
	Settings.AmbientCubemapTint = FLinearColor(1.0f, 0.98f, 0.90f);
	Settings.bOverride_AmbientOcclusionIntensity = true;
	Settings.AmbientOcclusionIntensity = 1.0f;
	Settings.bOverride_AmbientOcclusionRadius = true;
	Settings.AmbientOcclusionRadius = 120.0f;
	Settings.bOverride_AmbientOcclusionPower = true;
	Settings.AmbientOcclusionPower = 2.0f;
	Settings.bOverride_ScreenSpaceReflectionIntensity = true;
	Settings.ScreenSpaceReflectionIntensity = 100.0f;
	Settings.bOverride_ScreenSpaceReflectionQuality = true;
	Settings.ScreenSpaceReflectionQuality = 100.0f;
	Settings.bOverride_ScreenSpaceReflectionMaxRoughness = true;
	Settings.ScreenSpaceReflectionMaxRoughness = 0.8f;
}

void ARootDungeonInterior::BeginPlay()
{
	using namespace RootDungeonLayout;

	// 광석과 적이 바닥뿐 아니라 발판 위와 구덩이 바닥에도 나오게 함. 계단이 닿는 쪽은 길이 막히지 않게 비움
	const TArray<FRootDungeonFloor> RaisedFloors =
	{
		{ FBox2D(FVector2D(-2150.0, -HalfWidth), FVector2D(-300.0, -1200.0)), StairRise },
		{ FBox2D(FVector2D(-1750.0, 1200.0), FVector2D(DividerX[0], HalfWidth)), StairRise },
		{ FBox2D(FVector2D(2600.0, -HalfWidth), FVector2D(HalfLength, -1200.0)), StairRise },
		{ FBox2D(FVector2D(2600.0, 1200.0), FVector2D(HalfLength, HalfWidth)), StairRise },
		{ FBox2D(FVector2D(PitMinX, -PitHalfWidth), FVector2D(PitMaxX, PitHalfWidth)), -PitDepth }
	};
	const TArray<FBox2D> Holes =
	{
		FBox2D(FVector2D(PitMinX, -PitHalfWidth), FVector2D(PitMaxX, -CausewayHalfWidth)),
		FBox2D(FVector2D(PitMinX, CausewayHalfWidth), FVector2D(PitMaxX, PitHalfWidth)),

		// 선로 위와, 계단을 오르내리는 앞자리
		FBox2D(FVector2D(-2300.0, -29.0), FVector2D(DividerX[0], 149.0)),
		FBox2D(FVector2D(-2880.0, -1400.0), FVector2D(-2820.0, -1200.0)),
		FBox2D(FVector2D(-2480.0, 1200.0), FVector2D(-2420.0, 1400.0)),
		FBox2D(FVector2D(1820.0, -HalfWidth), FVector2D(1880.0, -1400.0)),
		FBox2D(FVector2D(1820.0, 1400.0), FVector2D(1880.0, HalfWidth)),
		FBox2D(FVector2D(1940.0, -PitHalfWidth), FVector2D(PitMinX, -1000.0)),
		FBox2D(FVector2D(1940.0, 1000.0), FVector2D(PitMinX, PitHalfWidth)),
		FBox2D(FVector2D(PitMaxX, -600.0), FVector2D(2860.0, -CausewayHalfWidth)),
		FBox2D(FVector2D(PitMaxX, CausewayHalfWidth), FVector2D(2860.0, 600.0))
	};
	Spawner->SetLayout(FVector2D(HalfLength, HalfWidth), DividerX, RaisedFloors, Holes);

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
		Center.Z += Dust->Settings.Extent.Z - PlayerPawn->GetSimpleCollisionHalfHeight();
		Dust->SetWorldLocation(Center);
		Dust->Advance(DeltaSeconds);
	}

	// 동력선을 모두 고치기 전에는 발전기가 힘없이 돎
	const float TargetSpeed = ARootPowerLine::AreAllRestored(GetWorld()) ? 150.0f : 14.0f;
	RotorSpeed = FMath::FInterpTo(RotorSpeed, TargetSpeed, DeltaSeconds, 0.6f);
	for (UStaticMeshComponent* Rotor : Rotors)
	{
		Rotor->AddLocalRotation(FRotator(0.0f, RotorSpeed * DeltaSeconds, 0.0f));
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

void ARootDungeonInterior::TintZones()
{
	using namespace RootDungeonLayout;

	// 하역장은 바랜 파랑, 정비실은 초록, 제어실은 누런 칠. 머티리얼(M_DungeonReal)이 이 값을 칠한 면에만 곱함
	const FLinearColor ZoneColors[] =
	{
		FLinearColor(0.80f, 0.93f, 1.12f),
		FLinearColor(0.86f, 1.12f, 0.92f),
		FLinearColor(1.32f, 1.04f, 0.70f)
	};

	TInlineComponentArray<UInstancedStaticMeshComponent*> Parts(this);
	for (UInstancedStaticMeshComponent* Part : Parts)
	{
		if (Part == Blockers || Part == LowBlockers)
		{
			continue;
		}
		Part->SetNumCustomDataFloats(3);
		for (int32 Index = 0; Index < Part->GetInstanceCount(); ++Index)
		{
			FTransform Transform;
			Part->GetInstanceTransform(Index, Transform);
			const double X = Transform.GetLocation().X;
			const FLinearColor& Color = ZoneColors[X < DividerX[0] ? 0 : X < DividerX[1] ? 1 : 2];
			Part->SetCustomData(Index, MakeArrayView(&Color.R, 3));
		}
		Part->MarkRenderStateDirty();
	}
}

void ARootDungeonInterior::PlaceShell()
{
	using namespace RootDungeonLayout;

	const int32 CountX = FMath::RoundToInt(HalfLength * 2.0f / ModuleSize);
	const int32 CountY = FMath::RoundToInt(HalfWidth * 2.0f / ModuleSize);

	for (int32 X = 0; X < CountX; ++X)
	{
		const float CenterX = -HalfLength + ModuleSize * (X + 0.5f);
		const bool bTall = CenterX < DividerX[0] || CenterX + ModuleSize * 0.5f > DividerX[1];
		for (int32 Y = 0; Y < CountY; ++Y)
		{
			const float CenterY = -HalfWidth + ModuleSize * (Y + 0.5f);

			// 같은 무늬가 줄지어 보이지 않도록 판마다 돌리고 철망 바닥을 드문드문 섞음
			UInstancedStaticMeshComponent* Floor = (X * 5 + Y * 3) % 11 == 0 ? GrateFloors : PlainFloors;
			const float Yaw = 90.0f * ((X * 3 + Y * 7 + X * Y) % 4);
			const float FloorHeight = IsInPit(CenterX, CenterY) ? -PitDepth : 0.0f;
			Floor->AddInstance(FTransform(FRotator(0.0f, Yaw, 0.0f), FVector(CenterX, CenterY, FloorHeight)));
			if (bTall)
			{
				Ceilings->AddInstance(FTransform(FVector(CenterX, CenterY, CenterX < DividerX[0] ? DockHeight : HallHeight)));
			}
		}

		for (int32 Story = 0; Story < (bTall ? 2 : 1); ++Story)
		{
			const float Z = StoryHeight * Story;
			((X + Story) % 3 == 1 ? GearWalls : PlainWalls)->AddInstance(FTransform(FRotator(0.0f, 90.0f, 0.0f), FVector(CenterX, -HalfWidth, Z)));
			((X + Story) % 3 == 2 ? GearWalls : PlainWalls)->AddInstance(FTransform(FRotator(0.0f, -90.0f, 0.0f), FVector(CenterX, HalfWidth, Z)));
		}
	}

	// 하역장의 천장은 칸막이 벽에서 끝나므로 남는 폭을 한 줄 더 덮음
	for (int32 Y = 0; Y < CountY; ++Y)
	{
		const float CenterY = -HalfWidth + ModuleSize * (Y + 0.5f);
		Ceilings->AddInstance(FTransform(FVector(ModuleSize * 0.5f, CenterY, DockHeight)));
		for (int32 Story = 0; Story < 2; ++Story)
		{
			const float Z = StoryHeight * Story;
			UInstancedStaticMeshComponent* Wall = (Y + Story) % 3 == 1 ? GearWalls : PlainWalls;
			Wall->AddInstance(FTransform(FVector(-HalfLength, CenterY, Z)));
			Wall->AddInstance(FTransform(FRotator(0.0f, 180.0f, 0.0f), FVector(HalfLength, CenterY, Z)));
		}

		// 문틀보다 높은 곳의 칸막이 벽
		(Y % 3 == 0 ? GearWalls : PlainWalls)->AddInstance(FTransform(FRotator(0.0f, 180.0f, 0.0f), FVector(DividerX[0] - 2.0f, CenterY, StoryHeight)));
		(Y % 3 == 1 ? GearWalls : PlainWalls)->AddInstance(FTransform(FVector(DividerX[1] + 2.0f, CenterY, StoryHeight)));
	}

	// 바깥을 막는 바닥, 천장, 벽. 구덩이가 있는 자리는 바닥을 비움
	constexpr float FloorDepth = PitDepth + 50.0f;
	constexpr float OuterX = HalfLength + 100.0f;
	constexpr float OuterY = HalfWidth + 100.0f;
	AddBlocker(FVector((PitMinX - OuterX) * 0.5f, 0.0f, FloorDepth * -0.5f), FVector(PitMinX + OuterX, OuterY * 2.0f, FloorDepth));
	AddBlocker(FVector((PitMaxX + OuterX) * 0.5f, 0.0f, FloorDepth * -0.5f), FVector(OuterX - PitMaxX, OuterY * 2.0f, FloorDepth));
	for (const float Side : { -1.0f, 1.0f })
	{
		AddBlocker(FVector((PitMinX + PitMaxX) * 0.5f, Side * (PitHalfWidth + OuterY) * 0.5f, FloorDepth * -0.5f),
			FVector(PitMaxX - PitMinX, OuterY - PitHalfWidth, FloorDepth));
	}

	const float RoomEdges[] = { -OuterX, DividerX[0], DividerX[1], OuterX };
	for (int32 Room = 0; Room < 3; ++Room)
	{
		const float Middle = (RoomEdges[Room] + RoomEdges[Room + 1]) * 0.5f;
		AddBlocker(FVector(Middle, 0.0f, GetCeilingHeight(Middle) + 50.0f), FVector(RoomEdges[Room + 1] - RoomEdges[Room], OuterY * 2.0f, 100.0f));
	}

	constexpr float OuterThickness = 100.0f + WallDepth;
	constexpr float OuterOffset = 100.0f - OuterThickness * 0.5f;
	for (const float Side : { -1.0f, 1.0f })
	{
		AddBlocker(FVector(0.0f, Side * (HalfWidth + OuterOffset), HallHeight * 0.5f), FVector(OuterX * 2.0f, OuterThickness, HallHeight));
		AddBlocker(FVector(Side * (HalfLength + OuterOffset), 0.0f, HallHeight * 0.5f), FVector(OuterThickness, OuterY * 2.0f, HallHeight));
	}

	// 문이 있는 칸막이 벽. 앞뒤 양쪽에 벽을 붙이고 문 둘레는 틀로 덮음
	constexpr int32 PanelsPerSide = 4;
	const float SideWidth = HalfWidth - HalfGateWidth;
	const float PanelWidth = SideWidth / PanelsPerSide;
	const FVector PanelScale(1.0f, PanelWidth / ModuleSize, 1.0f);
	for (const float CenterX : DividerX)
	{
		GateFrames->AddInstance(FTransform(FVector(CenterX, 0.0f, 0.0f)));
		AddBlocker(FVector(CenterX, 0.0f, (HallHeight + 300.0f) * 0.5f), FVector(HalfDividerDepth * 2.0f, HalfGateWidth * 2.0f, HallHeight - 300.0f));

		for (const float Side : { -1.0f, 1.0f })
		{
			AddBlocker(FVector(CenterX, Side * (HalfGateWidth + SideWidth * 0.5f), HallHeight * 0.5f), FVector(HalfDividerDepth * 2.0f, SideWidth, HallHeight));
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

void ARootDungeonInterior::PlaceDock()
{
	using namespace RootDungeonLayout;

	const auto Add = [this](EStructure Structure, const FVector& Location, float Yaw = 0.0f, const FVector& Scale = FVector::OneVector)
	{
		AddStructure(static_cast<int32>(Structure), Location, Yaw, Scale);
	};
	const FVector ContainerSize(610.0f, 245.0f, 260.0f);

	for (const FVector& Spot : ContainerSpots)
	{
		Add(EStructure::Container, FVector(Spot.X, Spot.Y, 0.0f), Spot.Z);
		AddBlocker(FVector(Spot.X, Spot.Y, ContainerSize.Z * 0.5f), ContainerSize, Spot.Z);
	}
	for (const FVector& Spot : StackedContainerSpots)
	{
		Add(EStructure::Container, FVector(Spot.X, Spot.Y, ContainerSize.Z), Spot.Z);
		AddBlocker(FVector(Spot.X, Spot.Y, ContainerSize.Z * 1.5f), ContainerSize, Spot.Z);
	}
	for (const FVector& Spot : OpenContainerSpots)
	{
		const FRotator Facing(0.0f, Spot.Z, 0.0f);
		const FVector Location(Spot.X, Spot.Y, 0.0f);
		Add(EStructure::ContainerOpen, Location, Spot.Z);
		for (const float Side : { -1.0f, 1.0f })
		{
			AddBlocker(Location + Facing.RotateVector(FVector(0.0f, Side * 116.0f, 130.0f)), FVector(610.0f, 14.0f, 260.0f), Spot.Z);
		}
		AddBlocker(Location + FVector(0.0f, 0.0f, 255.0f), FVector(610.0f, 245.0f, 12.0f), Spot.Z);
		AddBlocker(Location + FVector(0.0f, 0.0f, 6.0f), FVector(600.0f, 230.0f, 12.0f), Spot.Z);

		// 양 끝에 활짝 열린 문짝
		for (const float End : { -1.0f, 1.0f })
		{
			AddBlocker(Location + Facing.RotateVector(FVector(End * 342.0f, -168.0f, 130.0f)), FVector(60.0f, 72.0f, 260.0f), Spot.Z);
			AddBlocker(Location + Facing.RotateVector(FVector(End * 327.0f, 183.0f, 130.0f)), FVector(30.0f, 66.0f, 260.0f), Spot.Z);
		}
	}

	// 양쪽 벽을 따라가는 2층 발판. 시작 X, 끝 X, 벽의 방향
	constexpr float DeckEdge = HalfWidth - ModuleSize;
	constexpr float BridgeX = -1300.0f;
	constexpr float HalfBridge = 100.0f;
	for (const FVector& Row : { FVector(-2300.0f, -300.0f, -1.0f), FVector(-1900.0f, DividerX[0], 1.0f) })
	{
		const double DeckY = Row.Z * (HalfWidth - ModuleSize * 0.5f);
		const double EdgeY = Row.Z * DeckEdge;
		for (double X = Row.X + ModuleSize * 0.5f; X < Row.Y; X += ModuleSize)
		{
			Add(EStructure::Deck, FVector(X, DeckY, StairRise), Row.Z > 0.0f ? 180.0f : 0.0f);
			const FVector PostLocation(X - ModuleSize * 0.5f + 14.0f, EdgeY + Row.Z * 24.0f, 0.0f);
			Add(EStructure::Post, PostLocation);
			AddBlocker(PostLocation + FVector(0.0f, 0.0f, 138.0f), FVector(36.0f, 36.0f, 276.0f));
		}
		AddBlocker(FVector((Row.X + Row.Y) * 0.5f, DeckY, StairRise - DeckDepth * 0.5f), FVector(Row.Y - Row.X, ModuleSize, DeckDepth));

		// 다리와 계단이 닿는 곳은 난간을 비움
		AddRailing(FVector(Row.X, EdgeY, StairRise), FVector(BridgeX - HalfBridge, EdgeY, StairRise));
		AddRailing(FVector(BridgeX + HalfBridge, EdgeY, StairRise), FVector(FMath::Min<double>(Row.Y, DividerX[0] - HalfDividerDepth), EdgeY, StairRise));
		AddRailing(FVector(Row.X, EdgeY + Row.Z * StairWidth, StairRise), FVector(Row.X, Row.Z * (HalfWidth - WallDepth), StairRise));
		AddStair(FVector(Row.X - StairRun, EdgeY + Row.Z * StairWidth * 0.5f, 0.0f), 0.0f);
	}
	AddRailing(FVector(-300.0f, -DeckEdge, StairRise), FVector(-300.0f, WallDepth - HalfWidth, StairRise));

	// 하역장을 가로지르는 다리
	for (float Y = ModuleSize * 0.5f - DeckEdge; Y < DeckEdge; Y += ModuleSize)
	{
		Add(EStructure::DeckNarrow, FVector(BridgeX, Y, StairRise), 90.0f);
	}
	AddBlocker(FVector(BridgeX, 0.0f, StairRise - DeckDepth * 0.5f), FVector(HalfBridge * 2.0f, DeckEdge * 2.0f, DeckDepth));
	for (const float Side : { -1.0f, 1.0f })
	{
		AddRailing(FVector(BridgeX + Side * HalfBridge, -DeckEdge, StairRise), FVector(BridgeX + Side * HalfBridge, DeckEdge, StairRise));
		for (const float PostY : { -230.0f, 330.0f })
		{
			Add(EStructure::Post, FVector(BridgeX + Side * 76.0f, PostY, 0.0f), 90.0f);
			AddBlocker(FVector(BridgeX + Side * 76.0f, PostY, 138.0f), FVector(36.0f, 36.0f, 276.0f));
		}
	}

	// 가운데를 지나는 선로와 멈춘 화차. 하나는 탈선해 넘어져 있음
	for (float X = -2100.0f; X < 0.0f; X += ModuleSize)
	{
		Add(EStructure::Track, FVector(X, 60.0f, 0.0f));
	}
	Add(EStructure::Cart, FVector(-430.0f, 60.0f, 17.0f));
	AddBlocker(FVector(-430.0f, 60.0f, 70.0f), FVector(215.0f, 145.0f, 140.0f));
	Structures[static_cast<int32>(EStructure::Cart)]->AddInstance(FTransform(FRotator(0.0f, 28.0f, 84.0f), FVector(-1010.0f, -210.0f, 66.0f)));
	AddBlocker(FVector(-1040.0f, -154.0f, 65.0f), FVector(215.0f, 140.0f, 130.0f), 28.0f);

	// 천장 기중기에 매달린 컨테이너. 쇠사슬을 줄여 다리보다 높이 매닮
	constexpr float CraneX = -880.0f;
	constexpr float CraneHeight = 950.0f;
	constexpr float HookY = 60.0f;
	constexpr float LoadYaw = 24.0f;
	constexpr float LoadHeight = 372.0f;
	Add(EStructure::Crane, FVector(CraneX, 0.0f, CraneHeight));
	Add(EStructure::Hoist, FVector(CraneX, -HookY, LoadHeight + ContainerSize.Z), LoadYaw, FVector(1.0f, 1.0f, 0.6f));
	Add(EStructure::Container, FVector(CraneX, -HookY, LoadHeight), LoadYaw);
	AddBlocker(FVector(CraneX, -HookY, LoadHeight + ContainerSize.Z * 0.5f), ContainerSize, LoadYaw);
}

void ARootDungeonInterior::PlaceCircuitRoom()
{
	using namespace RootDungeonLayout;

	const auto Add = [this](EStructure Structure, const FVector& Location, float Yaw)
	{
		AddStructure(static_cast<int32>(Structure), Location, Yaw);
	};

	// 다른 구역보다 훨씬 낮은 천장
	constexpr int32 CeilingCount = 3;
	const float RoomStart = DividerX[0] + HalfDividerDepth;
	const float TileLength = (DividerX[1] - HalfDividerDepth - RoomStart) / CeilingCount;
	const int32 CountY = FMath::RoundToInt(HalfWidth * 2.0f / ModuleSize);
	for (int32 X = 0; X < CeilingCount; ++X)
	{
		for (int32 Y = 0; Y < CountY; ++Y)
		{
			Ceilings->AddInstance(FTransform(FRotator::ZeroRotator,
				FVector(RoomStart + TileLength * (X + 0.5f), -HalfWidth + ModuleSize * (Y + 0.5f), CircuitHeight), FVector(TileLength / ModuleSize, 1.0f, 1.0f)));
		}
	}

	for (const FVector& Spot : RackSpots)
	{
		Add(EStructure::Rack, FVector(Spot.X, Spot.Y, 0.0f), Spot.Z);
		AddBlocker(FVector(Spot.X, Spot.Y, CircuitHeight * 0.5f), FVector(400.0f, 96.0f, CircuitHeight), Spot.Z);
	}
	for (const FVector& Spot : StripSpots)
	{
		Add(EStructure::Strip, FVector(Spot.X, Spot.Y, 0.0f), Spot.Z);
	}
	for (const FVector& Spot : TraySpots)
	{
		Add(EStructure::Tray, FVector(Spot.X, Spot.Y, CircuitHeight - CeilingBeamDepth), Spot.Z);
	}
}

void ARootDungeonInterior::PlacePowerHall()
{
	using namespace RootDungeonLayout;

	const auto Add = [this](EStructure Structure, const FVector& Location, float Yaw = 0.0f)
	{
		AddStructure(static_cast<int32>(Structure), Location, Yaw);
	};

	// 구덩이의 바닥과 옆면. 옆면은 벽을 바닥 아래로 내려서 씀
	const float PitLength = PitMaxX - PitMinX;
	const float PitMiddle = (PitMinX + PitMaxX) * 0.5f;
	AddBlocker(FVector(PitMiddle, 0.0f, -PitDepth - 50.0f), FVector(PitLength, PitHalfWidth * 2.0f, 100.0f));

	// 옆면에서 튀어나온 배관까지 막음. 계단과 바닥에 턱이 생기지 않도록 다리 두께만큼 낮춤
	constexpr float PitWallDepth = 28.0f;
	constexpr float PitWallHeight = PitDepth - DeckDepth;
	for (const float Side : { -1.0f, 1.0f })
	{
		AddBlocker(FVector(PitMiddle + Side * (PitLength - PitWallDepth) * 0.5f, 0.0f, PitWallHeight * 0.5f - PitDepth), FVector(PitWallDepth, PitHalfWidth * 2.0f, PitWallHeight));
		AddBlocker(FVector(PitMiddle, Side * (PitHalfWidth - PitWallDepth * 0.5f), PitWallHeight * 0.5f - PitDepth), FVector(PitLength, PitWallDepth, PitWallHeight));
	}
	for (float Y = ModuleSize * 0.5f - PitHalfWidth; Y < PitHalfWidth; Y += ModuleSize)
	{
		PlainWalls->AddInstance(FTransform(FVector(PitMinX, Y, -StoryHeight)));
		PlainWalls->AddInstance(FTransform(FRotator(0.0f, 180.0f, 0.0f), FVector(PitMaxX, Y, -StoryHeight)));
	}
	for (float X = PitMinX + ModuleSize * 0.5f; X < PitMaxX; X += ModuleSize)
	{
		PlainWalls->AddInstance(FTransform(FRotator(0.0f, 90.0f, 0.0f), FVector(X, -PitHalfWidth, -StoryHeight)));
		PlainWalls->AddInstance(FTransform(FRotator(0.0f, -90.0f, 0.0f), FVector(X, PitHalfWidth, -StoryHeight)));

		// 가운데를 건너는 다리
		for (const float Side : { -1.0f, 1.0f })
		{
			Add(EStructure::Deck, FVector(X, Side * ModuleSize * 0.5f, 0.0f), Side > 0.0f ? 180.0f : 0.0f);
		}
	}
	AddBlocker(FVector(PitMiddle, 0.0f, DeckDepth * -0.5f), FVector(PitLength, CausewayHalfWidth * 2.0f, DeckDepth));

	// 위층 발판을 잇는 다리의 X 위치
	constexpr float BridgeX = 2700.0f;
	constexpr float HalfBridge = 100.0f;
	constexpr float GalleryStart = 2400.0f;
	constexpr float PitStairWidth = StairWidth;
	for (const float Side : { -1.0f, 1.0f })
	{
		AddRailing(FVector(PitMinX, Side * CausewayHalfWidth, 0.0f), FVector(PitMaxX, Side * CausewayHalfWidth, 0.0f));
		AddRailing(FVector(PitMinX, Side * PitHalfWidth, 0.0f), FVector(PitMaxX, Side * PitHalfWidth, 0.0f));

		// 구덩이로 내려가는 계단은 앞쪽 바깥 모서리와 뒤쪽 안쪽 모서리에 하나씩
		AddRailing(FVector(PitMinX, Side * CausewayHalfWidth, 0.0f), FVector(PitMinX, Side * (PitHalfWidth - PitStairWidth), 0.0f));
		AddRailing(FVector(PitMaxX, Side * (CausewayHalfWidth + PitStairWidth), 0.0f), FVector(PitMaxX, Side * PitHalfWidth, 0.0f));
		AddStair(FVector(PitMinX + StairRun, Side * (PitHalfWidth - PitStairWidth * 0.5f), -PitDepth), 180.0f);
		AddStair(FVector(PitMaxX - StairRun, Side * (CausewayHalfWidth + PitStairWidth * 0.5f), -PitDepth), 0.0f);

		const FVector CausewayPost(PitMiddle, Side * (CausewayHalfWidth - 60.0f), -PitDepth);
		Add(EStructure::Post, CausewayPost);
		AddBlocker(CausewayPost + FVector(0.0f, 0.0f, 138.0f), FVector(36.0f, 36.0f, 276.0f));

		// 발전기. 네모 상자 두 개를 겹쳐 둥근 몸통을 막음
		const FVector TurbineLocation(TurbineX, Side * TurbineY, -PitDepth);
		Add(EStructure::Turbine, TurbineLocation, Side * 20.0f);
		for (const float Yaw : { 0.0f, 45.0f })
		{
			constexpr float BoxWidth = TurbineRadius * 1.7f;
			AddBlocker(TurbineLocation + FVector(0.0f, 0.0f, (HallHeight + PitDepth) * 0.5f), FVector(BoxWidth, BoxWidth, HallHeight + PitDepth), Yaw);
		}

		// 벽을 따라가는 위층 발판과 계단
		const float DeckY = Side * (HalfWidth - ModuleSize * 0.5f);
		const float EdgeY = Side * PitHalfWidth;
		for (float X = GalleryStart + ModuleSize * 0.5f; X < HalfLength; X += ModuleSize)
		{
			Add(EStructure::Deck, FVector(X, DeckY, StairRise), Side > 0.0f ? 180.0f : 0.0f);
			const FVector PostLocation(X - ModuleSize * 0.5f + 14.0f, EdgeY + Side * 34.0f, 0.0f);
			Add(EStructure::Post, PostLocation);
			AddBlocker(PostLocation + FVector(0.0f, 0.0f, 138.0f), FVector(36.0f, 36.0f, 276.0f));
		}
		AddBlocker(FVector((GalleryStart + HalfLength) * 0.5f, DeckY, StairRise - DeckDepth * 0.5f), FVector(HalfLength - GalleryStart, ModuleSize, DeckDepth));
		AddRailing(FVector(GalleryStart, EdgeY, StairRise), FVector(BridgeX - HalfBridge, EdgeY, StairRise));
		AddRailing(FVector(BridgeX + HalfBridge, EdgeY, StairRise), FVector(HalfLength - WallDepth, EdgeY, StairRise));
		AddRailing(FVector(GalleryStart, EdgeY, StairRise), FVector(GalleryStart, Side * (HalfWidth - StairWidth), StairRise));
		AddStair(FVector(GalleryStart - StairRun, Side * (HalfWidth - StairWidth * 0.5f), 0.0f), 0.0f);

		AddRailing(FVector(BridgeX + Side * HalfBridge, -PitHalfWidth, StairRise), FVector(BridgeX + Side * HalfBridge, PitHalfWidth, StairRise));
	}
	for (float Y = ModuleSize * 0.5f - PitHalfWidth; Y < PitHalfWidth; Y += ModuleSize)
	{
		Add(EStructure::DeckNarrow, FVector(BridgeX, Y, StairRise), 90.0f);
	}
	AddBlocker(FVector(BridgeX, 0.0f, StairRise - DeckDepth * 0.5f), FVector(HalfBridge * 2.0f, PitHalfWidth * 2.0f, DeckDepth));

	// 거신의 갈비뼈처럼 천장을 감싸는 들보. 다리가 위층 계단을 가리지 않는 자리에만 세움
	for (const float X : { 1560.0f, 2600.0f, 3020.0f })
	{
		Add(EStructure::Arch, FVector(X, 0.0f, 0.0f));
		for (const float Side : { -1.0f, 1.0f })
		{
			AddBlocker(FVector(X, Side * 1536.0f, 300.0f), FVector(108.0f, 120.0f, 600.0f));
		}
	}

	for (const FVector& Spot : CoilSpots)
	{
		Add(EStructure::Coil, FVector(Spot.X, Spot.Y, 0.0f), Spot.Z);
		AddBlocker(FVector(Spot.X, Spot.Y, 145.0f), FVector(96.0f, 96.0f, 290.0f));
	}
}

void ARootDungeonInterior::PlaceDecorations()
{
	using namespace RootDungeonLayout;

	// 하역장의 높은 천장에 맞춰 기둥을 두 개씩 쌓음
	for (const float X : { -2500.0f, -60.0f })
	{
		for (const float Side : { -1.0f, 1.0f })
		{
			const FRotator Facing(0.0f, Side * -90.0f, 0.0f);
			Pillars->AddInstance(FTransform(Facing, FVector(X, Side * 1050.0f, 0.0f)));
			Pillars->AddInstance(FTransform(Facing, FVector(X, Side * 1050.0f, StoryHeight), FVector(1.0f, 1.0f, (DockHeight - StoryHeight) / StoryHeight)));
			AddBlocker(FVector(X, Side * 1050.0f, DockHeight * 0.5f), FVector(110.0f, 110.0f, DockHeight));
		}
	}

	// 위치의 Z 대신 회전 각도를 담음
	for (const FVector& Spot : { FVector(-3060.0f, -1420.0f, 45.0f), FVector(-950.0f, 1420.0f, -95.0f), FVector(-900.0f, -1450.0f, 90.0f),
		FVector(1230.0f, -1450.0f, 110.0f), FVector(3060.0f, 1420.0f, -135.0f), FVector(3060.0f, -1420.0f, 135.0f) })
	{
		GearPiles->AddInstance(FTransform(FRotator(0.0f, Spot.Z, 0.0f), FVector(Spot.X, Spot.Y, 0.0f)));
		AddBlocker(FVector(Spot.X, Spot.Y, 60.0f), FVector(220.0f, 240.0f, 120.0f), Spot.Z);
	}

	for (const FVector& Spot : { FVector(-2150.0f, 1548.0f, -90.0f), FVector(640.0f, -1548.0f, 90.0f), FVector(560.0f, 1548.0f, -90.0f), FVector(3148.0f, -600.0f, 180.0f) })
	{
		const FRotator Facing(0.0f, Spot.Z, 0.0f);
		Consoles->AddInstance(FTransform(Facing, FVector(Spot.X, Spot.Y, 0.0f)));
		AddBlocker(FVector(Spot.X, Spot.Y, 90.0f) + Facing.Vector() * 38.0f, FVector(80.0f, 180.0f, 180.0f), Spot.Z);
	}

	// 정비실에는 천장을 따라가는 전선 받침이 따로 있음
	for (const FVector& Spot : { FVector(-2150.0f, -500.0f, 10.0f), FVector(-1950.0f, 560.0f, -15.0f), FVector(-1500.0f, -150.0f, 25.0f),
		FVector(-350.0f, 650.0f, 5.0f), FVector(1850.0f, -350.0f, -12.0f), FVector(2650.0f, 350.0f, 20.0f) })
	{
		Cables->AddInstance(FTransform(FRotator(0.0f, Spot.Z, 0.0f), FVector(Spot.X, Spot.Y, GetCeilingHeight(Spot.X) - CeilingBeamDepth)));
	}

	for (const FVector& Location : RedLampLocations)
	{
		RedLamps->AddInstance(FTransform(FRotator::ZeroRotator, Location + FVector(0.0f, 0.0f, 24.0f), FVector(1.0f, 1.0f, 0.7f)));
	}
	for (const FVector& Spot : AmberLampSpots)
	{
		AmberLamps->AddInstance(FTransform(FRotator(0.0f, Spot.Y * 90.0f, 0.0f), FVector(Spot.X, -Spot.Y * (HalfWidth - RibDepth), Spot.Z)));
	}
}

void ARootDungeonInterior::PlaceWreckage()
{
	using namespace RootDungeonLayout;

	for (const FVector& Spot : HeapSpots)
	{
		Heaps->AddInstance(FTransform(FRotator(0.0f, Spot.Z, 0.0f), FVector(Spot.X, Spot.Y, 0.0f)));
		AddBlocker(FVector(Spot.X, Spot.Y, 45.0f), FVector(300.0f, 450.0f, 90.0f), Spot.Z);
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

	PlaceDirt();
}

void ARootDungeonInterior::PlaceDirt()
{
	using namespace RootDungeonLayout;

	// 벽 한 칸씩 건너뛰며 좌우 폭을 바꿔 반복이 덜 보이게 함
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
		if (IsInPit(CenterX, 0.0f))
		{
			DirtEdges->AddInstance(FTransform(FRotator(0.0f, 90.0f, 0.0f), FVector(CenterX, -PitHalfWidth, -PitDepth), Scale));
			DirtEdges->AddInstance(FTransform(FRotator(0.0f, -90.0f, 0.0f), FVector(CenterX, PitHalfWidth, -PitDepth), Scale));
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
	Scatter(MetalScraps, Random, 46, false, 0.0f, 0.8f, 1.2f);
	Scatter(Rubble, Random, 60, false, 0.0f, 0.8f, 1.4f);
	Scatter(FloorCables, Random, 16, false, 120.0f, 0.8f, 1.1f);
	Scatter(HangingWires, Random, 30, true, 0.0f, 0.7f, 1.2f);
	Scatter(LoosePanels, Random, 12, true, 60.0f, 0.9f, 1.1f);
}

void ARootDungeonInterior::Scatter(UInstancedStaticMeshComponent* Part, FRandomStream& Random, int32 Count, bool bHanging, float Clearance, float MinScale, float MaxScale)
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

		float Z = 0.5f;
		if (bHanging)
		{
			// 천장이 낮은 정비실에 매달면 머리에 닿음
			Z = GetCeilingHeight(X) - CeilingBeamDepth;
			bBlocked |= Z < StoryHeight;
		}
		else if (IsInPit(X, Y))
		{
			// 구덩이 벽에 파묻히지 않게 가장자리도 비움
			constexpr float PitMargin = 180.0f;
			Z -= PitDepth;
			bBlocked |= X < PitMinX + PitMargin || X > PitMaxX - PitMargin || FMath::Abs(Y) > PitHalfWidth - PitMargin;
		}
		else
		{
			// 구덩이 가장자리 밖으로 삐져나와 허공에 뜨지 않게 함
			bBlocked |= IsInPit(X - EdgeMargin, Y) || IsInPit(X + EdgeMargin, Y) || IsInPit(X, Y - EdgeMargin) || IsInPit(X, Y + EdgeMargin);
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

void ARootDungeonInterior::AddStructure(int32 Structure, const FVector& Location, float Yaw, const FVector& Scale)
{
	Structures[Structure]->AddInstance(FTransform(FRotator(0.0f, Yaw, 0.0f), Location, Scale));
}

void ARootDungeonInterior::AddRailing(const FVector& Start, const FVector& End)
{
	using namespace RootDungeonLayout;

	const FVector Offset = End - Start;
	const float Length = static_cast<float>(Offset.Size());
	const float Yaw = static_cast<float>(Offset.Rotation().Yaw);

	// 난간 한 개의 길이에 가깝게 나누고, 남는 만큼만 늘이거나 줄임
	const int32 Count = FMath::Max(1, FMath::RoundToInt(Length / ModuleSize));
	const FVector Scale(Length / (ModuleSize * Count), 1.0f, 1.0f);
	for (int32 Index = 0; Index < Count; ++Index)
	{
		AddStructure(static_cast<int32>(EStructure::Railing), Start + Offset * ((Index + 0.5f) / Count), Yaw, Scale);
	}

	LowBlockers->AddInstance(FTransform(FRotator(0.0f, Yaw, 0.0f), Start + Offset * 0.5f + FVector(0.0f, 0.0f, RailingHeight * 0.5f),
		FVector(Length, 14.0f, RailingHeight) / 100.0f));
}

void ARootDungeonInterior::AddStair(const FVector& Bottom, float Yaw)
{
	using namespace RootDungeonLayout;

	AddStructure(static_cast<int32>(EStructure::Stair), Bottom, Yaw);

	// 계단은 비탈로 막아서 걸리지 않고 오르내리게 함
	const FRotator Facing(0.0f, Yaw, 0.0f);
	const FRotator Slope(FMath::RadiansToDegrees(FMath::Atan2(StairRise, StairRun)), Yaw, 0.0f);
	const float SlopeLength = FMath::Sqrt(StairRise * StairRise + StairRun * StairRun);
	const FVector Middle = Bottom + Facing.RotateVector(FVector(StairRun * 0.5f, 0.0f, StairRise * 0.5f));
	constexpr float SlopeDepth = 20.0f;
	Blockers->AddInstance(FTransform(Slope, Middle - Slope.RotateVector(FVector(0.0f, 0.0f, SlopeDepth * 0.5f)),
		FVector(SlopeLength, StairWidth, SlopeDepth) / 100.0f));
	// 난간은 비탈을 따라 기울므로, 계단 앞으로 튀어나오는 아래쪽 끝을 잘라 옆에서 들어설 때 걸리지 않게 함
	const float RailingLean = RailingHeight * StairRise / StairRun;
	for (const float Side : { -1.0f, 1.0f })
	{
		LowBlockers->AddInstance(FTransform(Slope, Middle + Slope.RotateVector(FVector(RailingLean * 0.5f, Side * (StairWidth * 0.5f - 3.0f), RailingHeight * 0.5f)),
			FVector(SlopeLength - RailingLean, 8.0f, RailingHeight) / 100.0f));
	}
	// 계단 밑의 좁은 틈에 끼지 않게 막음. X 구간의 시작, 끝, 높이
	for (const FVector& Step : { FVector(130.0f, 260.0f, 60.0f), FVector(260.0f, 390.0f, 135.0f), FVector(390.0f, StairRun, 205.0f) })
	{
		AddBlocker(Bottom + Facing.RotateVector(FVector((Step.X + Step.Y) * 0.5f, 0.0f, Step.Z * 0.5f)),
			FVector(Step.Y - Step.X, StairWidth - 10.0f, Step.Z), Yaw);
	}
}
