#include "Weather/RootWeatherSky.h"

#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/LightComponent.h"
#include "Components/PostProcessComponent.h"
#include "Components/SkyLightComponent.h"
#include "Core/RootGameState.h"
#include "Engine/DirectionalLight.h"
#include "Engine/ExponentialHeightFog.h"
#include "Engine/SkyLight.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Math/RandomStream.h"
#include "Player/RootPlayerController.h"
#include "UObject/ConstructorHelpers.h"
#include "Weather/RootCloudSea.h"
#include "Weather/RootWeatherData.h"

DEFINE_LOG_CATEGORY_STATIC(LogRootWeather, Log, All);

namespace
{
	// 던전 안개가 빛을 받아 보이는 거리(cm). 던전의 길이보다 조금 김
	constexpr float RootDungeonFogDistance = 7000.0f;

	// 한밤에 안개 색에 곱하는 값
	constexpr float RootNightFogScale = 0.06f;

	// 해가 지평선에서 이만큼(도) 내려가면 빛이 모두 사라지고 달로 바뀜
	constexpr float RootTwilightDepth = 9.0f;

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
	}
	else
	{
		UE_LOG(LogRootWeather, Warning, TEXT("No ExponentialHeightFog in the level. Weather will not change the fog."));
	}

	if (TActorIterator<ASkyLight> SkyLightIterator(GetWorld()); SkyLightIterator)
	{
		SkyLight = *SkyLightIterator;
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
	const ARootGameState* RootGameState = GetWorld()->GetGameState<ARootGameState>();
	const int32 Minute = RootGameState ? FMath::FloorToInt32(RootGameState->GetMinuteOfDay()) : INDEX_NONE;
	if (Minute != ShownMinute || IsShowingScene() != bShownScene)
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

	ShownMinute = FMath::FloorToInt32(RootGameState->GetMinuteOfDay());
	bShownScene = IsShowingScene();

	const float Sunrise = RootGameState->GetSunriseMinute();
	const float Sunset = RootGameState->GetSunsetMinute();
	const float SunHeight = GetHeightInSky((ShownMinute - Sunrise) / (Sunset - Sunrise), NoonSunHeight);

	// 낮에는 0, 해가 완전히 진 뒤에는 1
	const float Night = bShownScene ? 0.0f : 1.0f - FMath::SmoothStep(-RootTwilightDepth, 4.0f, SunHeight);
	const URootWeatherData* Weather = RootGameState->GetCurrentWeather();
	UpdateSun(Weather, Night);
	UpdateFog(Weather, Night);

	// 구름이 짙은 날에는 별이 보이지 않음
	const float StarOpacity = Weather && !Weather->bShowsStars ? 0.0f : FMath::SmoothStep(0.6f, 1.0f, Night);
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

	if (!bShownScene)
	{
		float Progress = (ShownMinute - Sunrise) / DayLength;
		float Height = GetHeightInSky(Progress, NoonSunHeight);
		if (Height > -RootTwilightDepth)
		{
			Color = SunColor * FMath::Lerp(HorizonSunColor, FLinearColor::White, FMath::SmoothStep(0.0f, 25.0f, Height));
			Brightness = FMath::SmoothStep(-RootTwilightDepth, -2.0f, Height);
		}
		else
		{
			// 해가 없는 동안 같은 조명을 달로 씀. 자정을 넘겨도 진행도가 이어지게 함
			const float SinceSunset = FMath::Fmod(ShownMinute - Sunset + ARootGameState::MinutesPerDay, ARootGameState::MinutesPerDay);
			Progress = SinceSunset / (ARootGameState::MinutesPerDay - DayLength);
			Height = GetHeightInSky(Progress, MidnightMoonHeight);
			Color = MoonColor;
			Brightness = MoonBrightness * FMath::SmoothStep(3.0f, 14.0f, Height);
		}
		Rotation = FRotator(-Height, ClearSunRotation.Yaw + (Progress - 0.5f) * SkyTurnAngle, 0.0f);
	}

	const float Intensity = ClearSunIntensity * Brightness * (Weather ? Weather->SunIntensityScale : 1.0f);
	Sun->SetActorRotation(Rotation);
	ULightComponent* SunComponent = Sun->GetLightComponent();
	SunComponent->SetIntensity(Intensity);
	SunComponent->SetLightColor(Color);

	// 농장과 광장이 저마다의 구름 바다를 가지므로 지금 불러온 것을 모두 맞춤. 해와 달이 바뀌는 순간에도 구름이 새까매지지 않게 함
	const float CloudIntensity = FMath::Max(Intensity * (1.0f - Night), ClearSunIntensity * MoonBrightness);
	for (ARootCloudSea* CloudSea : TActorRange<ARootCloudSea>(GetWorld()))
	{
		CloudSea->MatchSun(-Rotation.Vector(), FMath::Lerp(Color, MoonColor, Night) * CloudIntensity);
	}
}

void ARootWeatherSky::UpdateFog(const URootWeatherData* Weather, float Night)
{
	if (!Fog)
	{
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
		FogComponent->SetFogDensity(bFoggy ? Weather->FogDensity : ClearFogDensity);
	}
}

void ARootWeatherSky::EnterDungeon(float FloorHeight)
{
	bInDungeon = true;
	UpdateSky();
	SetSkyLitFog(false);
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
	if (Fog)
	{
		UExponentialHeightFogComponent* FogComponent = Fog->GetComponent();
		FogComponent->SetVolumetricFog(false);
		FogComponent->SetFogHeightFalloff(ClearFogFalloff);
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

void ARootWeatherSky::HandleWeatherChanged(URootWeatherData* NewWeather)
{
	UpdateSky();

	PostProcess->Settings.bOverride_SceneColorTint = true;
	PostProcess->Settings.SceneColorTint = NewWeather ? NewWeather->ScreenTint : FLinearColor::White;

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
