#include "Prologue/RootIntroStage.h"

#include "Animation/AnimSequenceBase.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Dungeon/RootDeviceGlow.h"
#include "Effect/RootEmitterComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	// 통로 한 칸의 길이, 벽까지의 절반 폭, 천장 높이
	constexpr double RootDuctLength = 400.0;
	constexpr double RootDuctHalfWidth = 340.0;
	constexpr double RootDuctHeight = 520.0;
	constexpr int32 RootVeinDuctCount = 10;
	constexpr int32 RootBiteDuctCount = 3;

	// 통로 양쪽의 동력선. 한 마디의 길이와 자리, 굵기
	constexpr int32 RootTubeCount = 19;
	constexpr double RootTubeLength = 200.0;
	constexpr double RootTubeSide = 235.0;
	constexpr double RootTubeHeight = 75.0;
	constexpr double RootTubeRadius = 17.0;

	// 엔진 원기둥의 높이와 반지름
	constexpr double RootCylinderHeight = 100.0;
	constexpr double RootCylinderRadius = 50.0;

	// 빛이 달려가는 빠르기와 되풀이되는 간격, 빛 덩어리의 길이(cm)
	constexpr double RootPulseSpeed = 1100.0;
	constexpr double RootPulseInterval = 2200.0;
	constexpr double RootPulseStart = 300.0;
	constexpr double RootPulseLength = 260.0;

	// 더 밝으면 하얗게 떠서 하늘색이 보이지 않음
	const FLinearColor RootVeinColor(0.03f, 0.36f, 0.60f);
	const FLinearColor RootVeinLightColor(0.10f, 0.70f, 1.0f);
	const FLinearColor RootAmberColor(1.0f, 0.45f, 0.12f);
	constexpr float RootVeinLightIntensity = 12.0f;

	// 불꽃이 튀는 때, 빛이 깜빡이는 동안, 불꽃이 다시 튀는 간격(초)
	constexpr float RootSparkTime = 1.9f;
	constexpr float RootFlickerTime = 0.7f;
	constexpr float RootFlickerRate = 12.0f;
	constexpr float RootSparkInterval = 0.13f;
	const FVector RootSparkLocation(405.0, -175.0, 70.0);

	constexpr float RootCableLightIntensity = 12.0f;
	constexpr float RootSparkLightIntensity = 24.0f;
	const FLinearColor RootCableColor(0.0f, 0.8f, 1.0f);
	const FLinearColor RootBrokenColor(0.6f, 0.03f, 0.01f);

	constexpr float RootWakeLightIntensity = 0.2f;

	// 바닥 조각의 크기와 짐칸의 뒷벽
	constexpr double RootRoomTile = 200.0;
	constexpr double RootHoldBack = -175.0;
}

const FVector ARootIntroStage::HoldLocation(0.0, 6000.0, 0.0);
const FVector ARootIntroStage::BiteLocation(0.0, 3000.0, 0.0);

ARootIntroStage::ARootIntroStage()
{
	PrimaryActorTick.bCanEverTick = false;

	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot")));
	const auto AddRoot = [this](const TCHAR* Name, const FVector& Location)
	{
		USceneComponent* Part = CreateDefaultSubobject<USceneComponent>(Name);
		Part->SetupAttachment(RootComponent);
		Part->SetRelativeLocation(Location);
		return Part;
	};
	VeinRoot = AddRoot(TEXT("VeinRoot"), FVector::ZeroVector);
	BiteRoot = AddRoot(TEXT("BiteRoot"), BiteLocation);
	HoldRoot = AddRoot(TEXT("HoldRoot"), HoldLocation);

	static ConstructorHelpers::FObjectFinder<UMaterialInterface> GlowFinder(TEXT("/Game/Root/Art/Dungeon/M_DeviceGlow.M_DeviceGlow"));
	GlowMaterial = GlowFinder.Object;

	BuildVein();
	BuildBite();
	BuildHold();
	ShowVein(false);
	ShowHold(false);
}

UInstancedStaticMeshComponent* ARootIntroStage::AddPieces(const TCHAR* Name, const TCHAR* Path, USceneComponent& Parent)
{
	UInstancedStaticMeshComponent* Pieces = CreateDefaultSubobject<UInstancedStaticMeshComponent>(Name);
	Pieces->SetupAttachment(&Parent);
	Pieces->SetStaticMesh(ConstructorHelpers::FObjectFinder<UStaticMesh>(Path).Object);
	Pieces->SetCollisionProfileName(TEXT("NoCollision"));
	Pieces->SetCanEverAffectNavigation(false);
	return Pieces;
}

UStaticMeshComponent* ARootIntroStage::AddPart(const TCHAR* Name, const TCHAR* Path, USceneComponent& Parent, const FVector& Location,
	double Yaw, double Scale)
{
	UStaticMeshComponent* Part = CreateDefaultSubobject<UStaticMeshComponent>(Name);
	Part->SetupAttachment(&Parent);
	Part->SetStaticMesh(ConstructorHelpers::FObjectFinder<UStaticMesh>(Path).Object);
	Part->SetCollisionProfileName(TEXT("NoCollision"));
	Part->SetCanEverAffectNavigation(false);
	Part->SetRelativeLocationAndRotation(Location, FRotator(0.0, Yaw, 0.0));
	Part->SetRelativeScale3D(FVector(Scale));
	return Part;
}

UPointLightComponent* ARootIntroStage::AddLight(const FString& Name, USceneComponent& Parent, const FVector& Location,
	const FLinearColor& Color, float Candelas, float Radius, bool bShadows)
{
	UPointLightComponent* Light = CreateDefaultSubobject<UPointLightComponent>(*Name);
	Light->SetupAttachment(&Parent);
	Light->SetRelativeLocation(Location);
	Light->SetIntensityUnits(ELightUnits::Candelas);
	Light->SetIntensity(Candelas);
	Light->SetLightColor(Color);
	Light->SetAttenuationRadius(Radius);
	Light->SetSourceRadius(12.0f);
	Light->SetCastShadows(bShadows);
	return Light;
}

void ARootIntroStage::BuildVein()
{
	const TCHAR* WallPaths[] = { TEXT("/Game/Root/Art/Dungeon/SM_Dungeon_WallA.SM_Dungeon_WallA"),
		TEXT("/Game/Root/Art/Dungeon/SM_Dungeon_WallB.SM_Dungeon_WallB") };
	const TCHAR* FloorPath = TEXT("/Game/Root/Art/Dungeon/SM_Dungeon_FloorA.SM_Dungeon_FloorA");
	const TCHAR* CeilingPath = TEXT("/Game/Root/Art/Dungeon/SM_Dungeon_Ceiling.SM_Dungeon_Ceiling");
	const TCHAR* PillarPath = TEXT("/Game/Root/Art/Dungeon/SM_Dungeon_Pillar.SM_Dungeon_Pillar");

	static ConstructorHelpers::FObjectFinder<UMaterialInterface> DungeonFinder(TEXT("/Game/Root/Art/Dungeon/M_Dungeon.M_Dungeon"));

	// 두 통로는 길이만 다르고 모양이 같음
	const auto BuildDuct = [&](const FString& Prefix, USceneComponent& Parent, int32 Count)
	{
		UInstancedStaticMeshComponent* Walls[] = { AddPieces(*(Prefix + TEXT("WallA")), WallPaths[0], Parent),
			AddPieces(*(Prefix + TEXT("WallB")), WallPaths[1], Parent) };
		UInstancedStaticMeshComponent* Floor = AddPieces(*(Prefix + TEXT("Floor")), FloorPath, Parent);
		UInstancedStaticMeshComponent* Ceiling = AddPieces(*(Prefix + TEXT("Ceiling")), CeilingPath, Parent);
		UInstancedStaticMeshComponent* Pillars = AddPieces(*(Prefix + TEXT("Pillars")), PillarPath, Parent);
		for (UInstancedStaticMeshComponent* Pieces : { Walls[0], Walls[1], Floor, Ceiling, Pillars })
		{
			Pieces->SetMaterial(0, DungeonFinder.Object);
		}
		for (int32 Index = 0; Index < Count; ++Index)
		{
			const double X = Index * RootDuctLength;
			for (const double Side : { -1.0, 1.0 })
			{
				const bool bPanel = (Index % 3 == 1) == (Side < 0.0);
				Walls[bPanel ? 1 : 0]->AddInstance(FTransform(FRotator(0.0, -90.0 * Side, 0.0), FVector(X, RootDuctHalfWidth * Side, 0.0)));
				Floor->AddInstance(FTransform(FRotator(0.0, 90.0 * (Index % 4), 0.0), FVector(X, 200.0 * Side, 0.0)));
				Ceiling->AddInstance(FTransform(FVector(X, 200.0 * Side, RootDuctHeight)));
				if (Index % 2 == 0)
				{
					Pillars->AddInstance(FTransform(FRotator(0.0, 90.0 * Side, 0.0), FVector(X + 200.0, 290.0 * Side, 0.0),
						FVector(0.8, 0.8, 0.75)));
				}
			}
		}

		// 바깥의 빛이 새어 들지 않게 양쪽 끝을 막음
		const double LastX = (Count - 0.5) * RootDuctLength;
		for (const double Side : { -1.0, 1.0 })
		{
			Walls[1]->AddInstance(FTransform(FRotator(0.0, 180.0, 0.0), FVector(LastX, 200.0 * Side, 0.0)));
			Walls[1]->AddInstance(FTransform(FVector(-0.5 * RootDuctLength, 200.0 * Side, 0.0)));
		}
	};
	BuildDuct(TEXT("Vein"), *VeinRoot, RootVeinDuctCount);
	BuildDuct(TEXT("Bite"), *BiteRoot, RootBiteDuctCount);

	UInstancedStaticMeshComponent* Joints = AddPieces(TEXT("Joints"), TEXT("/Engine/BasicShapes/Cylinder.Cylinder"), *VeinRoot);
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> MetalFinder(TEXT("/Game/Root/Art/Effect/M_Fx_Metal.M_Fx_Metal"));
	Joints->SetMaterial(0, MetalFinder.Object);

	const FRotator Lying(90.0, 0.0, 0.0);
	for (int32 Index = 0; Index < RootTubeCount * 2; ++Index)
	{
		const double Side = Index % 2 == 0 ? -1.0 : 1.0;
		const double X = (Index / 2 - 0.5) * RootTubeLength;
		const FVector Center(X, RootTubeSide * Side, RootTubeHeight);

		UStaticMeshComponent* Tube = AddPart(*FString::Printf(TEXT("Tube%d"), Index), TEXT("/Engine/BasicShapes/Cylinder.Cylinder"),
			*VeinRoot, Center);
		Tube->SetRelativeRotation(Lying);
		Tube->SetRelativeScale3D(FVector(RootTubeRadius / RootCylinderRadius, RootTubeRadius / RootCylinderRadius,
			RootTubeLength / RootCylinderHeight));
		Tube->SetMaterial(0, GlowMaterial);
		Tube->SetCastShadow(false);
		Tubes.Add(Tube);

		// 마디를 잇는 굵은 고리와 바닥의 받침대
		const FVector Joint(X - RootTubeLength * 0.5, Center.Y, RootTubeHeight);
		Joints->AddInstance(FTransform(Lying, Joint, FVector(0.54, 0.54, 0.24)));
		Joints->AddInstance(FTransform(FQuat::Identity, FVector(Joint.X, Joint.Y, RootTubeHeight * 0.5),
			FVector(0.18, 0.18, RootTubeHeight / RootCylinderHeight)));

		if (Index / 2 % 2 == 0)
		{
			TubeLights.Add(AddLight(FString::Printf(TEXT("TubeLight%d"), Index), *VeinRoot,
				FVector(X, 200.0 * Side, 110.0), RootVeinLightColor, RootVeinLightIntensity, 700.0f));
		}
	}

	UInstancedStaticMeshComponent* Lamps = AddPieces(TEXT("Lamps"), TEXT("/Game/Root/Art/Dungeon/SM_Dungeon_LampAmber.SM_Dungeon_LampAmber"), *VeinRoot);
	Lamps->SetMaterial(0, DungeonFinder.Object);
	for (int32 Index = 0; Index < RootVeinDuctCount; Index += 2)
	{
		const double X = Index * RootDuctLength;
		Lamps->AddInstance(FTransform(FRotator(0.0, 90.0, 0.0), FVector(X, -336.0, 340.0)));
		AddLight(FString::Printf(TEXT("LampLight%d"), Index), *VeinRoot, FVector(X, -280.0, 340.0), RootAmberColor, 14.0f, 900.0f, true);
	}

	UInstancedStaticMeshComponent* Scatter = AddPieces(TEXT("Scatter"), TEXT("/Game/Root/Art/Dungeon/SM_Dungeon_ScatterA.SM_Dungeon_ScatterA"), *VeinRoot);
	Scatter->SetMaterial(0, DungeonFinder.Object);
	const FVector ScatterSpots[] = { { 300.0, -100.0, -30.0 }, { 900.0, 120.0, 160.0 }, { 1500.0, -80.0, -80.0 } };
	for (const FVector& Spot : ScatterSpots)
	{
		// Z에는 자리 대신 회전 각도를 담음
		Scatter->AddInstance(FTransform(FRotator(0.0, Spot.Z, 0.0), FVector(Spot.X, Spot.Y, 0.0), FVector(0.8)));
	}
}

void ARootIntroStage::BuildBite()
{
	const FVector BoxLocation(400.0, -255.0, 0.0);
	PowerBox = AddPart(TEXT("PowerBox"), TEXT("/Game/Root/Art/Dungeon/SM_Device_PowerBox.SM_Device_PowerBox"), *BiteRoot, BoxLocation, 90.0);
	Cable = AddPart(TEXT("Cable"), TEXT("/Game/Root/Art/Dungeon/SM_Device_CableFixed.SM_Device_CableFixed"), *BiteRoot, BoxLocation, 90.0);
	BrokenCable = AddPart(TEXT("BrokenCable"), TEXT("/Game/Root/Art/Dungeon/SM_Device_CableBroken.SM_Device_CableBroken"), *BiteRoot, BoxLocation, 90.0);
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> DeviceFinder(TEXT("/Game/Root/Art/Dungeon/M_Device.M_Device"));
	for (UStaticMeshComponent* Part : { PowerBox.Get(), Cable.Get(), BrokenCable.Get() })
	{
		RootDeviceGlow::ApplyMaterials(Part, DeviceFinder.Object, GlowMaterial);
	}

	static ConstructorHelpers::FObjectFinder<USkeletalMesh> SpiderFinder(TEXT("/Game/Root/Art/Enemies/ClockSpider/SKM_ClockSpider.SKM_ClockSpider"));
	static ConstructorHelpers::FObjectFinder<UAnimSequenceBase> AttackFinder(TEXT("/Game/Root/Art/Enemies/ClockSpider/A_ClockSpider_Attack.A_ClockSpider_Attack"));
	Spider = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("Spider"));
	Spider->SetupAttachment(BiteRoot);
	Spider->SetSkeletalMeshAsset(SpiderFinder.Object);
	Spider->SetAnimationMode(EAnimationMode::AnimationSingleNode);
	Spider->AnimationData.AnimToPlay = AttackFinder.Object;
	Spider->AnimationData.bSavedLooping = true;
	Spider->AnimationData.bSavedPlaying = true;
	Spider->SetCollisionProfileName(TEXT("NoCollision"));

	// 머리가 동력선에 닿는 자리
	Spider->SetRelativeLocationAndRotation(FVector(425.0, -122.0, 0.0), FRotator(0.0, -122.0, 0.0));

	CableLight = AddLight(TEXT("CableLight"), *BiteRoot, FVector(405.0, -175.0, 75.0), RootVeinLightColor, RootCableLightIntensity, 600.0f, true);
	SparkLight = AddLight(TEXT("SparkLight"), *BiteRoot, FVector(440.0, -160.0, 55.0), FLinearColor(1.0f, 0.75f, 0.4f), 0.0f, 700.0f, true);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> SparkFinder(TEXT("/Game/Root/Art/Effect/SM_Fx_Spark.SM_Fx_Spark"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> SparkMaterialFinder(TEXT("/Game/Root/Art/Weather/M_WeatherParticle.M_WeatherParticle"));
	Sparks = CreateDefaultSubobject<URootEmitterComponent>(TEXT("Sparks"));
	Sparks->SetupAttachment(BiteRoot);
	Sparks->SetRelativeLocation(RootSparkLocation);
	Sparks->SetStaticMesh(SparkFinder.Object);
	Sparks->SetMaterial(0, SparkMaterialFinder.Object);
	Sparks->Settings.Count = 16;
	Sparks->Settings.MinSpeed = 90.0f;
	Sparks->Settings.MaxSpeed = 340.0f;
	Sparks->Settings.YawSpread = 180.0f;
	Sparks->Settings.PitchSpread = 80.0f;
	Sparks->Settings.Gravity = 600.0f;
	Sparks->Settings.Life = 0.38f;
	Sparks->Settings.StartScale = FVector(0.12f, 0.06f, 0.06f);
	Sparks->Settings.EndScale = FVector(0.02f, 0.02f, 0.02f);
	Sparks->Settings.AlignAxis = FVector::ForwardVector;
	Sparks->Settings.Color = FLinearColor(1.0f, 0.55f, 0.2f);
	Sparks->Settings.Glow = 8.0f;
	AddLight(TEXT("BiteRimLight"), *BiteRoot, FVector(560.0, -10.0, 190.0), FLinearColor(1.0f, 0.42f, 0.13f), 12.0f, 700.0f, true);
	AddLight(TEXT("BiteFillLight"), *BiteRoot, FVector(260.0, 60.0, 170.0), FLinearColor(1.0f, 0.5f, 0.2f), 1.2f, 700.0f);
}

void ARootIntroStage::BuildHold()
{
	UInstancedStaticMeshComponent* Floor = AddPieces(TEXT("HoldFloor"), TEXT("/Game/Root/Art/Props/SM_RoomFloor.SM_RoomFloor"), *HoldRoot);
	UInstancedStaticMeshComponent* Wall = AddPieces(TEXT("HoldWall"), TEXT("/Game/Root/Art/Props/SM_RoomFloor.SM_RoomFloor"), *HoldRoot);
	UInstancedStaticMeshComponent* Beams = AddPieces(TEXT("HoldBeams"), TEXT("/Game/Root/Art/Props/SM_RoomBeam.SM_RoomBeam"), *HoldRoot);
	UInstancedStaticMeshComponent* Ceiling = AddPieces(TEXT("HoldCeiling"), TEXT("/Game/Root/Art/Props/SM_RoomCeiling.SM_RoomCeiling"), *HoldRoot);
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> RoomFinder(TEXT("/Game/Root/Art/Props/M_Home3.M_Home3"));
	for (UInstancedStaticMeshComponent* Pieces : { Floor, Wall, Beams, Ceiling })
	{
		Pieces->SetMaterial(0, RoomFinder.Object);
	}
	for (int32 Y = -2; Y <= 2; ++Y)
	{
		// 바닥의 널빤지를 세워 벽으로 씀
		for (const double Z : { 0.5, 1.5 })
		{
			Wall->AddInstance(FTransform(FRotator(-90.0, 0.0, 0.0), FVector(RootHoldBack, Y * RootRoomTile, Z * RootRoomTile)));
		}
		for (int32 X = 0; X < 3; ++X)
		{
			const FVector Tile(RootHoldBack + (X + 0.5) * RootRoomTile, Y * RootRoomTile, 0.0);
			Floor->AddInstance(FTransform(Tile));
			Ceiling->AddInstance(FTransform(Tile));
			Beams->AddInstance(FTransform(Tile + FVector(RootRoomTile * 0.5, 0.0, 0.0)));
		}
	}

	const TCHAR* CratePath = TEXT("/Game/Root/Art/Props/SM_SmallCrate.SM_SmallCrate");
	AddPart(TEXT("SupplyCrate"), TEXT("/Game/Root/Art/Props/SM_SupplyCrate.SM_SupplyCrate"), *HoldRoot, FVector(-100.0, -135.0, 0.0), -20.0);
	AddPart(TEXT("SeatCrate"), CratePath, *HoldRoot, FVector(-35.0, 0.0, 0.0), -90.0, 0.85);
	AddPart(TEXT("SideCrate"), CratePath, *HoldRoot, FVector(-100.0, 210.0, 0.0), -40.0);
	AddPart(TEXT("Barrel"), TEXT("/Game/Root/Art/Props/SM_Barrel.SM_Barrel"), *HoldRoot, FVector(-110.0, 135.0, 0.0));
	AddPart(TEXT("Lantern"), TEXT("/Game/Root/Art/Props/SM_Lantern.SM_Lantern"), *HoldRoot, FVector(-100.0, -125.0, 98.0), 0.0, 1.2)->SetCastShadow(false);

	// 등불, 창밖에서 비치는 햇빛, 어두운 쪽을 채우는 푸른 빛
	AddLight(TEXT("LanternLight"), *HoldRoot, FVector(-80.0, -115.0, 135.0), FLinearColor(1.0f, 0.50f, 0.18f), 5.0f, 500.0f, true);
	AddLight(TEXT("KeyLight"), *HoldRoot, FVector(110.0, 215.0, 235.0), FLinearColor(1.0f, 0.72f, 0.45f), 55.0f, 480.0f, true)->SetSourceRadius(35.0f);
	AddLight(TEXT("FillLight"), *HoldRoot, FVector(250.0, -150.0, 160.0), FLinearColor(0.35f, 0.55f, 1.0f), 3.0f, 700.0f)->SetSourceRadius(60.0f);
	WakeLight = AddLight(TEXT("WakeLight"), *HoldRoot, FVector(55.0, 0.0, 125.0), RootVeinLightColor, 0.0f, 220.0f);
}

void ARootIntroStage::ShowVein(bool bShow)
{
	VeinRoot->SetVisibility(bShow, true);
	BiteRoot->SetVisibility(bShow, true);
	BrokenCable->SetVisibility(false);
}

void ARootIntroStage::ShowHold(bool bShow)
{
	HoldRoot->SetVisibility(bShow, true);
}

void ARootIntroStage::UpdateVein(float Time)
{
	const auto GetGlow = [Time](double X)
	{
		// 가장 가까운 빛 덩어리까지의 거리
		const double Behind = FMath::Fmod(X - Time * RootPulseSpeed - RootPulseStart + RootPulseInterval * 8.5, RootPulseInterval) - RootPulseInterval * 0.5;
		return static_cast<float>(0.35 + 1.9 * FMath::Exp(-FMath::Square(Behind / RootPulseLength)));
	};
	for (UStaticMeshComponent* Tube : Tubes)
	{
		if (UMaterialInstanceDynamic* Material = Tube->CreateDynamicMaterialInstance(0))
		{
			Material->SetVectorParameterValue(TEXT("Color"), RootVeinColor * GetGlow(Tube->GetRelativeLocation().X));
		}
	}
	for (UPointLightComponent* Light : TubeLights)
	{
		Light->SetIntensity(RootVeinLightIntensity * GetGlow(Light->GetRelativeLocation().X));
	}
}

void ARootIntroStage::UpdateBite(float Time, float DeltaSeconds)
{
	const float SinceSpark = Time - RootSparkTime;
	const bool bCut = SinceSpark >= RootFlickerTime;
	const bool bFlickering = SinceSpark >= 0.0f && !bCut;

	// 프레임마다 바꾸면 눈이 아프므로 정해진 박자로만 깜빡임
	const FRandomStream Flicker(FMath::FloorToInt32(Time * RootFlickerRate));
	const float Glow = bFlickering ? Flicker.FRandRange(0.25f, 1.1f) : 1.0f;
	const FLinearColor Color = bCut ? RootBrokenColor : RootCableColor * Glow;
	RootDeviceGlow::SetColor(PowerBox, Color);
	RootDeviceGlow::SetColor(Cable, Color);
	Cable->SetVisibility(!bCut);
	BrokenCable->SetVisibility(bCut);
	CableLight->SetLightColor(bCut ? FLinearColor(1.0f, 0.13f, 0.05f) : RootVeinLightColor);
	CableLight->SetIntensity(RootCableLightIntensity * Glow);
	SparkLight->SetIntensity(bFlickering ? Flicker.FRandRange(0.2f, 1.0f) * RootSparkLightIntensity : 0.0f);

	SparkDelay -= DeltaSeconds;
	if (bFlickering && SparkDelay <= 0.0f)
	{
		SparkDelay = RootSparkInterval;
		Sparks->Burst();
	}
}

void ARootIntroStage::SetWakeLight(float Glow)
{
	WakeLight->SetIntensity(RootWakeLightIntensity * Glow);
}
