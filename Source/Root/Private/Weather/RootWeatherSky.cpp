#include "Weather/RootWeatherSky.h"

#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/LightComponent.h"
#include "Components/PostProcessComponent.h"
#include "Components/SkyAtmosphereComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/VolumetricCloudComponent.h"
#include "Core/RootGameState.h"
#include "Engine/DirectionalLight.h"
#include "Engine/ExponentialHeightFog.h"
#include "Engine/SkyLight.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "HAL/IConsoleManager.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Math/RandomStream.h"
#include "Player/RootPlayerController.h"
#include "UObject/ConstructorHelpers.h"
#include "Weather/RootCloudSea.h"
#include "Weather/RootWeatherData.h"
#include "Weather/RootWeatherEffect.h"

DEFINE_LOG_CATEGORY_STATIC(LogRootWeather, Log, All);

namespace
{
	// 던전 안개가 빛을 받아 보이는 거리(cm). 던전의 길이보다 조금 김
	constexpr float RootDungeonFogDistance = 7000.0f;

	// 한밤에 안개 색에 곱하는 값
	constexpr float RootNightFogScale = 0.06f;

	// 해가 지평선에서 이만큼(도) 내려가면 빛이 모두 사라지고 달로 바뀜
	constexpr float RootTwilightDepth = 9.0f;

	// 흐린 날씨의 밤 사진이 까맣게 나오지 않게 하는 햇빛 배율의 하한과, 달이 낮을 때의 높이(도)와 밝기 하한.
	// 해가 이 높이(도)까지 낮아지면 달빛으로 바꾸고, 지평선에 닿을 때까지 RootPhotoDuskLight에서 하한까지 밝힘
	constexpr float RootPhotoNightLight = 0.8f;
	constexpr float RootPhotoMoonHeight = 40.0f;
	constexpr float RootPhotoMoonFloor = 1.0f;
	constexpr float RootPhotoDuskHeight = 4.0f;
	constexpr float RootPhotoDuskLight = 0.5f;

	// 사진을 찍는 거리(cm)가 이보다 멀면 안개를 옅게 함
	constexpr double RootPhotoFogDistance = 3000.0;

	// 장면이 하늘을 정하는 동안의 시각(분)
	constexpr int32 RootSceneMinute = 720;

	// 맵의 하늘 구가 멀리 있는 장면의 세트까지 감싸도록 키우는 배율
	constexpr double RootSceneDomeScale = 5.0;

	// 안개의 농도 1이 1m마다 가리는 정도로 거리를 농도로 바꾸는 값
	constexpr float RootHazeScale = 14.43f;
	constexpr float RootHazeFalloff = 0.001f;
	constexpr float RootHazeSunExponent = 6.0f;
	constexpr float RootHazeStrength = 0.9f;

	// 이보다 멀리 있는 하늘 구에는 안개를 입히지 않음(cm)
	constexpr float RootHazeCutoff = 2000000.0f;

	// 농장 전체를 덮도록 날씨 입자를 넓히는 배율과, 상자의 가운데를 농장 바닥에서 올리는 높이
	constexpr double RootPhotoSpread = 2.6;
	constexpr double RootPhotoSpreadHeight = 1200.0;

	constexpr int32 RootStarCount = 420;
	constexpr int32 RootStarSeed = 7;

	// 구름 바다의 공(반지름 1km)보다 안쪽에 두어야 가려지지 않음
	constexpr float RootStarDistance = 90000.0f;

	// 던전과 집에서는 그리지 않음
	constexpr int32 RootStarDrawDistance = 300000;

	// 뜰 때 0, 질 때 1이 되는 진행도를 높이(도)로 바꿈. 범위를 벗어나면 지평선 아래로 내려감
	float GetHeightInSky(float Progress, float MaxHeight)
	{
		return MaxHeight * FMath::Sin(FMath::Clamp(Progress, -0.5f, 1.5f) * UE_PI);
	}
}

ARootWeatherSky::ARootWeatherSky()
{
	PrimaryActorTick.bCanEverTick = true;

	PostProcess = CreateDefaultSubobject<UPostProcessComponent>(TEXT("PostProcess"));
	SetRootComponent(PostProcess);
	PostProcess->bUnbound = true;

	static ConstructorHelpers::FObjectFinder<UStaticMesh> StarMesh(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> StarMaterialFinder(
		TEXT("/Game/Root/Art/Weather/M_WeatherParticle.M_WeatherParticle"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> SceneDomeFinder(TEXT("/Game/Root/Art/Weather/M_SceneSky.M_SceneSky"));
	SceneDomeBase = SceneDomeFinder.Object;
	Stars = CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("Stars"));
	Stars->SetupAttachment(PostProcess);
	Stars->SetUsingAbsoluteRotation(true);
	Stars->SetUsingAbsoluteScale(true);
	Stars->SetStaticMesh(StarMesh.Object);
	Stars->SetMaterial(0, StarMaterialFinder.Object);
	Stars->SetCollisionProfileName(TEXT("NoCollision"));
	Stars->SetCanEverAffectNavigation(false);
	Stars->SetCastShadow(false);
	Stars->SetCullDistances(RootStarDrawDistance, RootStarDrawDistance);
	Stars->SetVisibility(false);
}

void ARootWeatherSky::BeginPlay()
{
	Super::BeginPlay();

	FindSkyActors();
	CreateStars();

	if (ARootGameState* RootGameState = GetWorld()->GetGameState<ARootGameState>())
	{
		RootGameState->OnWeatherChanged.AddDynamic(this, &ARootWeatherSky::HandleWeatherChanged);
		HandleWeatherChanged(RootGameState->GetCurrentWeather());
	}
}

void ARootWeatherSky::FindSkyActors()
{
	if (TActorIterator<ADirectionalLight> SunIterator(GetWorld()); SunIterator)
	{
		Sun = *SunIterator;
		ClearSunIntensity = Sun->GetLightComponent()->Intensity;
		ClearSunColor = Sun->GetLightComponent()->GetLightColor();
		ClearSunRotation = Sun->GetActorRotation();

		// 맵에 Stationary로 놓았어도 시각에 따라 움직일 수 있게 함
		Sun->GetLightComponent()->SetMobility(EComponentMobility::Movable);

		// 뇌우의 번개 조명과 겹쳐도 반투명과 안개는 항상 태양을 기준으로 그림
		CastChecked<UDirectionalLightComponent>(Sun->GetLightComponent())->SetForwardShadingPriority(1);
	}
	else
	{
		UE_LOG(LogRootWeather, Warning, TEXT("No DirectionalLight in the level. Weather will not change the sun."));
	}

	if (TActorIterator<AExponentialHeightFog> FogIterator(GetWorld()); FogIterator)
	{
		Fog = *FogIterator;
		ClearFogDensity = Fog->GetComponent()->FogDensity;
		ClearFogFalloff = Fog->GetComponent()->FogHeightFalloff;
		ClearFogColor = Fog->GetComponent()->FogInscatteringLuminance;
		ClearFogStart = Fog->GetComponent()->StartDistance;
		ClearFogCutoff = Fog->GetComponent()->FogCutoffDistance;
		ClearFogSunColor = Fog->GetComponent()->DirectionalInscatteringLuminance;
		ClearFogSunExponent = Fog->GetComponent()->DirectionalInscatteringExponent;
	}
	else
	{
		UE_LOG(LogRootWeather, Warning, TEXT("No ExponentialHeightFog in the level. Weather will not change the fog."));
	}

	if (TActorIterator<ASkyLight> SkyLightIterator(GetWorld()); SkyLightIterator)
	{
		SkyLight = *SkyLightIterator;
		ClearSkyLightIntensity = SkyLight->GetLightComponent()->Intensity;
	}

	for (const AStaticMeshActor* MeshActor : TActorRange<AStaticMeshActor>(GetWorld()))
	{
		UStaticMeshComponent* Mesh = MeshActor->GetStaticMeshComponent();
		const UMaterialInterface* Material = Mesh->GetMaterial(0);
		if (Material && Material->GetMaterial()->bIsSky)
		{
			SkyDome = Mesh;
			ClearDomeMaterial = Mesh->GetMaterial(0);
		}
	}
}

void ARootWeatherSky::CreateStars()
{
	StarMaterial = Stars->CreateDynamicMaterialInstance(0);
	if (StarMaterial)
	{
		StarMaterial->SetVectorParameterValue(TEXT("Color"), FLinearColor(0.85f, 0.92f, 1.0f));
		StarMaterial->SetScalarParameterValue(TEXT("Glow"), 2.0f);
	}

	// 매번 같은 자리에 별이 뜨도록 정해진 순서의 난수를 씀
	FRandomStream Random(RootStarSeed);
	TArray<FTransform> StarTransforms;
	for (int32 Index = 0; Index < RootStarCount; ++Index)
	{
		FVector Direction = Random.VRand();
		Direction.Z = FMath::Abs(Direction.Z);
		const double Scale = Random.FRandRange(0.9f, 2.6f);
		StarTransforms.Emplace(FQuat::Identity, Direction * RootStarDistance, FVector(Scale));
	}
	Stars->AddInstances(StarTransforms, false);
}

void ARootWeatherSky::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	// 해가 매 프레임 움직이면 그림자를 계속 새로 그려야 하므로 게임 속 1분마다 옮김
	if (GetSkyMinute() != ShownMinute || IsShowingScene() != bShownScene)
	{
		UpdateSky();
	}
}

void ARootWeatherSky::SetIndoors(bool bNewIndoors)
{
	bIndoors = bNewIndoors;
	UpdateSky();
}

bool ARootWeatherSky::IsShowingScene() const
{
	const ARootPlayerController* PlayerController = GetWorld()->GetFirstPlayerController<ARootPlayerController>();
	return PlayerController && PlayerController->IsWatchingScene();
}

void ARootWeatherSky::UpdateSky()
{
	const ARootGameState* RootGameState = GetWorld()->GetGameState<ARootGameState>();
	if (!RootGameState)
	{
		return;
	}

	ShownMinute = GetSkyMinute();
	bShownScene = IsShowingScene();

	const float Sunrise = RootGameState->GetSunriseMinute();
	const float Sunset = RootGameState->GetSunsetMinute();
	const float SunHeight = GetHeightInSky((ShownMinute - Sunrise) / (Sunset - Sunrise), NoonSunHeight);

	// 낮에는 0, 해가 완전히 진 뒤에는 1
	const float Night = SceneSky || bShownScene ? 0.0f : 1.0f - FMath::SmoothStep(-RootTwilightDepth, 4.0f, SunHeight);
	const URootWeatherData* Weather = GetSkyWeather();
	UpdateSun(Weather, Night);
	UpdateFog(Weather, Night);

	// 구름이 짙은 날에는 별이 보이지 않음
	const float StarOpacity = SceneSky ? SceneSky->Stars : Weather && !Weather->bShowsStars ? 0.0f : FMath::SmoothStep(0.6f, 1.0f, Night);
	Stars->SetVisibility(StarOpacity > 0.0f);
	if (StarMaterial)
	{
		StarMaterial->SetScalarParameterValue(TEXT("Opacity"), StarOpacity);
	}

	PostProcess->Settings.bOverride_AutoExposureBias = !bInDungeon && !bIndoors && Night > 0.0f;
	PostProcess->Settings.AutoExposureBias = NightExposure * Night;
}

void ARootWeatherSky::UpdateSun(const URootWeatherData* Weather, float Night)
{
	if (!Sun)
	{
		return;
	}

	const ARootGameState* RootGameState = GetWorld()->GetGameState<ARootGameState>();
	const float Sunrise = RootGameState->GetSunriseMinute();
	const float Sunset = RootGameState->GetSunsetMinute();
	const float DayLength = Sunset - Sunrise;

	const FLinearColor SunColor = Weather ? Weather->SunColor : ClearSunColor;
	FRotator Rotation = ClearSunRotation;
	FLinearColor Color = SunColor;
	float Brightness = 1.0f;
	float WeatherScale = Weather ? Weather->SunIntensityScale : 1.0f;

	if (SceneSky)
	{
		Rotation = (-SceneSky->ToSun).Rotation();
		Color = SceneSky->SunColor;
	}
	else if (!bShownScene)
	{
		float Progress = (ShownMinute - Sunrise) / DayLength;
		float Height = GetHeightInSky(Progress, NoonSunHeight);
		const float SunHeight = Height;
		const bool bPhotoLit = IsPhotoLit();
		if (!bPhotoLit && SunHeight > -RootTwilightDepth)
		{
			Color = SunColor * FMath::Lerp(HorizonSunColor, FLinearColor::White, FMath::SmoothStep(0.0f, 25.0f, Height));
			Brightness = FMath::SmoothStep(-RootTwilightDepth, -2.0f, Height);
		}
		else
		{
			// 해가 없는 동안 같은 조명을 달로 씀. 자정을 넘겨도, 사진에서 해가 지기 조금 전에도 진행도가 이어지게 함
			const float HalfDay = DayLength * 0.5f;
			const float SinceSunset = FMath::Fmod(ShownMinute - Sunset + HalfDay + ARootGameState::MinutesPerDay, ARootGameState::MinutesPerDay) - HalfDay;
			Progress = SinceSunset / (ARootGameState::MinutesPerDay - DayLength);
			Height = GetHeightInSky(Progress, MidnightMoonHeight);
			Color = MoonColor;
			Brightness = FMath::SmoothStep(3.0f, 14.0f, Height);
			if (bPhotoLit)
			{
				Height = FMath::Max(Height, RootPhotoMoonHeight);
				Brightness = FMath::Max(Brightness, RootPhotoMoonFloor * FMath::Lerp(1.0f, RootPhotoDuskLight, FMath::Clamp(SunHeight / RootPhotoDuskHeight, 0.0f, 1.0f)));
				WeatherScale = RootPhotoNightLight;
			}
			Brightness *= MoonBrightness;
		}
		Rotation = FRotator(-Height, ClearSunRotation.Yaw + (Progress - 0.5f) * SkyTurnAngle, 0.0f);
	}

	const float Intensity = SceneSky ? SceneSky->SunIntensity : ClearSunIntensity * Brightness * WeatherScale;
	Sun->SetActorRotation(Rotation);
	ULightComponent* SunComponent = Sun->GetLightComponent();
	SunComponent->SetIntensity(Intensity);
	SunComponent->SetLightColor(Color);

	// 농장과 광장이 저마다의 구름 바다를 가지므로 지금 불러온 것을 모두 맞춤. 해와 달이 바뀌는 순간에도 구름이 새까매지지 않게 함
	const float CloudIntensity = FMath::Max(Intensity * (1.0f - Night), ClearSunIntensity * MoonBrightness);
	for (ARootCloudSea* CloudSea : TActorRange<ARootCloudSea>(GetWorld()))
	{
		if (SceneSky)
		{
			CloudSea->SetLight(SceneSky->ToSun, SceneSky->CloudLight, SceneSky->CloudShade, SceneSky->Horizon);
			continue;
		}
		CloudSea->MatchSun(-Rotation.Vector(), FMath::Lerp(Color, MoonColor, Night) * CloudIntensity);
	}
}

void ARootWeatherSky::UpdateFog(const URootWeatherData* Weather, float Night)
{
	if (!Fog)
	{
		return;
	}

	if (SceneSky)
	{
		UExponentialHeightFogComponent* Haze = Fog->GetComponent();
		Haze->SetFogDensity(RootHazeScale / SceneSky->HazeDistance);
		Haze->SetFogHeightFalloff(RootHazeFalloff);
		Haze->SetStartDistance(SceneSky->HazeStart * 100.0f);
		Haze->SetFogCutoffDistance(RootHazeCutoff);
		Haze->SetFogInscatteringColor(SceneSky->Horizon * RootHazeStrength);
		Haze->SetDirectionalInscatteringColor(SceneSky->Halo * 0.35f);
		Haze->SetDirectionalInscatteringExponent(RootHazeSunExponent);
		return;
	}

	// 던전의 농도는 EnterDungeon에서 정함. 집 안에는 바깥 안개가 들어오지 않음
	// 타이틀과 엔딩은 거신을 멀리서 보므로, 안개 낀 날에도 맑은 날의 농도로 둠
	const bool bFoggy = Weather && !bInDungeon && !bIndoors && !bShownScene;
	UExponentialHeightFogComponent* FogComponent = Fog->GetComponent();
	FogComponent->SetFogInscatteringColor(
		bFoggy ? ClearFogColor + Weather->FogColor * FMath::Lerp(1.0f, RootNightFogScale, Night) : ClearFogColor);
	if (!bInDungeon)
	{
		const float Density = bFoggy ? Weather->FogDensity : ClearFogDensity;
		FogComponent->SetFogDensity(Density > ClearFogDensity ? FMath::Lerp(ClearFogDensity, Density, PhotoFogScale) : Density);
	}
}

void ARootWeatherSky::EnterDungeon(float FloorHeight)
{
	bInDungeon = true;
	UpdateSky();
	SetSkyLitFog(false);
	SetOutdoorLightsVisible(false);
	if (Fog)
	{
		// 안개 액터의 높이와 관계없이 던전 바닥에서 정한 농도가 되게 함
		const float HeightAboveFog = FloorHeight - Fog->GetActorLocation().Z;
		const float FloorScale = FMath::Pow(2.0f, DungeonFogFalloff * HeightAboveFog / 1000.0f);

		UExponentialHeightFogComponent* FogComponent = Fog->GetComponent();
		FogComponent->SetFogDensity(DungeonFogDensity * FloorScale);
		FogComponent->SetFogHeightFalloff(DungeonFogFalloff);
		FogComponent->SetVolumetricFogDistance(RootDungeonFogDistance);
		FogComponent->SetVolumetricFog(true);
	}
}

void ARootWeatherSky::LeaveDungeon()
{
	bInDungeon = false;
	UpdateSky();
	SetSkyLitFog(true);
	SetOutdoorLightsVisible(true);
	if (Fog)
	{
		UExponentialHeightFogComponent* FogComponent = Fog->GetComponent();
		FogComponent->SetVolumetricFog(false);
		FogComponent->SetFogHeightFalloff(ClearFogFalloff);
	}
}

void ARootWeatherSky::SetOutdoorLightsVisible(bool bVisible)
{
	// 던전에서는 해가 보이지 않아도 매 프레임 그림자를 그리고, 하늘빛은 벽을 뚫고 들어와 젖은 바닥에 바깥 하늘이 비침
	if (Sun)
	{
		Sun->GetLightComponent()->SetVisibility(bVisible);
	}
	if (SkyLight)
	{
		SkyLight->GetLightComponent()->SetVisibility(bVisible);
	}
}

void ARootWeatherSky::SetSkyLitFog(bool bSkyLit)
{
	const float Intensity = bSkyLit ? 1.0f : 0.0f;
	if (Sun)
	{
		Sun->GetLightComponent()->SetVolumetricScatteringIntensity(Intensity);
	}
	if (SkyLight)
	{
		SkyLight->GetLightComponent()->SetVolumetricScatteringIntensity(Intensity);
	}
}

int32 ARootWeatherSky::GetSkyMinute() const
{
	if (bPhotoSky)
	{
		return PhotoMinute;
	}
	const ARootGameState* RootGameState = GetWorld()->GetGameState<ARootGameState>();
	return RootGameState ? FMath::FloorToInt32(RootGameState->GetMinuteOfDay()) : INDEX_NONE;
}

URootWeatherData* ARootWeatherSky::GetSkyWeather() const
{
	if (bPhotoSky)
	{
		return PhotoWeather;
	}
	const ARootGameState* RootGameState = GetWorld()->GetGameState<ARootGameState>();
	return RootGameState ? RootGameState->GetCurrentWeather() : nullptr;
}

void ARootWeatherSky::UpdateTint()
{
	const URootWeatherData* Weather = GetSkyWeather();
	PostProcess->Settings.bOverride_SceneColorTint = true;
	PostProcess->Settings.SceneColorTint = Weather ? Weather->ScreenTint : FLinearColor::White;
}

bool ARootWeatherSky::IsPhotoLit() const
{
	const ARootGameState* RootGameState = GetWorld()->GetGameState<ARootGameState>();
	if (!bPhotoSky || !PhotoWeather || PhotoWeather->SunIntensityScale >= RootPhotoNightLight || !RootGameState)
	{
		return false;
	}
	const float Sunrise = RootGameState->GetSunriseMinute();
	return GetHeightInSky((PhotoMinute - Sunrise) / (RootGameState->GetSunsetMinute() - Sunrise), NoonSunHeight) < RootPhotoDuskHeight;
}

void ARootWeatherSky::ShowPhotoSky(int32 Minute, URootWeatherData* Weather)
{
	ARootGameState* RootGameState = GetWorld()->GetGameState<ARootGameState>();
	if (!RootGameState)
	{
		return;
	}

	const bool bWasNight = RootGameState->IsNightAt(GetSkyMinute());
	bPhotoSky = true;
	PhotoMinute = Minute;
	PhotoWeather = Weather;
	UpdateSky();
	UpdateTint();

	const bool bNight = RootGameState->IsNightAt(Minute);
	SetPhotoEffect(Weather, bNight);
	if (bNight != bWasNight)
	{
		RootGameState->OnNightChanged.Broadcast(bNight);
	}
}

void ARootWeatherSky::HidePhotoSky()
{
	ARootGameState* RootGameState = GetWorld()->GetGameState<ARootGameState>();
	if (!bPhotoSky || !RootGameState)
	{
		return;
	}

	const bool bWasNight = RootGameState->IsNightAt(PhotoMinute);
	SetPhotoEffect(RootGameState->GetCurrentWeather(), RootGameState->IsNight());
	if (ARootWeatherEffect* Effect = Cast<ARootWeatherEffect>(EffectActor))
	{
		Effect->LeavePhoto();
	}
	bPhotoSky = false;
	PhotoWeather = nullptr;
	PhotoCenter.Reset();
	PhotoFogScale = 1.0f;
	UpdateSky();
	UpdateTint();
	if (RootGameState->IsNight() != bWasNight)
	{
		RootGameState->OnNightChanged.Broadcast(RootGameState->IsNight());
	}
}

void ARootWeatherSky::ShowSceneSky(const FRootSceneSky& NewSky)
{
	if (!SceneSky)
	{
		// 비와 눈이 장면에 내리지 않도록 맑은 낮으로 둠
		ShowPhotoSky(RootSceneMinute, nullptr);
		SetSceneDome(true);
	}
	SceneSky = NewSky;
	UpdateSceneDome();
	Stars->SetWorldLocation(NewSky.Center);
	if (SkyLight)
	{
		SkyLight->GetLightComponent()->SetIntensity(ClearSkyLightIntensity * NewSky.SkyLight);
	}
	UpdateSky();
}

void ARootWeatherSky::HideSceneSky()
{
	if (SceneSky)
	{
		SceneSky.Reset();
		SetSceneDome(false);
		Stars->SetRelativeLocation(FVector::ZeroVector);
		if (SkyLight)
		{
			SkyLight->GetLightComponent()->SetIntensity(ClearSkyLightIntensity);
		}
		HidePhotoSky();
	}
}

void ARootWeatherSky::SetSceneDome(bool bShow)
{
	if (SkyDome)
	{
		if (bShow && !SceneDomeMaterial)
		{
			SceneDomeMaterial = UMaterialInstanceDynamic::Create(SceneDomeBase, this);
		}
		SkyDome->SetMobility(EComponentMobility::Movable);
		SkyDome->SetMaterial(0, bShow ? SceneDomeMaterial.Get() : ClearDomeMaterial.Get());
		SkyDome->SetWorldScale3D(SkyDome->GetComponentScale() * (bShow ? RootSceneDomeScale : 1.0 / RootSceneDomeScale));
	}
	for (ASkyAtmosphere* Atmosphere : TActorRange<ASkyAtmosphere>(GetWorld()))
	{
		Atmosphere->GetComponent()->SetVisibility(!bShow);
	}
	for (AVolumetricCloud* Cloud : TActorRange<AVolumetricCloud>(GetWorld()))
	{
		Cloud->GetRootComponent()->SetVisibility(!bShow);
	}
	if (Sun)
	{
		CastChecked<UDirectionalLightComponent>(Sun->GetLightComponent())->SetAtmosphereSunLight(!bShow);
	}

	// 컷이 바뀌는 프레임에 물체를 비추는 하늘빛도 바로 바뀌게 함
	if (IConsoleVariable* TimeSlice = IConsoleManager::Get().FindConsoleVariable(TEXT("r.SkyLight.RealTimeReflectionCapture.TimeSlice")))
	{
		TimeSlice->SetWithCurrentPriority(bShow ? 0 : 1);
	}

	if (Fog && !bShow)
	{
		UExponentialHeightFogComponent* FogComponent = Fog->GetComponent();
		FogComponent->SetFogDensity(ClearFogDensity);
		FogComponent->SetFogHeightFalloff(ClearFogFalloff);
		FogComponent->SetStartDistance(ClearFogStart);
		FogComponent->SetFogCutoffDistance(ClearFogCutoff);
		FogComponent->SetDirectionalInscatteringColor(ClearFogSunColor);
		FogComponent->SetDirectionalInscatteringExponent(ClearFogSunExponent);
	}
}

void ARootWeatherSky::UpdateSceneDome()
{
	if (SceneDomeMaterial)
	{
		SceneDomeMaterial->SetVectorParameterValue(TEXT("ToSun"), FLinearColor(SceneSky->ToSun));
		SceneDomeMaterial->SetVectorParameterValue(TEXT("Zenith"), SceneSky->Zenith);
		SceneDomeMaterial->SetVectorParameterValue(TEXT("Horizon"), SceneSky->Horizon);
		SceneDomeMaterial->SetVectorParameterValue(TEXT("Halo"), SceneSky->Halo);
		SceneDomeMaterial->SetVectorParameterValue(TEXT("Disc"), SceneSky->Disc);
		SceneDomeMaterial->SetVectorParameterValue(TEXT("Ground"), SceneSky->Ground);
		SceneDomeMaterial->SetScalarParameterValue(TEXT("Power"), SceneSky->HorizonPower);
	}
}

void ARootWeatherSky::SetPhotoDistance(double Distance)
{
	const float NewScale = static_cast<float>(FMath::Min(1.0, RootPhotoFogDistance / FMath::Max(Distance, 1.0)));
	if (bPhotoSky && !FMath::IsNearlyEqual(NewScale, PhotoFogScale, 0.002f))
	{
		PhotoFogScale = NewScale;
		UpdateSky();
	}
}

void ARootWeatherSky::SetPhotoArea(const TOptional<FVector>& Center)
{
	if (bPhotoSky)
	{
		PhotoCenter = Center;
		if (PhotoCenter)
		{
			PhotoCenter->Z += RootPhotoSpreadHeight;
		}
		SetPhotoEffect(PhotoWeather, GetWorld()->GetGameState<ARootGameState>()->IsNightAt(PhotoMinute));
	}
}

void ARootWeatherSky::SetPhotoEffect(URootWeatherData* Weather, bool bNight)
{
	const bool bReal = Weather == GetWorld()->GetGameState<ARootGameState>()->GetCurrentWeather();
	const TSubclassOf<AActor> EffectClass = Weather ? Weather->EffectActorClass : TSubclassOf<AActor>();

	// 유성우의 효과는 사라질 때 농장의 운석도 치우므로 없애지 않고 숨기기만 함
	if (EffectActor)
	{
		EffectActor->SetActorHiddenInGame(!bReal);
	}
	if (ARootWeatherEffect* RealEffect = Cast<ARootWeatherEffect>(EffectActor); RealEffect && !bReal)
	{
		// 숨은 뇌우가 천둥소리를 내지 않게 함
		RealEffect->LeavePhoto();
	}
	if (PhotoEffectActor && (bReal || PhotoEffectActor->GetClass() != EffectClass))
	{
		PhotoEffectActor->Destroy();
		PhotoEffectActor = nullptr;
	}
	if (!bReal && !PhotoEffectActor && EffectClass)
	{
		PhotoEffectActor = GetWorld()->SpawnActor<AActor>(EffectClass, GetActorTransform());
	}
	if (ARootWeatherEffect* Effect = Cast<ARootWeatherEffect>(bReal ? EffectActor : PhotoEffectActor))
	{
		Effect->EnterPhoto(bNight);
		Effect->SetPhotoArea(PhotoCenter, PhotoCenter ? RootPhotoSpread : 1.0);
	}
}

void ARootWeatherSky::HandleWeatherChanged(URootWeatherData* NewWeather)
{
	UpdateSky();
	UpdateTint();

	if (EffectActor)
	{
		EffectActor->Destroy();
		EffectActor = nullptr;
	}

	if (NewWeather && NewWeather->EffectActorClass)
	{
		EffectActor = GetWorld()->SpawnActor<AActor>(NewWeather->EffectActorClass, GetActorTransform());
	}
}
