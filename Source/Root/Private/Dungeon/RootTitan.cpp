#include "Dungeon/RootTitan.h"

#include "Camera/CameraComponent.h"
#include "Components/SpotLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Core/RootGameState.h"
#include "Dungeon/RootPowerLine.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	struct FRootEyeKey
	{
		float Time;
		float Openness;
	};

	// 눈이 켜진 뒤의 시간(초)에 따른 눈의 모양. 두 번 깜빡이고, 세 번째로 감았다 뜰 때 눈웃음으로 바뀜
	constexpr FRootEyeKey RootEyeKeys[] =
	{
		{ 0.0f, 0.0f }, { 0.35f, 1.0f },
		{ 0.95f, 1.0f }, { 1.05f, 0.05f }, { 1.2f, 1.0f },
		{ 1.5f, 1.0f }, { 1.6f, 0.05f }, { 1.75f, 1.0f },
		{ 2.4f, 1.0f }, { 2.5f, 0.05f }, { 2.7f, 1.0f }
	};
	constexpr float RootSmileTime = 2.5f;

	constexpr float RootEndingFieldOfView = 50.0f;
	constexpr float RootTitleFieldOfView = 34.0f;

	// 타이틀 카메라가 좌우로 천천히 오가는 폭(cm)과 한 번 오가는 시간(초)
	constexpr float RootTitleSway = 350.0f;
	constexpr float RootTitleSwayTime = 40.0f;

	float GetEyeOpenness(float Time)
	{
		for (int32 Index = 1; Index < UE_ARRAY_COUNT(RootEyeKeys); ++Index)
		{
			const FRootEyeKey& From = RootEyeKeys[Index - 1];
			const FRootEyeKey& To = RootEyeKeys[Index];
			if (Time < To.Time)
			{
				return FMath::GetMappedRangeValueClamped(FVector2f(From.Time, To.Time), FVector2f(From.Openness, To.Openness), Time);
			}
		}
		return 1.0f;
	}

	// 메시를 만든 스크립트(SourceArt/Titan)와 같은 값
	constexpr double RootEyeAngle = 27.0;
	constexpr double RootEyeRadius = 3035.0;
	constexpr double RootEyeHeight = -2950.0;
	const FVector RootAntennaLocation(0.0, 3050.0, -1450.0);

	// 지름 100cm인 공을 눌러 유리 앞에 덮은 렌즈. 눈웃음 메시보다 살짝 뒤에 있음
	constexpr double RootEyeLightOffset = 150.0;
	const FVector RootEyeLightScale(0.5, 9.8, 9.8);

	// 얼굴 앞 오른쪽 아래에서 두 눈 사이를 비춤
	const FVector RootFaceLightLocation(9000.0, 4200.0, -4200.0);
	const FVector RootFaceLightTarget(2600.0, 0.0, -2700.0);

	void SetGlowColor(UStaticMeshComponent& Part, const FLinearColor& Color)
	{
		if (UMaterialInstanceDynamic* Material = Part.CreateDynamicMaterialInstance(0))
		{
			Material->SetVectorParameterValue(TEXT("Color"), Color);
		}
	}
}

ARootTitan::ARootTitan()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false;

	static ConstructorHelpers::FObjectFinder<UStaticMesh> HeadMesh(TEXT("/Game/Root/Art/Environment/SM_TitanHead.SM_TitanHead"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> BodyMesh(TEXT("/Game/Root/Art/Environment/SM_TitanBody.SM_TitanBody"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> LeftAntennaMesh(TEXT("/Game/Root/Art/Environment/SM_TitanAntennaA.SM_TitanAntennaA"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> RightAntennaMesh(TEXT("/Game/Root/Art/Environment/SM_TitanAntennaB.SM_TitanAntennaB"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> EyeLightMesh(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> EyeSmileMesh(TEXT("/Game/Root/Art/Environment/SM_TitanEyeSmile.SM_TitanEyeSmile"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> BodyMaterial(TEXT("/Game/Root/Art/Environment/M_TitanBody.M_TitanBody"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> GlowMaterial(TEXT("/Game/Root/Art/Dungeon/M_DeviceGlow.M_DeviceGlow"));

	const auto AddPart = [this](const FName Name, UStaticMesh* Mesh, UMaterialInterface* Material)
	{
		UStaticMeshComponent* Part = CreateDefaultSubobject<UStaticMeshComponent>(Name);
		Part->SetStaticMesh(Mesh);
		// 농장 바닥과 안전벽이 따로 막고 있어 닿을 일이 없음
		Part->SetCollisionProfileName(TEXT("NoCollision"));
		Part->SetCanEverAffectNavigation(false);
		Part->SetMaterial(0, Material);
		return Part;
	};

	Head = AddPart(TEXT("Head"), HeadMesh.Object, BodyMaterial.Object);
	SetRootComponent(Head);

	Body = AddPart(TEXT("Body"), BodyMesh.Object, BodyMaterial.Object);
	Body->SetupAttachment(Head);

	for (const double Side : { -1.0, 1.0 })
	{
		const bool bLeft = Side < 0.0;

		UStaticMeshComponent* Antenna = AddPart(bLeft ? TEXT("AntennaLeft") : TEXT("AntennaRight"),
			bLeft ? LeftAntennaMesh.Object : RightAntennaMesh.Object, BodyMaterial.Object);
		Antenna->SetupAttachment(Head);
		Antenna->SetRelativeLocation(RootAntennaLocation * FVector(1.0, Side, 1.0));
		Antennas.Add(Antenna);

		const FRotator EyeRotation(0.0, RootEyeAngle * Side, 0.0);
		const FVector EyeLocation = EyeRotation.RotateVector(FVector(RootEyeRadius, 0.0, 0.0)) + FVector(0.0, 0.0, RootEyeHeight);

		UStaticMeshComponent* EyeLight = AddPart(bLeft ? TEXT("EyeLightLeft") : TEXT("EyeLightRight"), EyeLightMesh.Object, GlowMaterial.Object);
		EyeLight->SetupAttachment(Head);
		EyeLight->SetRelativeLocationAndRotation(EyeLocation + EyeRotation.Vector() * RootEyeLightOffset, EyeRotation);
		EyeLight->SetRelativeScale3D(RootEyeLightScale);
		EyeLight->SetCastShadow(false);
		EyeLights.Add(EyeLight);

		UStaticMeshComponent* EyeSmile = AddPart(bLeft ? TEXT("EyeSmileLeft") : TEXT("EyeSmileRight"), EyeSmileMesh.Object, GlowMaterial.Object);
		EyeSmile->SetupAttachment(Head);
		EyeSmile->SetRelativeLocationAndRotation(EyeLocation, EyeRotation);
		EyeSmile->SetCastShadow(false);
		EyeSmiles.Add(EyeSmile);
	}

	FaceLight = CreateDefaultSubobject<USpotLightComponent>(TEXT("FaceLight"));
	FaceLight->SetupAttachment(Head);
	FaceLight->SetMobility(EComponentMobility::Movable);
	FaceLight->SetRelativeLocationAndRotation(RootFaceLightLocation, (RootFaceLightTarget - RootFaceLightLocation).Rotation());
	FaceLight->SetIntensityUnits(ELightUnits::Candelas);
	FaceLight->SetIntensity(22000.0f);
	FaceLight->SetLightColor(FLinearColor(1.0f, 0.60f, 0.30f));
	FaceLight->SetInnerConeAngle(18.0f);
	FaceLight->SetOuterConeAngle(34.0f);
	FaceLight->SetAttenuationRadius(14000.0f);
	FaceLight->SetCastShadows(false);

	EndingCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("EndingCamera"));
	EndingCamera->SetupAttachment(Head);
	EndingCamera->SetFieldOfView(RootEndingFieldOfView);
}

void ARootTitan::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);

	SetEyes(0.0f, false);
	MoveEndingCamera(0.0f);
}

void ARootTitan::BeginPlay()
{
	Super::BeginPlay();

	if (ARootGameState* RootGameState = GetWorld()->GetGameState<ARootGameState>())
	{
		RootGameState->OnPowerRestored.AddDynamic(this, &ARootTitan::HandlePowerRestored);
	}
	HandlePowerRestored(NAME_None);
}

void ARootTitan::HandlePowerRestored(FName PowerId)
{
	if (!bPowered && ARootPowerLine::AreAllRestored(GetWorld()))
	{
		bPowered = true;
		SetEyes(1.0f, true);
	}
}

void ARootTitan::StartEndingShot()
{
	bTitleShot = false;
	ShotElapsed = 0.0f;
	EndingCamera->SetFieldOfView(RootEndingFieldOfView);
	SetEyes(0.0f, false);
	MoveEndingCamera(0.0f);
	SetActorTickEnabled(true);
}

void ARootTitan::StartTitleShot()
{
	bTitleShot = true;
	ShotElapsed = 0.0f;
	EndingCamera->SetFieldOfView(RootTitleFieldOfView);
	MoveTitleCamera();
	SetActorTickEnabled(true);
}

void ARootTitan::StopTitleShot()
{
	if (bTitleShot)
	{
		bTitleShot = false;
		SetActorTickEnabled(false);
	}
}

void ARootTitan::MoveTitleCamera()
{
	const FVector Side = FVector::CrossProduct(FVector::UpVector, TitleShotTarget - TitleShotLocation).GetSafeNormal();
	const FVector Location = TitleShotLocation + Side * RootTitleSway * FMath::Sin(ShotElapsed * UE_TWO_PI / RootTitleSwayTime);
	EndingCamera->SetRelativeLocationAndRotation(Location, (TitleShotTarget - Location).Rotation());
}

void ARootTitan::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	ShotElapsed += DeltaSeconds;
	if (bTitleShot)
	{
		MoveTitleCamera();
		return;
	}

	MoveEndingCamera(FMath::Min(ShotElapsed / EndingShotTime, 1.0f));

	const float WakeTime = ShotElapsed - WakeDelay;
	SetEyes(GetEyeOpenness(WakeTime), WakeTime >= RootSmileTime);

	if (ShotElapsed >= FMath::Max(EndingShotTime, WakeDelay + RootEyeKeys[UE_ARRAY_COUNT(RootEyeKeys) - 1].Time))
	{
		SetActorTickEnabled(false);
	}
}

void ARootTitan::SetEyes(float Openness, bool bSmiling)
{
	const FVector LidScale(1.0, 1.0, FMath::Max(Openness, 0.01f));

	// 꺼진 눈은 머리 메시의 검은 유리가 그대로 보임
	for (UStaticMeshComponent* EyeLight : EyeLights)
	{
		EyeLight->SetVisibility(Openness > 0.0f);
		EyeLight->SetRelativeScale3D(RootEyeLightScale * LidScale);
		SetGlowColor(*EyeLight, EyeColor);
	}
	for (UStaticMeshComponent* EyeSmile : EyeSmiles)
	{
		EyeSmile->SetVisibility(bSmiling && Openness > 0.0f);
		EyeSmile->SetRelativeScale3D(LidScale);
		SetGlowColor(*EyeSmile, FLinearColor::Black);
	}
}

void ARootTitan::MoveEndingCamera(float Alpha)
{
	const FVector Location = FMath::InterpEaseInOut(EndingShotStart, EndingShotEnd, Alpha, 2.0f);
	EndingCamera->SetRelativeLocationAndRotation(Location, (EndingShotTarget - Location).Rotation());
}
