#include "Dungeon/RootTitan.h"

#include "Animation/AnimSequenceBase.h"
#include "Building/RootCabin.h"
#include "Camera/CameraComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/SpotLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Core/RootGameState.h"
#include "Dungeon/RootPowerLine.h"
#include "Dungeon/RootTitleSecrets.h"
#include "Engine/Engine.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Character.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Player/RootPlayerBody.h"
#include "Resident/RootResidentAnimInstance.h"
#include "Resident/RootResidentData.h"
#include "Shop/RootAirship.h"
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

	// 빛나는 눈알의 너비와 높이(1이면 유리를 다 채움), 바깥쪽이 처지는 각도
	struct FRootEyeShape
	{
		float Width;
		float Height;
		float Droop;
	};

	struct FRootEyeLook
	{
		FRootEyeShape Left;
		FRootEyeShape Right;
		bool bSmiling;
	};

	// ERootFace의 순서. 얼굴 그림(T_Face_Titan)을 만든 스크립트와 같은 값
	constexpr FRootEyeLook RootEyeLooks[] =
	{
		{ { 0.86f, 0.80f, 0.0f }, { 0.86f, 0.80f, 0.0f }, false },
		{ { 1.0f, 1.0f, 0.0f }, { 1.0f, 1.0f, 0.0f }, true },
		{ { 1.0f, 1.0f, 0.0f }, { 1.0f, 1.0f, 0.0f }, false },
		{ { 0.82f, 0.46f, 20.0f }, { 0.82f, 0.46f, 20.0f }, false },
		{ { 0.84f, 0.40f, -20.0f }, { 0.84f, 0.40f, -20.0f }, false },
		{ { 0.92f, 0.62f, 8.0f }, { 0.92f, 0.62f, 8.0f }, true },
		{ { 0.84f, 0.38f, -8.0f }, { 0.84f, 0.78f, 0.0f }, false },
		{ { 0.86f, 0.16f, 0.0f }, { 0.86f, 0.16f, 0.0f }, false }
	};

	// 이야기하는 동안 눈을 감고 뜨는 데 걸리는 시간과, 표정이 그대로일 때 깜빡이는 간격(초)
	constexpr float RootBlinkHalfTime = 0.1f;
	constexpr float RootBlinkInterval = 4.5f;
	constexpr float RootTalkFieldOfView = 46.0f;

	constexpr float RootEndingFieldOfView = 50.0f;
	constexpr float RootTitleFieldOfView = 34.0f;

	// 타이틀 카메라가 좌우로 천천히 오가는 폭(cm)과 한 번 오가는 시간(초)
	constexpr float RootTitleSway = 350.0f;
	constexpr float RootTitleSwayTime = 40.0f;

	// 타이틀 화면의 빈 하늘에 떠 있는 비행선
	struct FRootTitleShip
	{
		// 카메라에서 앞, 오른쪽, 위로 떨어진 거리
		FVector Offset;
		double Yaw;

		// 천천히 오가는 거리와 한 번 오가는 시간
		double DriftDistance;
		double DriftTime;
	};

	const FRootTitleShip RootTitleShips[] = {
		{FVector(12730.0, -757.0, -937.0), 118.0, 80.0, 46.0},
		{FVector(55000.0, -740.0, 5800.0), 100.0, 300.0, 150.0},
		{FVector(41000.0, -11500.0, 230.0), 108.0, 400.0, 120.0},
	};

	// 큰 비행선이 그늘져 새까맣지 않게 카메라 쪽에서 비추는 빛. 비행선에서 카메라 쪽으로 떨어진 거리와 높이
	constexpr double RootShipLightReach = 1300.0;
	constexpr double RootShipLightHeight = 500.0;
	constexpr float RootShipLightIntensity = 200000.0f;
	constexpr float RootShipLightRadius = 2600.0f;
	const FLinearColor RootShipLightColor(1.0f, 0.93f, 0.85f);

	// 비행선과 오두막의 가운데 높이(cm)와, 화면에서 이 각도(도) 안을 누르면 맞힌 것으로 봄
	constexpr double RootShipCenterHeight = 250.0;
	constexpr double RootShipTouchAngle = 2.1;
	constexpr double RootCabinCenterHeight = 300.0;
	constexpr double RootCabinTouchAngle = 1.2;

	// 누른 곳이 거신인지 가리는 원기둥의 반지름
	constexpr double RootTitanTouchRadius = 3300.0;

	// 타이틀에서 인사하는 주인공이 달려오는(돌아가는) 시간, 손을 흔드는 시간, 처음에 두 번 뛰는 시간
	constexpr float RootGreetRunTime = 2.3f;
	constexpr float RootGreetWaveTime = 2.6f;
	constexpr float RootGreetHopTime = 0.64f;
	constexpr double RootGreetHopHeight = 75.0;
	constexpr float RootGreetTurnSpeed = 14.0f;

	// 1보다 클수록 멈추기 전과 뛰기 시작할 때 서서히 빨라지고 느려짐
	constexpr float RootGreetEase = 1.4f;

	// 타이틀이 뜰 때 보이지 않을 만큼 작게 미리 그려 두는 프레임 수와 크기
	constexpr int32 RootGreetWarmFrames = 60;
	constexpr double RootGreetWarmScale = 0.001;
	constexpr double RootGreetWarmReach = 3000.0;

	// 멀리 있을 때와 가까이 왔을 때의 안개
	constexpr float RootGreetFarHaze = 0.24f;
	constexpr float RootGreetNearHaze = 0.06f;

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
	TalkFace = ERootFace::Smile;
	LastFace = ERootFace::Smile;

	static ConstructorHelpers::FObjectFinder<UStaticMesh> HeadMesh(TEXT("/Game/Root/Art/Environment/SM_TitanHead.SM_TitanHead"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> BodyMesh(TEXT("/Game/Root/Art/Environment/SM_TitanBody.SM_TitanBody"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> LeftAntennaMesh(TEXT("/Game/Root/Art/Environment/SM_TitanAntennaA.SM_TitanAntennaA"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> RightAntennaMesh(TEXT("/Game/Root/Art/Environment/SM_TitanAntennaB.SM_TitanAntennaB"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> EyeLightMesh(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> EyeSmileMesh(TEXT("/Game/Root/Art/Environment/SM_TitanEyeSmile.SM_TitanEyeSmile"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> BodyMaterial(TEXT("/Game/Root/Art/Environment/M_TitanBody.M_TitanBody"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> GlowMaterial(TEXT("/Game/Root/Art/Dungeon/M_DeviceGlow.M_DeviceGlow"));
	static ConstructorHelpers::FObjectFinder<UAnimSequenceBase> RunFinder(
		TEXT("/Game/Characters/Mannequins/Anims/Unarmed/Jog/MF_Unarmed_Jog_Fwd.MF_Unarmed_Jog_Fwd"));
	static ConstructorHelpers::FObjectFinder<UAnimSequenceBase> WaveFinder(
		TEXT("/Game/Root/Art/Characters/RootPlayer/A_RootPlayer_Wave.A_RootPlayer_Wave"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> GreeterMaterialFinder(
		TEXT("/Game/Root/Art/Characters/RootPlayer/M_RootPlayer_Misty.M_RootPlayer_Misty"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> DeckMesh(TEXT("/Game/Root/Art/Environment/SM_TitanDeck.SM_TitanDeck"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> RimMesh(TEXT("/Game/Root/Art/Environment/SM_TitanRim.SM_TitanRim"));
	DeckMeshes = { DeckMesh.Object, RimMesh.Object };
	GreeterRunAnimation = RunFinder.Object;
	GreeterWaveAnimation = WaveFinder.Object;
	GreeterMaterial = GreeterMaterialFinder.Object;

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

	SetEyes(0.0f, ERootFace::Surprise);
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
		SetEyes(1.0f, ERootFace::Smile);
	}
}

void ARootTitan::StartEndingShot()
{
	bTitleShot = false;
	ShotElapsed = 0.0f;
	EndingCamera->SetFieldOfView(RootEndingFieldOfView);
	SetEyes(0.0f, ERootFace::Surprise);
	MoveEndingCamera(0.0f);
	SetActorTickEnabled(true);
}

void ARootTitan::StartTitleShot()
{
	bTitleShot = true;
	ShotElapsed = 0.0f;
	EndingCamera->SetFieldOfView(RootTitleFieldOfView);
	for (int32 Index = TitleShips.Num(); Index < UE_ARRAY_COUNT(RootTitleShips); ++Index)
	{
		ARootAirship* Ship = GetWorld()->SpawnActor<ARootAirship>();
		TitleShips.Add(Ship);
		if (Ship && Index == 0)
		{
			UPointLightComponent* Light = NewObject<UPointLightComponent>(Ship);
			Light->SetupAttachment(Ship->GetRootComponent());
			Light->SetRelativeLocation(FRotator(0.0, 180.0 - RootTitleShips[Index].Yaw, 0.0).Vector() * RootShipLightReach
				+ FVector(0.0, 0.0, RootShipLightHeight));
			Light->SetLightColor(RootShipLightColor);
			Light->SetIntensity(RootShipLightIntensity);
			Light->SetAttenuationRadius(RootShipLightRadius);
			Light->SetCastShadows(false);
			Light->RegisterComponent();
		}
	}

	if (!TitleSecrets)
	{
		TitleSecrets = GetWorld()->SpawnActor<ARootTitleSecrets>();
	}

	GreeterWarmFrames = RootGreetWarmFrames;
	MoveTitleCamera();
	SetActorTickEnabled(true);
}

void ARootTitan::StopTitleShot()
{
	if (bTitleShot)
	{
		bTitleShot = false;
		SetActorTickEnabled(false);
		for (ARootAirship* Ship : TitleShips)
		{
			if (Ship)
			{
				Ship->Destroy();
			}
		}
		TitleShips.Empty();
		if (TitleSecrets)
		{
			TitleSecrets->Destroy();
			TitleSecrets = nullptr;
		}
		RemoveGreeter();
	}
}

void ARootTitan::StartTalk()
{
	bTalking = true;
	BlinkElapsed = RootBlinkHalfTime * 2.0f;
	EndingCamera->SetFieldOfView(RootTalkFieldOfView);
	EndingCamera->SetRelativeLocationAndRotation(TalkShotLocation, (TalkShotTarget - TalkShotLocation).Rotation());
	SetActorTickEnabled(true);
}

void ARootTitan::SetTalkFace(ERootFace NewFace)
{
	if (NewFace != TalkFace)
	{
		LastFace = TalkFace;
		TalkFace = NewFace;
		BlinkElapsed = 0.0f;
	}
}

void ARootTitan::EndTalk()
{
	bTalking = false;
	TalkFace = ERootFace::Smile;
	SetEyes(1.0f, TalkFace);
	SetActorTickEnabled(false);
}

void ARootTitan::UpdateTalk()
{
	if (BlinkElapsed >= RootBlinkInterval)
	{
		LastFace = TalkFace;
		BlinkElapsed = 0.0f;
	}

	// 앞의 표정으로 눈을 감았다가 새 표정으로 뜸
	const bool bClosing = BlinkElapsed < RootBlinkHalfTime;
	const float Openness = FMath::Min(FMath::Abs(BlinkElapsed - RootBlinkHalfTime) / RootBlinkHalfTime, 1.0f);
	SetEyes(FMath::Max(Openness, 0.05f), bClosing ? LastFace : TalkFace);
}

void ARootTitan::MoveTitleCamera()
{
	const FVector Side = FVector::CrossProduct(FVector::UpVector, TitleShotTarget - TitleShotLocation).GetSafeNormal();
	const FVector Location = TitleShotLocation + Side * RootTitleSway * FMath::Sin(ShotElapsed * UE_TWO_PI / RootTitleSwayTime);
	EndingCamera->SetRelativeLocationAndRotation(Location, (TitleShotTarget - Location).Rotation());

	// 카메라가 흔들려도 버튼과 거신 사이에 머무르도록 카메라를 따라감
	const FTransform Camera = EndingCamera->GetComponentTransform();
	if (TitleSecrets)
	{
		TitleSecrets->SetActorLocationAndRotation(Camera.GetLocation(), Camera.GetRotation());
	}
	for (int32 Index = 0; Index < TitleShips.Num(); ++Index)
	{
		if (ARootAirship* Ship = TitleShips[Index])
		{
			const FRootTitleShip& Info = RootTitleShips[Index];
			const double Drift = Info.DriftDistance * FMath::Sin(ShotElapsed * UE_TWO_PI / Info.DriftTime);
			Ship->SetActorLocationAndRotation(
				Camera.TransformPositionNoScale(Info.Offset + FVector(0.0, Drift, 0.0)),
				FRotator(0.0, Camera.Rotator().Yaw + Info.Yaw, 0.0));
		}
	}
}

bool ARootTitan::IsTouchingTitan(const FVector& Direction) const
{
	// 타이틀 카메라는 거신의 바깥에 있으므로 원기둥의 앞면에 닿는 높이만 보면 됨
	const FTransform& Titan = GetActorTransform();
	const FVector Start = Titan.InverseTransformPositionNoScale(EndingCamera->GetComponentLocation());
	const FVector Ray = Titan.InverseTransformVectorNoScale(Direction);
	const double Speed = Ray.SizeSquared2D();
	if (Speed <= UE_DOUBLE_SMALL_NUMBER)
	{
		return false;
	}

	const double Closest = -(Start.X * Ray.X + Start.Y * Ray.Y) / Speed;
	const double Reach = FMath::Square(RootTitanTouchRadius) - (Start + Ray * Closest).SizeSquared2D();
	return Closest > 0.0 && Reach > 0.0 && Start.Z + Ray.Z * (Closest - FMath::Sqrt(Reach / Speed)) < 0.0;
}

void ARootTitan::TouchTitle(const FVector& Direction)
{
	if (!bTitleShot || !TitleSecrets)
	{
		return;
	}

	const FVector Camera = EndingCamera->GetComponentLocation();
	const auto IsNear = [&Camera, &Direction](const FVector& Target, double Angle)
	{
		return FVector::DotProduct((Target - Camera).GetSafeNormal(), Direction) > FMath::Cos(FMath::DegreesToRadians(Angle));
	};

	if (ARootAirship* Ship = TitleShips.IsEmpty() ? nullptr : TitleShips[0].Get())
	{
		const FVector Center = Ship->GetActorLocation() + FVector(0.0, 0.0, RootShipCenterHeight);
		if (IsNear(Center, RootShipTouchAngle))
		{
			Ship->Cheer();
			TitleSecrets->ReleaseLanterns(Center);
			return;
		}
	}

	const TActorIterator<ARootCabin> Cabin(GetWorld());
	if (Cabin && IsNear(Cabin->GetActorLocation() + FVector(0.0, 0.0, RootCabinCenterHeight), RootCabinTouchAngle))
	{
		TitleSecrets->LightCabin();
	}
	else if (IsTouchingTitan(Direction))
	{
		GreetFromFarm();
	}
	else if (Direction.Z > 0.0)
	{
		TitleSecrets->DropStars();
	}
	else
	{
		TitleSecrets->TouchCloud(Direction);
	}
}

bool ARootTitan::DressGreeter()
{
	if (GreeterRoot)
	{
		return true;
	}

	// 지금 주인공의 몸을 그대로 빌림
	const APlayerController* PlayerController = GetWorld()->GetFirstPlayerController();
	const ACharacter* Player = PlayerController ? Cast<ACharacter>(PlayerController->GetPawn()) : nullptr;
	USkeletalMeshComponent* Source = Player ? RootPlayerBody::FindVisible(*Player) : nullptr;
	if (!Source || !Source->GetSkeletalMeshAsset() || !GreeterRunAnimation || !GreeterWaveAnimation)
	{
		return false;
	}

	GreeterRoot = NewObject<USceneComponent>(this);
	GreeterRoot->SetupAttachment(Head);
	GreeterRoot->RegisterComponent();
	GreeterRoot->SetRelativeScale3D(FVector(RootGreetWarmScale));

	const auto AddBody = [this](const USkeletalMeshComponent& Model, USceneComponent& Parent, const FTransform& Transform)
	{
		USkeletalMeshComponent* Body = NewObject<USkeletalMeshComponent>(this);
		Body->SetupAttachment(&Parent);
		Body->SetRelativeTransform(Transform);
		Body->SetCollisionProfileName(TEXT("NoCollision"));
		Body->SetCastShadow(false);
		Body->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
		Body->SetSkeletalMeshAsset(Model.GetSkeletalMeshAsset());
		return Body;
	};

	const USkeletalMeshComponent& Mannequin = *Player->GetMesh();
	GreeterPose = AddBody(Mannequin, *GreeterRoot,
		FTransform(Mannequin.GetRelativeRotation(), FVector::ZeroVector, Mannequin.GetRelativeScale3D()));
	GreeterPose->SetAnimInstanceClass(URootResidentAnimInstance::StaticClass());
	GreeterPose->RegisterComponent();

	// 보이는 몸의 애니메이션은 붙어 있는 부모의 자세를 따라 함
	GreeterBody = GreeterPose;
	if (Source != &Mannequin)
	{
		GreeterPose->SetVisibility(false);
		GreeterBody = AddBody(*Source, *GreeterPose, Source->GetRelativeTransform());
		GreeterBody->SetAnimInstanceClass(Source->GetAnimClass());
		GreeterBody->RegisterComponent();
	}
	for (int32 Index = 0; Index < GreeterBody->GetNumMaterials(); ++Index)
	{
		GreeterBody->SetMaterial(Index, GreeterMaterial);
	}
	return true;
}

void ARootTitan::GreetFromFarm()
{
	if (bTitleShot && GreetElapsed < 0.0f && DressGreeter())
	{
		GreeterWarmFrames = 0;
		GreeterBody->SetForcedLOD(0);
		GreetElapsed = 0.0f;
		GreeterRoot->SetRelativeScale3D(FVector(GreeterScale));
		SetGreeterActive(true);
		UpdateGreeter(0.0f);
	}
}

void ARootTitan::SetGreeterActive(bool bActive)
{
	GreeterBody->SetVisibility(bActive);
	GreeterBody->SetComponentTickEnabled(bActive);
	GreeterPose->SetComponentTickEnabled(bActive);
}

void ARootTitan::RemoveGreeter()
{
	GreetElapsed = -1.0f;
	if (GreeterRoot)
	{
		if (GreeterBody != GreeterPose)
		{
			GreeterBody->DestroyComponent();
		}
		GreeterPose->DestroyComponent();
		GreeterRoot->DestroyComponent();
		GreeterRoot = nullptr;
		GreeterPose = nullptr;
		GreeterBody = nullptr;
	}
}

void ARootTitan::UpdateGreeter(float DeltaSeconds)
{
	if (GreetElapsed < 0.0f || !GreeterRoot)
	{
		return;
	}

	const float LeaveTime = RootGreetRunTime + RootGreetWaveTime;
	GreetElapsed += DeltaSeconds;
	if (GreetElapsed >= LeaveTime + RootGreetRunTime)
	{
		GreetElapsed = -1.0f;
		SetGreeterActive(false);
		return;
	}

	// 메모리 정리가 움직이는 도중에 끼어들지 않게 끝난 뒤로 미룸
	GEngine->DelayGarbageCollection();

	// 카메라에서 본 방향으로 자리를 정함
	const FVector Toward = TitleShotLocation.GetSafeNormal2D();
	const FVector Right = FVector::CrossProduct(FVector::UpVector, -Toward);
	const auto Place = [&Toward, &Right](const FVector& Offset)
	{
		return Toward * Offset.X + Right * Offset.Y + FVector::UpVector * Offset.Z;
	};
	const FVector Start = Place(GreeterStart);
	const FVector End = Place(GreeterEnd);

	const bool bArriving = GreetElapsed < RootGreetRunTime;
	const bool bLeaving = GreetElapsed >= LeaveTime;

	// 0은 달려 나오는 자리, 1은 인사하는 자리
	float Progress = 1.0f;
	FVector Facing = Toward;
	if (bArriving)
	{
		Progress = 1.0f - FMath::Pow(1.0f - GreetElapsed / RootGreetRunTime, RootGreetEase);
		Facing = End - Start;
	}
	else if (bLeaving)
	{
		Progress = 1.0f - FMath::Pow((GreetElapsed - LeaveTime) / RootGreetRunTime, RootGreetEase);
		Facing = Start - End;
	}

	FVector Location = FMath::Lerp(Start, End, Progress);
	const float WaveElapsed = GreetElapsed - RootGreetRunTime;
	if (WaveElapsed >= 0.0f && WaveElapsed < RootGreetHopTime)
	{
		Location.Z += RootGreetHopHeight * FMath::Abs(FMath::Sin(WaveElapsed / RootGreetHopTime * UE_TWO_PI));
	}

	const FRotator Rotation(0.0, Facing.Rotation().Yaw, 0.0);
	GreeterRoot->SetRelativeLocation(Location);
	GreeterRoot->SetRelativeRotation(GreetElapsed > 0.0f
		? FMath::RInterpTo(GreeterRoot->GetRelativeRotation(), Rotation, DeltaSeconds, RootGreetTurnSpeed) : Rotation);

	GreeterBody->SetScalarParameterValueOnMaterials(TEXT("Haze"), FMath::Lerp(RootGreetFarHaze, RootGreetNearHaze, Progress));
	GreeterBody->SetScalarParameterValueOnMaterials(TEXT("GroundZ"), GreeterRoot->GetComponentLocation().Z);

	if (URootResidentAnimInstance* Animation = Cast<URootResidentAnimInstance>(GreeterPose->GetAnimInstance()))
	{
		Animation->Play(bArriving || bLeaving ? GreeterRunAnimation : GreeterWaveAnimation, true);
	}
}

void ARootTitan::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (bTalking)
	{
		BlinkElapsed += DeltaSeconds;
		UpdateTalk();
		return;
	}

	ShotElapsed += DeltaSeconds;
	if (bTitleShot)
	{
		MoveTitleCamera();

		// 처음 눌렀을 때 멈칫하지 않도록 인사하는 몸을 미리 만들어 그려 둔 뒤 숨김
		// 작게 그리면 가장 단순한 LOD만 쓰이므로 프레임마다 1~4로 바꿔 모두 그림. 0이면 원래대로 저절로 고름
		if (GreeterWarmFrames > 0 && DressGreeter())
		{
			// 거신에 가려지면 그려지지 않으므로 카메라 바로 앞에 둠
			GreeterRoot->SetWorldLocation(EndingCamera->GetComponentLocation() + EndingCamera->GetForwardVector() * RootGreetWarmReach);
			GreeterBody->SetForcedLOD(--GreeterWarmFrames > 0 ? GreeterWarmFrames % 4 + 1 : 0);
			if (GreeterWarmFrames == 0)
			{
				SetGreeterActive(false);
			}
		}
		UpdateGreeter(DeltaSeconds);
		return;
	}

	MoveEndingCamera(FMath::Min(ShotElapsed / EndingShotTime, 1.0f));

	const float WakeTime = ShotElapsed - WakeDelay;
	SetEyes(GetEyeOpenness(WakeTime), WakeTime >= RootSmileTime ? ERootFace::Smile : ERootFace::Surprise);

	if (ShotElapsed >= FMath::Max(EndingShotTime, WakeDelay + RootEyeKeys[UE_ARRAY_COUNT(RootEyeKeys) - 1].Time))
	{
		SetActorTickEnabled(false);
	}
}

void ARootTitan::SetEyes(float Openness, ERootFace Face)
{
	static_assert(UE_ARRAY_COUNT(RootEyeLooks) == static_cast<int32>(ERootFace::Sleepy) + 1);
	const FRootEyeLook& Look = RootEyeLooks[static_cast<int32>(Face)];
	const float Lid = FMath::Max(Openness, 0.01f);

	// 꺼진 눈은 머리 메시의 검은 유리가 그대로 보임
	for (int32 Index = 0; Index < EyeLights.Num(); ++Index)
	{
		// 왼쪽 눈이 먼저 들어 있음
		const double Side = Index == 0 ? -1.0 : 1.0;
		const FRootEyeShape& Shape = Index == 0 ? Look.Left : Look.Right;

		UStaticMeshComponent* EyeLight = EyeLights[Index];
		EyeLight->SetVisibility(Openness > 0.0f);
		EyeLight->SetRelativeRotation(FRotator(0.0, RootEyeAngle * Side, Shape.Droop * Side));
		EyeLight->SetRelativeScale3D(RootEyeLightScale * FVector(1.0, Shape.Width, Shape.Height * Lid));
		SetGlowColor(*EyeLight, EyeColor);

		UStaticMeshComponent* EyeSmile = EyeSmiles[Index];
		EyeSmile->SetVisibility(Look.bSmiling && Openness > 0.0f);
		EyeSmile->SetRelativeScale3D(FVector(1.0, 1.0, Shape.Height * Lid));
		SetGlowColor(*EyeSmile, FLinearColor::Black);
	}
}

void ARootTitan::SetEyeLight(float Glow)
{
	SetEyes(Glow > 0.0f ? 1.0f : 0.0f, ERootFace::Surprise);
	for (UStaticMeshComponent* EyeLight : EyeLights)
	{
		SetGlowColor(*EyeLight, EyeColor * Glow);
	}
}

void ARootTitan::AddDeck()
{
	// 인트로의 거신은 하늘의 빛만 받음
	FaceLight->SetVisibility(false);
	for (UStaticMesh* DeckMesh : DeckMeshes)
	{
		UStaticMeshComponent* Part = NewObject<UStaticMeshComponent>(this);
		Part->SetupAttachment(Head);
		Part->SetStaticMesh(DeckMesh);
		Part->SetCollisionProfileName(TEXT("NoCollision"));
		Part->SetCanEverAffectNavigation(false);
		Part->RegisterComponent();
	}
}

void ARootTitan::MoveEndingCamera(float Alpha)
{
	const FVector Location = FMath::InterpEaseInOut(EndingShotStart, EndingShotEnd, Alpha, 2.0f);
	EndingCamera->SetRelativeLocationAndRotation(Location, (EndingShotTarget - Location).Rotation());
}
