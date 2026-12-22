#include "Weather/RootWeatherSky.h"

#include "Components/ExponentialHeightFogComponent.h"
#include "Components/LightComponent.h"
#include "Components/PostProcessComponent.h"
#include "Core/RootGameState.h"
#include "Engine/DirectionalLight.h"
#include "Engine/ExponentialHeightFog.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Weather/RootWeatherData.h"

DEFINE_LOG_CATEGORY_STATIC(LogRootWeather, Log, All);

ARootWeatherSky::ARootWeatherSky()
{
	PrimaryActorTick.bCanEverTick = false;

	PostProcess = CreateDefaultSubobject<UPostProcessComponent>(TEXT("PostProcess"));
	SetRootComponent(PostProcess);
	PostProcess->bUnbound = true;
}

void ARootWeatherSky::BeginPlay()
{
	Super::BeginPlay();

	FindSkyActors();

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
	}
	else
	{
		UE_LOG(LogRootWeather, Warning, TEXT("No DirectionalLight in the level. Weather will not change the sun."));
	}

	if (TActorIterator<AExponentialHeightFog> FogIterator(GetWorld()); FogIterator)
	{
		Fog = *FogIterator;
		ClearFogDensity = Fog->GetComponent()->FogDensity;
	}
	else
	{
		UE_LOG(LogRootWeather, Warning, TEXT("No ExponentialHeightFog in the level. Weather will not change the fog."));
	}
}

void ARootWeatherSky::HandleWeatherChanged(URootWeatherData* NewWeather)
{
	if (Sun)
	{
		ULightComponent* SunComponent = Sun->GetLightComponent();
		SunComponent->SetIntensity(NewWeather ? ClearSunIntensity * NewWeather->SunIntensityScale : ClearSunIntensity);
		SunComponent->SetLightColor(NewWeather ? NewWeather->SunColor : ClearSunColor);
	}

	if (Fog)
	{
		Fog->GetComponent()->SetFogDensity(NewWeather ? NewWeather->FogDensity : ClearFogDensity);
	}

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
