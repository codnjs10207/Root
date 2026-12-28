#include "Prologue/RootIntroScene.h"

#include "Animation/AnimSequenceBase.h"
#include "Camera/CameraComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/AudioComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/InputComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "ContentStreaming.h"
#include "Core/RootUserSettings.h"
#include "DayCycle/RootBed.h"
#include "Dungeon/RootTitan.h"
#include "Effect/RootCameraShake.h"
#include "Effect/RootEffect.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Pet/RootPet.h"
#include "Player/RootPlayerController.h"
#include "Prologue/RootIntroStage.h"
#include "Shop/RootAirship.h"
#include "Sound/SoundWave.h"
#include "UI/RootIntroWidget.h"
#include "UI/RootScreenTransition.h"
#include "UObject/ConstructorHelpers.h"
#include "Weather/RootCloudSea.h"
#include "Weather/RootWeatherParticleComponent.h"
#include "Weather/RootWeatherSky.h"

#define LOCTEXT_NAMESPACE "RootIntroScene"

namespace
{
	struct FRootIntroCut
	{
		// 보여 주는 시간(초). 음악을 만든 스크립트(SourceArt/Intro/src/music.py)와 같은 값
		float Duration;

		// 밝아지고 어두워지는 시간. 0이면 바로 이어 붙임
		float FadeIn;
		float FadeOut;

		// 구름이 시작되는 높이(m)
		float CloudHeight;

		// 밝기. 1이 오르면 두 배로 밝아짐
		float Exposure;
	};

	// ARootIntroScene::ECut의 순서
	const FRootIntroCut RootCuts[] =
	{
		{ 7.0f, 1.2f, 0.0f, -172.0f, 0.05f },
		{ 5.0f, 0.0f, 0.35f, -160.0f, 0.0f },
		{ 4.5f, 0.35f, 0.0f, -160.0f, 0.35f },
		{ 4.2f, 0.0f, 0.5f, -160.0f, 0.35f },
		{ 5.0f, 0.6f, 0.0f, -168.0f, 0.0f },
		{ 5.0f, 0.0f, 0.6f, -168.0f, 0.0f },
		{ 6.0f, 0.5f, 0.6f, -150.0f, 0.0f },
		{ 5.5f, 0.6f, 0.4f, -150.0f, 0.4f },
		{ 5.5f, 0.5f, 0.0f, -96.0f, 0.0f },
		{ 3.4f, 0.0f, 0.0f, -78.0f, 0.0f },
		{ 2.2f, 0.0f, 0.0f, -78.0f, 0.0f },
		{ 4.6f, 0.0f, 0.0f, -78.0f, 0.0f },
		{ 9.5f, 0.0f, 0.0f, -78.0f, 0.0f }
	};

	// 미리보기와 밝기를 맞추려고 모든 컷에 더하는 값
	constexpr float RootExposure = 0.0f;

	constexpr int32 RootIntroZOrder = 25;
	constexpr float RootLandingBrightenTime = 0.8f;

	// 그림과 셰이더가 준비되도록 장면을 시작하기 전에 어두운 채로 컷마다 미리 그리는 프레임 수
	constexpr int32 RootWarmFrames = 5;

	// 컷이 바뀔 때 흐릿한 그림이 보이지 않도록, 장면이 끝날 때까지 텍스처를 가장 또렷하게 올려 두는 시간(초)
	constexpr float RootPrestreamTime = 90.0f;
	constexpr float RootPrestreamLimit = 2.0f;

	// 멈칫한 프레임에서 장면이 건너뛰지 않게 한 번에 나아가는 시간의 한도(초)
	constexpr float RootMaxStep = 0.1f;

	// 자막이 나타나는 때와 걸리는 시간, 사라지기 시작하는 때(컷이 끝나기 전)
	constexpr float RootCaptionDelay = 0.5f;
	constexpr float RootIntroCaptionTime = 0.6f;
	constexpr float RootCaptionLeaveTime = 0.5f;

	// 건너뛰는 키의 안내를 보여 주는 시간
	constexpr float RootSkipShowTime = 6.0f;
	constexpr float RootSkipFadeTime = 1.0f;

	// 제목이 떠오르기 시작하는 때와 걸리는 시간
	constexpr float RootIntroLogoDelay = 4.0f;
	constexpr float RootIntroLogoTime = 1.6f;

	// 농장, 광장, 던전에서 멀리 떨어진 세트의 자리
	const FVector RootStageLocation(-1500000.0, -1500000.0, 0.0);
	const FVector RootIndoorLocation(-1500000.0, 1500000.0, 0.0);

	// 거신이 한 걸음을 딛는 시간(초)과 1초에 나아가는 거리(cm)
	constexpr double RootStrideTime = 2.2;
	constexpr double RootWalkSpeed = 650.0;

	constexpr double RootFilmWidth = 36.0;
	constexpr int32 RootTitanCount = 4;

	// 음악 소리가 끝난 뒤 남은 울림을 줄이는 시간
	constexpr float RootIntroMusicFadeTime = 1.2f;

	// 머리 위에 떨어지는 낙하의 속도(m/s)와, 땅에 닿기 직전의 높이가 되도록 정한 시작 높이(m)
	constexpr double RootFallHeight = 36.0;
	constexpr double RootFallSpeed = 13.0;

	// 착지하는 컷에서 먼저 살펴보는 방향. 새 농장의 의자와 차원문이 주인공과 겹치지 않는 쪽
	constexpr double RootLandingTurn = 112.0;

	// 제목 컷에서 주인공이 서 있는 농장의 자리(m)
	const FVector RootTitleSpot(14.0, -9.0, 0.0);

	// 실내에서 멀어질수록 묻히는 어둠
	const FLinearColor RootIndoorHaze(0.010f, 0.020f, 0.028f);

	// 첫 컷에서 거신의 앞을 비추는 약한 빛
	const FVector RootFillDirection(0.75, 0.62, 0.25);

	// 거신의 눈을 게임보다 밝게 켬
	constexpr float RootEyeGlow = 3.5f;

	const FName RootEyeColorParameter(TEXT("EyeColor"));
	const FName RootEyeTintParameter(TEXT("EyeTint"));

	// 충전 침대 밑에 깔린 나무 널판
	const FName RootBedDeckMesh(TEXT("SM_WoodDeck"));

	double SmoothRamp(double From, double To, double Value)
	{
		return FMath::SmoothStep(From, To, Value);
	}

	// 농장의 자리(m, 왼쪽이 +Y)를 월드의 자리(cm)로 바꿈. 농장 바닥의 가운데가 월드의 원점
	FVector ToFarmPoint(const FVector& Meters)
	{
		return FVector(Meters.X, -Meters.Y, Meters.Z) * 100.0;
	}

	FVector GetYawDirection(double Yaw)
	{
		return FRotator(0.0, Yaw, 0.0).Vector();
	}

	// 해 뜰 녘의 금빛
	FRootSceneSky GetGoldSky()
	{
		FRootSceneSky Sky;
		Sky.SunColor = FLinearColor(1.0f, 0.54f, 0.27f);
		Sky.SunIntensity = 7.0f;
		Sky.Zenith = FLinearColor(0.07f, 0.19f, 0.48f);
		Sky.Horizon = FLinearColor(1.10f, 0.58f, 0.26f);
		Sky.Halo = FLinearColor(2.4f, 1.0f, 0.30f);
		Sky.Disc = FLinearColor(60.0f, 38.0f, 18.0f);
		Sky.Ground = FLinearColor(0.70f, 0.44f, 0.30f);
		Sky.CloudLight = FLinearColor(2.5f, 1.55f, 0.80f);
		Sky.CloudShade = FLinearColor(0.30f, 0.36f, 0.55f);
		return Sky;
	}

	// 거신들의 눈이 꺼지는 해 질 녘
	FRootSceneSky GetDuskSky()
	{
		FRootSceneSky Sky;
		Sky.SunColor = FLinearColor(1.0f, 0.34f, 0.17f);
		Sky.SunIntensity = 5.5f;
		Sky.Zenith = FLinearColor(0.035f, 0.06f, 0.17f);
		Sky.Horizon = FLinearColor(0.62f, 0.30f, 0.27f);
		Sky.Halo = FLinearColor(1.3f, 0.42f, 0.20f);
		Sky.Disc = FLinearColor(30.0f, 10.0f, 4.0f);
		Sky.Ground = FLinearColor(0.28f, 0.20f, 0.27f);
		Sky.CloudLight = FLinearColor(1.7f, 0.62f, 0.36f);
		Sky.CloudShade = FLinearColor(0.20f, 0.22f, 0.42f);
		Sky.Stars = 0.35f;
		return Sky;
	}

	// 농장에 닿는 날의 아침
	FRootSceneSky GetDawnSky()
	{
		FRootSceneSky Sky;
		Sky.SunColor = FLinearColor(1.0f, 0.66f, 0.44f);
		Sky.SunIntensity = 7.5f;
		Sky.Zenith = FLinearColor(0.045f, 0.21f, 0.62f);
		Sky.Horizon = FLinearColor(1.05f, 0.66f, 0.42f);
		Sky.HorizonPower = 0.36f;
		Sky.Halo = FLinearColor(1.8f, 0.95f, 0.38f);
		Sky.Disc = FLinearColor(60.0f, 42.0f, 24.0f);
		Sky.Ground = FLinearColor(0.66f, 0.56f, 0.50f);
		Sky.SkyLight = 0.85f;
		Sky.CloudLight = FLinearColor(2.5f, 1.75f, 1.10f);
		Sky.CloudShade = FLinearColor(0.34f, 0.44f, 0.66f);
		Sky.HazeStart = 60.0f;
		Sky.HazeDistance = 3000.0f;
		return Sky;
	}

	FText GetIntroCaption(int32 CutIndex)
	{
		const FText Captions[] =
		{
			LOCTEXT("Walk", "거신이 걸으면, 그 자리의 땅이 나았습니다."),
			LOCTEXT("Face", "그래서 거신들은 쉬지 않고 걸었습니다."),
			LOCTEXT("Vein", "몸속에 작은 벌레들이 숨어들어"),
			LOCTEXT("Bite", "동력선을 갉아 먹기 전까지는."),
			LOCTEXT("Darken", "거신들의 눈이 하나둘 꺼지고,"),
			LOCTEXT("LastEyes", "마지막 거신마저 깊이 잠들었습니다."),
			LOCTEXT("Years", "그래도 발은 멈추지 않아, 잠든 채로 마흔 해를 걸었습니다."),
			LOCTEXT("Wake", "중앙 관제소가 마지막 관리자를 깨웁니다.")
		};
		return CutIndex < UE_ARRAY_COUNT(Captions) ? Captions[CutIndex] : FText::GetEmpty();
	}
}

ARootIntroScene::ARootIntroScene()
{
	static_assert(UE_ARRAY_COUNT(RootCuts) == static_cast<int32>(ECut::Count));

	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.TickGroup = TG_PostPhysics;

	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot")));
	Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
	Camera->SetupAttachment(RootComponent);
	FPostProcessSettings& Lens = Camera->PostProcessSettings;
	Lens.bOverride_VignetteIntensity = true;
	Lens.VignetteIntensity = 0.55f;
	Lens.bOverride_BloomIntensity = true;
	Lens.BloomIntensity = 1.0f;
	Lens.bOverride_ColorSaturation = true;
	Lens.ColorSaturation = FVector4(1.0, 1.0, 1.0, 1.05);
	Lens.bOverride_ColorGain = true;
	Lens.bOverride_ColorContrast = true;
	Lens.ColorContrast = FVector4(1.0, 1.0, 1.0, 1.08);
	Lens.bOverride_MotionBlurAmount = true;
	Lens.MotionBlurAmount = 0.35f;

	// 컷마다 정한 밝기로 고정함. 자동 노출은 컷이 바뀔 때와 마흔 해의 낮밤에서 출렁임
	Lens.bOverride_AutoExposureMethod = true;
	Lens.AutoExposureMethod = AEM_Manual;
	Lens.bOverride_AutoExposureApplyPhysicalCameraExposure = true;
	Lens.AutoExposureApplyPhysicalCameraExposure = false;
	Lens.bOverride_AutoExposureBias = true;

	FillLight = CreateDefaultSubobject<UDirectionalLightComponent>(TEXT("FillLight"));
	FillLight->SetupAttachment(RootComponent);
	FillLight->SetUsingAbsoluteRotation(true);
	FillLight->SetWorldRotation((-RootFillDirection).Rotation());
	FillLight->SetIntensity(2.6f);
	FillLight->SetLightColor(FLinearColor(1.0f, 0.72f, 0.50f));
	FillLight->SetCastShadows(false);
	FillLight->SetAtmosphereSunLight(false);
	FillLight->SetVisibility(false);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> BoardMesh(TEXT("/Game/Root/Art/Environment/SM_JumpBoard.SM_JumpBoard"));
	Board = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Board"));
	Board->SetupAttachment(RootComponent);
	Board->SetStaticMesh(BoardMesh.Object);
	Board->SetCollisionProfileName(TEXT("NoCollision"));
	Board->SetCanEverAffectNavigation(false);
	Board->SetRelativeScale3D(FVector(1.0, 0.5, 1.0));
	Board->SetVisibility(false);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> WindMesh(TEXT("/Game/Root/Art/Weather/SM_Weather_Wind.SM_Weather_Wind"));
	Wind = CreateDefaultSubobject<URootWeatherParticleComponent>(TEXT("Wind"));
	Wind->SetupAttachment(RootComponent);
	Wind->SetStaticMesh(WindMesh.Object);
	Wind->Settings.Count = 46;
	Wind->Settings.Velocity = FVector(0.0f, 0.0f, 1200.0f);
	Wind->Settings.Scale = FVector(1.4f, 0.12f, 0.12f);
	Wind->Settings.Extent = FVector(420.0f, 420.0f, 500.0f);
	Wind->Settings.AlignAxis = FVector::ForwardVector;
	Wind->Settings.Color = FLinearColor(0.9f, 0.95f, 1.0f);
	Wind->Settings.Opacity = 0.7f;
	Wind->SetVisibility(false);

	static ConstructorHelpers::FObjectFinder<USoundWave> MusicFinder(TEXT("/Game/Root/Audio/BGM/SW_Intro_Music.SW_Intro_Music"));
	static ConstructorHelpers::FObjectFinder<USoundWave> SoundFinder(TEXT("/Game/Root/Audio/BGM/SW_Intro_Sound.SW_Intro_Sound"));
	Music = MusicFinder.Object;
	Sound = SoundFinder.Object;

	const auto FindAnimation = [](const TCHAR* Name) -> UAnimSequenceBase*
	{
		const FString Path = FString::Printf(TEXT("/Game/Root/Art/Characters/RootPlayer/A_RootPlayer_Intro%s.A_RootPlayer_Intro%s"), Name, Name);
		return ConstructorHelpers::FObjectFinderOptional<UAnimSequenceBase>(*Path).Get();
	};
	WakeAnimation = FindAnimation(TEXT("Wake"));
	JumpAnimation = FindAnimation(TEXT("Jump"));
	FallAnimation = FindAnimation(TEXT("Fall"));
	LandAnimation = FindAnimation(TEXT("Land"));
	StandAnimation = FindAnimation(TEXT("Stand"));
}

void ARootIntroScene::Start(ARootPlayerController& Viewer)
{
	PlayerController = &Viewer;
	Character = Viewer.GetPawn<ACharacter>();
	Body = RootPlayerBody::FindVisible(*Character);
	LandingTransform = Character->GetActorTransform();
	LandedYaw = FindClearYaw();

	// 장면이 끝날 때까지 캐릭터는 컷마다 정해 준 자리에만 있음
	Character->GetCharacterMovement()->StopMovementImmediately();
	Character->GetCharacterMovement()->DisableMovement();
	HeldItems = RootPlayerBody::HideHeldItems(*Body);
	BodyMaterial = Body->CreateDynamicMaterialInstance(0);
	if (BodyMaterial)
	{
		BodyMaterial->GetVectorParameterValue(RootEyeColorParameter, HeroEyeColor);
		BodyMaterial->GetScalarParameterValue(RootEyeTintParameter, HeroEyeTint);
	}

	FActorSpawnParameters SpawnParameters;
	SpawnParameters.Owner = this;
	SpawnParameters.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	for (int32 Index = 0; Index < RootTitanCount; ++Index)
	{
		ARootTitan* Titan = GetWorld()->SpawnActor<ARootTitan>(RootStageLocation, FRotator::ZeroRotator, SpawnParameters);
		Titan->AddDeck();
		Titans.Add(Titan);
	}
	Clouds = GetWorld()->SpawnActor<ARootCloudSea>(RootStageLocation, FRotator::ZeroRotator, SpawnParameters);
	Stage = GetWorld()->SpawnActor<ARootIntroStage>(RootIndoorLocation, FRotator::ZeroRotator, SpawnParameters);
	Airship = GetWorld()->SpawnActor<ARootAirship>(RootStageLocation, FRotator::ZeroRotator, SpawnParameters);
	Airship->SetPresent(false);
	Wind->SpawnParticles();
	for (AActor* Shown : TArray<AActor*>{ Stage, Titans[0], Airship, Character, this })
	{
		Shown->PrestreamTextures(RootPrestreamTime, true);
	}
	if (TActorIterator<ARootWeatherSky> SkyIterator(GetWorld()); SkyIterator)
	{
		Sky = *SkyIterator;
	}

	ShowPets(false);

	EnableInput(PlayerController);
	const FKey SkipKeys[] = { EKeys::SpaceBar, EKeys::E, EKeys::Enter, EKeys::LeftMouseButton };
	for (const FKey& SkipKey : SkipKeys)
	{
		InputComponent->BindKey(SkipKey, IE_Pressed, this, &ARootIntroScene::Leave);
	}

	Widget = CreateWidget<URootIntroWidget>(PlayerController, URootIntroWidget::StaticClass());
	Widget->AddToViewport(RootIntroZOrder);

	BeginCut(ECut::Walk);
	UpdateCut(0.0f);
	UpdateFade();
}

void ARootIntroScene::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (!Character)
	{
		return;
	}

	if (!bPlaying)
	{
		const int32 WarmCut = WarmFrames++ / RootWarmFrames;
		if (WarmCut < static_cast<int32>(ECut::Count))
		{
			if (static_cast<int32>(Cut) != WarmCut)
			{
				BeginCut(static_cast<ECut>(WarmCut));
			}
			UpdateCut(0.0f);
			return;
		}

		// 막이 걷히기를 기다렸다가 장면과 음악을 함께 시작
		if (URootScreenTransition::IsBusy(*this))
		{
			return;
		}
		IStreamingManager::Get().BlockTillAllRequestsFinished(RootPrestreamLimit);
		BeginCut(ECut::Walk);
		bPlaying = true;
		const URootUserSettings& Settings = URootUserSettings::Get();
		MusicPlayer = UGameplayStatics::SpawnSound2D(this, Music, Settings.GetMusicVolume());
		SoundPlayer = UGameplayStatics::SpawnSound2D(this, Sound, Settings.GetEffectVolume());
		DeltaSeconds = 0.0f;
	}

	const float Step = FMath::Min(DeltaSeconds, RootMaxStep);
	CutTime += Step;
	const float Duration = RootCuts[static_cast<int32>(Cut)].Duration;
	if (CutTime >= Duration)
	{
		if (Cut == ECut::Title)
		{
			Leave();
		}
		else
		{
			const float Extra = CutTime - Duration;
			BeginCut(static_cast<ECut>(static_cast<uint8>(Cut) + 1));
			CutTime = Extra;
		}
	}
	UpdateCut(Step);
	UpdateFade();
	UpdateCaption();
}

void ARootIntroScene::BeginCut(ECut NewCut)
{
	Cut = NewCut;
	CutTime = 0.0f;
	StageDrift = FVector::ZeroVector;
	Clouds->SetActorLocation(RootStageLocation);
	SetFocus(0.0f, 0.0f);

	const bool bIndoors = Cut == ECut::Vein || Cut == ECut::Bite || Cut == ECut::Wake;
	Stage->ShowVein(Cut == ECut::Vein || Cut == ECut::Bite);
	Stage->ShowHold(Cut == ECut::Wake);
	Board->SetVisibility(Cut == ECut::Edge);
	Wind->SetVisibility(Cut == ECut::Fall);
	Airship->SetPresent(Cut >= ECut::Arrive && Cut != ECut::Fall);
	Clouds->SetActorHiddenInGame(bIndoors || Cut >= ECut::Edge);
	Clouds->SetCloudHeight(RootCuts[static_cast<int32>(Cut)].CloudHeight);
	ShowBeds(Cut != ECut::Land);

	const bool bCrowd = Cut == ECut::Walk || Cut == ECut::Darken;
	const bool bAlone = Cut == ECut::Face || Cut == ECut::LastEyes || Cut == ECut::Years || Cut == ECut::Arrive;
	ShowTitans(bCrowd ? RootTitanCount : (bAlone ? 1 : 0));
	for (ARootTitan* Titan : Titans)
	{
		const bool bAwake = Cut == ECut::Walk || Cut == ECut::Face || Cut == ECut::Darken || Cut == ECut::LastEyes;
		Titan->SetEyeLight(bAwake ? RootEyeGlow : 0.0f);
	}

	Camera->PostProcessSettings.AutoExposureBias = RootExposure + RootCuts[static_cast<int32>(Cut)].Exposure;
	FillLight->SetVisibility(Cut == ECut::Walk);

	// 세트에서는 구리가 누렇게 뜨지 않게 하고, 농장이 보이는 컷은 게임의 색 그대로 둠
	Camera->PostProcessSettings.ColorGain = Cut < ECut::Arrive ? FVector4(1.02, 0.95, 1.0, 1.0) : FVector4(1.0, 0.98, 1.0, 1.0);

	if (bIndoors && Sky)
	{
		FRootSceneSky Dark;
		Dark.Center = RootIndoorLocation;
		Dark.SkyLight = 0.0f;
		if (Cut != ECut::Wake)
		{
			Dark.Horizon = RootIndoorHaze;
			Dark.HazeStart = 3.0f;
			Dark.HazeDistance = 46.0f;
		}
		Sky->ShowSceneSky(Dark);
	}

	UAnimSequenceBase* Animation = nullptr;
	switch (Cut)
	{
	case ECut::Wake:
		Animation = WakeAnimation;
		break;
	case ECut::Edge:
		Animation = JumpAnimation;
		break;
	case ECut::Fall:
		Animation = FallAnimation;
		break;
	case ECut::Land:
		Animation = LandAnimation;
		break;
	case ECut::Title:
		Animation = StandAnimation;
		break;
	default:
		break;
	}
	PoseHero(Animation);
	Character->SetActorHiddenInGame(Cut < ECut::Wake || Cut == ECut::Arrive);
	SetHeroEyes(1.0f);

	if (Cut == ECut::Land && bPlaying)
	{
		const FVector Ground = LandingTransform.GetLocation() - FVector(0.0, 0.0, Character->GetCapsuleComponent()->GetScaledCapsuleHalfHeight());
		ARootEffect::Spawn(this, ERootEffect::Land, Ground);
		URootCameraShake::Shake(this, 0.75f);
	}

	// 앞 컷의 잔상과 밝기가 남지 않게 함
	PlayerController->PlayerCameraManager->SetGameCameraCutThisFrame();
}

void ARootIntroScene::UpdateCut(float DeltaSeconds)
{
	switch (Cut)
	{
	case ECut::Walk:
		UpdateWalk();
		break;
	case ECut::Face:
		UpdateFace();
		break;
	case ECut::Vein:
	{
		Stage->UpdateVein(CutTime);
		const FVector Origin = Stage->GetActorLocation();
		PlaceCamera(Origin + FVector(-100.0 + CutTime * 130.0, -25.0, 115.0 + CutTime * 5.0),
			Origin + FVector(1200.0 + CutTime * 130.0, 10.0, 155.0), 24.0f);
		break;
	}
	case ECut::Bite:
	{
		Stage->UpdateBite(CutTime, DeltaSeconds);
		const FVector Origin = Stage->GetActorLocation() + ARootIntroStage::BiteLocation;
		PlaceCamera(Origin + FVector(205.0 + CutTime * 10.0, -28.0 - CutTime * 3.0, 62.0), Origin + FVector(412.0, -155.0, 60.0), 33.0f);
		SetFocus(240.0f, 3.2f);
		break;
	}
	case ECut::Darken:
		UpdateDarken();
		break;
	case ECut::LastEyes:
		UpdateLastEyes();
		break;
	case ECut::Years:
		UpdateYears();
		break;
	case ECut::Wake:
		UpdateWake();
		break;
	case ECut::Arrive:
		UpdateArrive();
		break;
	case ECut::Edge:
		UpdateEdge();
		break;
	case ECut::Fall:
		UpdateFall(DeltaSeconds);
		break;
	case ECut::Land:
		UpdateLand();
		break;
	case ECut::Title:
		UpdateTitle();
		break;
	default:
		break;
	}

	if (ShownAnimation)
	{
		// 애니메이션은 이미 이번 프레임의 자세를 정했으므로 바로 다시 계산함
		Body->SetPosition(CutTime, false);
		Body->TickAnimation(0.0f, false);
		Body->RefreshBoneTransforms();
	}
}

void ARootIntroScene::UpdateFade()
{
	const FRootIntroCut& Info = RootCuts[static_cast<int32>(Cut)];
	const float In = Info.FadeIn > 0.0f ? FMath::SmoothStep(0.0f, Info.FadeIn, CutTime) : 1.0f;
	const float Out = Info.FadeOut > 0.0f ? FMath::SmoothStep(0.0f, Info.FadeOut, Info.Duration - CutTime) : 1.0f;
	PlayerController->PlayerCameraManager->SetManualCameraFade(1.0f - FMath::Min(In, Out), FLinearColor::Black, false);
}

void ARootIntroScene::UpdateCaption()
{
	const float Duration = RootCuts[static_cast<int32>(Cut)].Duration;
	Widget->SetCaption(GetIntroCaption(static_cast<int32>(Cut)));
	Widget->SetCaptionOpacity(FMath::Min(FMath::SmoothStep(0.0f, RootIntroCaptionTime, CutTime - RootCaptionDelay),
		FMath::SmoothStep(0.0f, RootCaptionLeaveTime, Duration - CutTime)));
	Widget->SetSkipOpacity(Cut == ECut::Walk ? 0.6f * FMath::SmoothStep(0.0f, RootSkipFadeTime, RootSkipShowTime - CutTime) : 0.0f);
	Widget->SetLogo(Cut == ECut::Title ? FMath::Clamp((CutTime - RootIntroLogoDelay) / RootIntroLogoTime, 0.0f, 1.0f) : 0.0f);
}

void ARootIntroScene::UpdateWalk()
{
	const double Time = CutTime;
	WalkTitan(0, FVector(0.0, 0.0, 0.0), 24.0, 0.0);
	WalkTitan(1, FVector(-330.0, 300.0, -14.0), 20.0, 1.1);
	WalkTitan(2, FVector(-700.0, -250.0, -20.0), 28.0, 2.3);
	WalkTitan(3, FVector(-1250.0, 240.0, -30.0), 18.0, 0.6);
	FRootSceneSky Gold = GetGoldSky();
	Gold.SunColor = FLinearColor(1.0f, 0.46f, 0.20f);
	Gold.SunIntensity = 11.0f;
	Gold.HazeStart = 260.0f;
	Gold.HazeDistance = 1900.0f;
	ShowSky(FVector(-0.84, 0.62, 0.115), Gold);
	PlaceCamera(ToWorld(FVector(345.0 - Time * 2.0, -165.0 + Time * 6.0, -112.0 + Time * 1.8)),
		ToWorld(FVector(-60.0, 52.0 + Time * 1.2, -58.0)), 31.0f);
}

void ARootIntroScene::UpdateFace()
{
	const double Time = CutTime;
	WalkTitan(0, FVector::ZeroVector, 0.0, 0.8, 1.0, true);
	FRootSceneSky Gold = GetGoldSky();
	Gold.SunColor = FLinearColor(1.0f, 0.42f, 0.19f);
	Gold.SunIntensity = 4.5f;
	ShowSky(FVector(0.30, -0.92, 0.22), Gold);
	PlaceCamera(ToWorld(FVector(112.0 - Time * 1.6, -52.0 + Time * 3.4, -66.0 + Time * 1.2)), ToWorld(FVector(6.0, 2.0, -31.0)), 38.0f);
}

void ARootIntroScene::UpdateDarken()
{
	const double Time = CutTime;
	const FVector Spots[] = { { 40.0, 60.0, -4.0 }, { -330.0, -90.0, -14.0 }, { -620.0, 250.0, -20.0 }, { -760.0, -420.0, -24.0 } };
	const double Yaws[] = { 52.0, 30.0, 20.0, 34.0 };
	const double Phases[] = { 0.0, 1.1, 2.3, 0.6 };

	// 눈이 꺼지는 때. 가장 가까운 거신은 끝까지 켜져 있음
	const double OffTimes[] = { 99.0, 1.3, 2.5, 3.7 };
	constexpr double FlickerTime = 0.45;
	constexpr double FlickerPeriod = 0.16;
	for (int32 Index = 0; Index < RootTitanCount; ++Index)
	{
		WalkTitan(Index, Spots[Index], Yaws[Index], Phases[Index], 0.8);
		const double SinceOff = Time - OffTimes[Index];
		const bool bFlash = SinceOff < FlickerTime && FMath::Fmod(FMath::Max(SinceOff, 0.0), FlickerPeriod) < 0.07;
		Titans[Index]->SetEyeLight(RootEyeGlow * (SinceOff < 0.0 ? 1.0f : (bFlash ? 0.6f : 0.0f)));
	}
	FRootSceneSky Dusk = GetDuskSky();
	Dusk.HazeStart = 250.0f;
	Dusk.HazeDistance = 1500.0f;
	ShowSky(FVector(0.35, 0.90, 0.10), Dusk);
	PlaceCamera(ToWorld(FVector(320.0, -160.0 + Time * 2.0, -108.0)), ToWorld(FVector(-60.0, Time, -60.0)), 42.0f);
}

void ARootIntroScene::UpdateLastEyes()
{
	const double Time = CutTime;
	const double Glow = FMath::Pow(1.0 - SmoothRamp(1.0, 3.4, Time), 1.6);
	const bool bFlicker = Time > 0.9 && FMath::FloorToInt32(Time * 11.0) % 3 == 0;
	Titans[0]->SetEyeLight(RootEyeGlow * static_cast<float>(Glow * (bFlicker ? 0.72 : 1.0)));
	WalkTitan(0, FVector::ZeroVector, 0.0, 0.3, 0.8, true);
	FRootSceneSky Dusk = GetDuskSky();
	Dusk.SunIntensity = 3.6f;
	Dusk.SkyLight = 0.55f;
	ShowSky(FVector(0.25, 0.93, 0.10), Dusk);
	PlaceCamera(ToWorld(FVector(92.0 + Time, 46.0 - Time * 0.7, -40.0)), ToWorld(FVector(12.0, 3.0, -29.5)), 50.0f);
}

void ARootIntroScene::UpdateYears()
{
	// 거신은 화면 가운데에서 걷고, 해와 달과 구름만 빠르게 지나감
	constexpr double TitanYaw = 30.0;
	constexpr double DriftSpeed = 16000.0;
	const double Time = CutTime;
	StageDrift = GetYawDirection(-TitanYaw) * DriftSpeed * Time;
	Clouds->SetActorLocation(ToWorld(FVector::ZeroVector));
	WalkTitan(0, FVector(-6.0, 8.0, 0.0), TitanYaw, 0.4, 0.9, true);

	// 해가 뜨고 질 때는 천천히, 한낮과 한밤은 빠르게 지나가야 화면이 깜빡이지 않음
	const double EvenAngle = Time * 2.4 + 0.5;
	const double Angle = EvenAngle - 0.32 * FMath::Sin(EvenAngle * 2.0);
	const double Height = FMath::Sin(Angle);
	const float Night = static_cast<float>(SmoothRamp(-0.2, 0.5, -Height));
	const float Low = static_cast<float>(FMath::Exp(-FMath::Square(Height / 0.30)));
	const bool bSun = Height > -0.12;

	FRootSceneSky Day;
	Day.SunColor = bSun ? FMath::Lerp(FLinearColor(1.0f, 0.92f, 0.80f), FLinearColor(1.0f, 0.5f, 0.25f), Low) : FLinearColor(0.5f, 0.65f, 1.0f);
	const float Rise = static_cast<float>(bSun ? SmoothRamp(-0.12, 0.3, Height) : SmoothRamp(0.12, 0.5, -Height));
	Day.SunIntensity = (bSun ? 6.0f : 3.0f) * Rise;
	Day.Zenith = FMath::Lerp(FLinearColor(0.13f, 0.30f, 0.62f), FLinearColor(0.006f, 0.012f, 0.04f), Night);
	Day.Horizon = FMath::Lerp(FMath::Lerp(FLinearColor(0.62f, 0.74f, 0.90f), FLinearColor(0.95f, 0.55f, 0.36f), Low), FLinearColor(0.03f, 0.05f, 0.11f), Night);
	Day.Halo = FMath::Lerp(FLinearColor(0.5f, 0.4f, 0.3f), FLinearColor(0.05f, 0.07f, 0.12f), Night);
	Day.Ground = FMath::Lerp(FLinearColor(0.4f, 0.4f, 0.42f), FLinearColor(0.03f, 0.04f, 0.07f), Night);
	Day.CloudLight = Day.SunColor * ((bSun ? 2.4f : 0.5f) * Rise);
	Day.CloudShade = FMath::Lerp(FLinearColor(0.32f, 0.42f, 0.62f), FLinearColor(0.035f, 0.055f, 0.12f), Night);
	Day.HazeStart = 80.0f;
	Day.HazeDistance = 2600.0f;
	Day.Stars = Night;
	Day.SkyLight = FMath::Lerp(0.8f, 1.6f, Night);
	ShowSky(bSun ? FVector(FMath::Cos(Angle) * 0.8, -0.55, FMath::Max(Height, 0.0) * 0.9 + 0.08) : FVector(-0.5, -0.6, 0.6), Day);
	PlaceCamera(ToWorld(FVector(235.0, -120.0, -70.0 + Time * 2.0)), ToWorld(FVector(0.0, 26.0, -52.0)), 35.0f);
}

void ARootIntroScene::UpdateWake()
{
	const double Time = CutTime;
	const FVector Origin = Stage->GetActorLocation() + ARootIntroStage::HoldLocation;

	// 한 번 깜빡인 뒤에 눈이 켜짐
	const float Glow = Time < 1.0 ? 0.0f : (Time < 1.08 ? 0.5f : (Time < 1.2 ? 0.0f : 1.0f));
	SetHeroEyes(Glow);
	Stage->SetWakeLight(Glow);
	PlaceHero(Origin + FVector(0.0, 0.0, 42.0), 0.0);
	PlaceCamera(Origin + FVector(205.0 - Time * 7.0, 100.0 - Time * 10.0, 112.0 + Time * 5.0),
		Origin + FVector(0.0, -13.0, 127.0 + 10.0 * SmoothRamp(1.3, 2.5, Time)), 52.0f);
	SetFocus(static_cast<float>(205.0 - Time * 8.0), 1.2f);
}

void ARootIntroScene::UpdateArrive()
{
	const double Time = CutTime;
	WalkTitan(0, FVector(-20.0, 0.0, 0.0), -8.0, 0.5, 0.8);
	ShowSky(FVector(-0.10, -0.95, 0.26), GetDawnSky());
	const FVector Ship(150.0 - Time * 9.0, -44.0 + Time * 1.6, -33.0 + Time * 3.0);
	PlaceAirship(ToWorld(Ship), FRotator(5.0, -166.0, 0.0));
	PlaceCamera(ToWorld(Ship + FVector(21.0 + Time * 0.8, -9.0, -3.4 - Time * 0.2)), ToWorld(Ship + FVector(-30.0, 17.0, 3.6 + Time * 0.5)), 26.0f);
}

void ARootIntroScene::UpdateEdge()
{
	// 잠깐 웅크렸다가 뛰어내리는 때
	constexpr double JumpTime = 2.35;
	constexpr double BoardYaw = -20.0;
	const FVector Edge = ToFarmPoint(FVector(-22.0, -8.0, 35.6));
	const FVector Forward = GetYawDirection(BoardYaw);
	const FVector Right = GetYawDirection(BoardYaw + 90.0);
	const double Time = CutTime;
	const double Air = FMath::Max(Time - JumpTime, 0.0);

	// 뛰어오를 때 머리가 화면 밖으로 나가지 않게 따라 올려다봄
	const double Follow = SmoothRamp(2.2, 2.6, Time) * (1.0 - SmoothRamp(2.75, 3.3, Time));

	ShowSky(FVector(-0.35, -0.90, 0.22), GetDawnSky());
	Board->SetWorldLocationAndRotation(Edge, FRotator(0.0, BoardYaw, 0.0));
	PlaceAirship(ToFarmPoint(FVector(-26.0, -9.0, 34.0)), FRotator(0.0, -70.0, 0.0));
	PlaceHero(Edge + Forward * (Air * 320.0 - 5.0) + FVector(0.0, 0.0, Air * 260.0 - 490.0 * Air * Air), BoardYaw);
	PlaceCamera(Edge - Forward * (250.0 - Time * 12.0) + Right * 100.0 + FVector(0.0, 0.0, 195.0),
		Edge + Forward * 900.0 - Right * 140.0 - FVector(0.0, 0.0, 340.0 - 150.0 * Follow), 24.0f);
}

void ARootIntroScene::UpdateFall(float DeltaSeconds)
{
	const double Time = CutTime;
	const double Height = (RootFallHeight - RootFallSpeed * Time - Time * Time) * 100.0;
	const FVector Feet = LandingTransform.GetLocation() + FVector(0.0, 0.0, Height - Character->GetCapsuleComponent()->GetScaledCapsuleHalfHeight());

	ShowSky(FVector(0.25, -0.80, 0.50), GetDawnSky());
	PlaceHero(Feet, -200.0, -72.0 - 3.0 * FMath::Sin(Time * 5.0));
	PlaceCamera(Feet + FVector(160.0, -150.0, 270.0), Feet + FVector(-50.0, 55.0, -55.0 + Time * 30.0), static_cast<float>(18.0 + Time * 7.0));
	Wind->SetWorldLocation(Feet);
	Wind->Advance(DeltaSeconds);
}

void ARootIntroScene::UpdateLand()
{
	const double Time = CutTime;
	const double Rise = SmoothRamp(0.9, 1.9, Time);
	const FRotator Facing(0.0, LandedYaw, 0.0);
	const FVector Feet = LandingTransform.GetLocation() - FVector(0.0, 0.0, Character->GetCapsuleComponent()->GetScaledCapsuleHalfHeight());

	ShowSky(FVector(-0.45, -0.85, 0.22), GetDawnSky());
	PlaceHero(Feet, LandedYaw + 20.0);
	PlaceAirship(Feet + Facing.RotateVector(FVector(-1200.0 - Time * 400.0, -1300.0 - Time * 240.0, 1000.0 + Time * 150.0)),
		FRotator(5.0, LandedYaw - 155.0, 0.0));
	PlaceCamera(Feet + Facing.RotateVector(FVector(370.0, 220.0 - Time * 12.0, 40.0 + 12.0 * Rise)),
		Feet + Facing.RotateVector(FVector(-50.0, -75.0, 105.0 + 45.0 * Rise)), 26.0f);
}

void ARootIntroScene::UpdateTitle()
{
	// 주인공 곁에서 시작해 빙 돌며 물러나, 거신의 머리 위가 다 보일 때 제목이 뜸
	constexpr double PullTime = 6.5;
	const double Time = CutTime;
	const double Pull = 1.0 - FMath::Pow(1.0 - FMath::Min(Time / PullTime, 1.0), 2.6);
	const double Angle = FMath::DegreesToRadians(-38.0 + Pull * 14.0);
	const double Distance = FMath::Lerp(6.0, 70.0, Pull);
	const FVector Offset(FMath::Cos(Angle) * Distance, FMath::Sin(Angle) * Distance, FMath::Lerp(1.9, 17.0, Pull));

	ShowSky(FVector(-0.35, -0.90, 0.22), GetDawnSky());
	PlaceHero(ToFarmPoint(RootTitleSpot), 30.0);
	PlaceAirship(ToFarmPoint(FVector(-60.0 - Time * 9.0, 70.0 + Time * 6.0, 34.0 + Time * 2.0)), FRotator(5.0, -146.0, 0.0));
	PlaceCamera(ToFarmPoint(RootTitleSpot + Offset), ToFarmPoint(FMath::Lerp(RootTitleSpot + FVector(0.0, 0.0, 1.3), FVector(0.0, 26.0, -3.5), Pull)), 28.0f);
}

void ARootIntroScene::WalkTitan(int32 Index, const FVector& Start, double Yaw, double Phase, double Stride, bool bInPlace)
{
	const double Time = CutTime + Phase;
	const double Angle = Time * UE_PI / RootStrideTime;
	const double Sway = FMath::Sin(Angle) * Stride;
	const double Distance = bInPlace ? 0.0 : Time * RootWalkSpeed * Stride;

	// 두 발 사이에서 몸이 떠오르고, 발을 디딜 때 가장 낮아짐
	const double Lift = 280.0 * Stride * FMath::Pow(FMath::Abs(FMath::Cos(Angle)), 1.4);
	Titans[Index]->SetActorLocationAndRotation(ToWorld(Start) + GetYawDirection(-Yaw) * Distance + FVector(0.0, -160.0 * Sway, Lift),
		FRotator(-1.2 * Stride, -Yaw - 2.4 * Sway, 1.7 * Sway));
}

void ARootIntroScene::ShowTitans(int32 Count)
{
	for (int32 Index = 0; Index < Titans.Num(); ++Index)
	{
		Titans[Index]->SetActorHiddenInGame(Index >= Count);
	}
}

void ARootIntroScene::ShowSky(const FVector& ToSun, FRootSceneSky SceneSky)
{
	if (Sky)
	{
		SceneSky.Center = Cut < ECut::Edge ? ToWorld(FVector::ZeroVector) : FVector::ZeroVector;
		SceneSky.ToSun = FVector(ToSun.X, -ToSun.Y, ToSun.Z).GetSafeNormal();
		Sky->ShowSceneSky(SceneSky);
	}
}

FVector ARootIntroScene::ToWorld(const FVector& Meters) const
{
	return RootStageLocation + StageDrift + FVector(Meters.X, -Meters.Y, Meters.Z) * 100.0;
}

void ARootIntroScene::PlaceCamera(const FVector& Location, const FVector& Target, float Lens)
{
	Camera->SetWorldLocationAndRotation(Location, (Target - Location).Rotation());
	Camera->SetFieldOfView(static_cast<float>(FMath::RadiansToDegrees(2.0 * FMath::Atan(RootFilmWidth * 0.5 / Lens))));
}

void ARootIntroScene::SetFocus(float Distance, float Aperture)
{
	FPostProcessSettings& Lens = Camera->PostProcessSettings;
	Lens.bOverride_DepthOfFieldFocalDistance = Distance > 0.0f;
	Lens.DepthOfFieldFocalDistance = Distance;
	Lens.bOverride_DepthOfFieldFstop = Distance > 0.0f;
	Lens.DepthOfFieldFstop = Aperture;
}

void ARootIntroScene::PlaceHero(const FVector& Feet, double Yaw, double Pitch)
{
	const FRotator Rotation(Pitch, Yaw, 0.0);
	const FVector Center(0.0, 0.0, Character->GetCapsuleComponent()->GetScaledCapsuleHalfHeight());
	Character->SetActorLocationAndRotation(Feet + Rotation.RotateVector(Center), Rotation, false, nullptr, ETeleportType::TeleportPhysics);
}

void ARootIntroScene::PoseHero(UAnimSequenceBase* Animation)
{
	if (Animation)
	{
		Body->PlayAnimation(Animation, false);
		Body->Stop();
	}
	else if (ShownAnimation)
	{
		Body->SetAnimationMode(EAnimationMode::AnimationBlueprint);
	}
	ShownAnimation = Animation;
}

void ARootIntroScene::SetHeroEyes(float Glow)
{
	if (BodyMaterial)
	{
		// 다 켜졌을 때는 플레이어가 고른 눈빛을 그대로 씀
		const bool bLit = Glow >= 1.0f;
		BodyMaterial->SetVectorParameterValue(RootEyeColorParameter, HeroEyeColor * Glow);
		BodyMaterial->SetScalarParameterValue(RootEyeTintParameter, bLit ? HeroEyeTint : 1.0f);
	}
}

void ARootIntroScene::ShowPets(bool bShow)
{
	for (ARootPet* Pet : TActorRange<ARootPet>(GetWorld()))
	{
		Pet->SetActorHiddenInGame(!bShow);
	}
}

void ARootIntroScene::ShowBeds(bool bShow)
{
	for (ARootBed* Bed : TActorRange<ARootBed>(GetWorld()))
	{
		Bed->SetActorHiddenInGame(!bShow);

		for (AStaticMeshActor* Deck : TActorRange<AStaticMeshActor>(GetWorld()))
		{
			const UStaticMesh* DeckMesh = Deck->GetStaticMeshComponent()->GetStaticMesh();
			if (DeckMesh && DeckMesh->GetFName() == RootBedDeckMesh
				&& Deck->GetComponentsBoundingBox().IsInsideXY(Bed->GetActorLocation()))
			{
				Deck->SetActorHiddenInGame(!bShow);
			}
		}
	}
}

void ARootIntroScene::PlaceAirship(const FVector& Location, const FRotator& Rotation)
{
	Airship->SetActorLocationAndRotation(Location, Rotation);
}

double ARootIntroScene::FindClearYaw() const
{
	constexpr int32 DirectionCount = 8;
	const FVector Focus = LandingTransform.GetLocation();
	const FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(RootLandingCamera), false, Character);
	for (int32 Index = 0; Index < DirectionCount; ++Index)
	{
		const double Yaw = LandingTransform.Rotator().Yaw + RootLandingTurn + Index * 360.0 / DirectionCount;
		const FVector CameraLocation = Focus + FRotator(0.0, Yaw, 0.0).RotateVector(FVector(370.0, 220.0, -40.0));
		if (!GetWorld()->SweepTestByChannel(Focus, CameraLocation, FQuat::Identity, ECC_Camera, FCollisionShape::MakeSphere(30.0f), QueryParams))
		{
			return Yaw;
		}
	}
	return LandingTransform.Rotator().Yaw;
}

void ARootIntroScene::Leave()
{
	// 어두워지는 동안에도 장면은 계속 움직임
	if (!bLeaving)
	{
		bLeaving = true;
		for (UAudioComponent* Player : { MusicPlayer.Get(), SoundPlayer.Get() })
		{
			if (Player)
			{
				Player->FadeOut(RootIntroMusicFadeTime, 0.0f);
			}
		}
		URootScreenTransition::Play(*this, [WeakThis = TWeakObjectPtr<ARootIntroScene>(this)]()
		{
			if (WeakThis.IsValid())
			{
				WeakThis->Finish();
			}
		}, RootLandingBrightenTime);
	}
}

void ARootIntroScene::Finish()
{
	SetActorTickEnabled(false);
	PoseHero(nullptr);
	SetHeroEyes(1.0f);
	RootPlayerBody::ShowHeldItems(HeldItems);
	ShowPets(true);
	ShowBeds(true);
	Character->SetActorHiddenInGame(false);
	Character->TeleportTo(LandingTransform.GetLocation(), LandingTransform.Rotator(), false, true);
	Character->GetCharacterMovement()->StopMovementImmediately();
	Character->GetCharacterMovement()->SetMovementMode(MOVE_Walking);

	if (Sky)
	{
		Sky->HideSceneSky();
	}
	for (ARootTitan* Titan : Titans)
	{
		Titan->Destroy();
	}
	Clouds->Destroy();
	Stage->Destroy();
	Airship->Destroy();
	Widget->RemoveFromParent();
	PlayerController->PlayerCameraManager->SetManualCameraFade(0.0f, FLinearColor::Black, false);
	PlayerController->PlayerCameraManager->StopCameraFade();
	PlayerController->SetControlRotation(LandingTransform.Rotator());
	PlayerController->FinishIntro();
	Destroy();
}

#undef LOCTEXT_NAMESPACE
