#include "Building/RootGreenhouse.h"

#include "Components/StaticMeshComponent.h"
#include "Core/RootGameState.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Farming/RootFarmTile.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	// SM_Greenhouse에서 유리가 쓰는 머티리얼 칸
	constexpr int32 RootGlassSlot = 1;
}

ARootGreenhouse::ARootGreenhouse()
{
	SetBuildingArt(TEXT("SM_Greenhouse"), TEXT("M_Facility2"));

	static ConstructorHelpers::FObjectFinder<UMaterialInterface> MaterialFinder(
		TEXT("/Game/Root/Art/Weather/M_WeatherParticle.M_WeatherParticle"));
	GlassMaterial = MaterialFinder.Object;
	Mesh->SetMaterial(RootGlassSlot, GlassMaterial);
}

void ARootGreenhouse::BeginPlay()
{
	Super::BeginPlay();

	if (UMaterialInstanceDynamic* Glass = Mesh->CreateDynamicMaterialInstance(RootGlassSlot, GlassMaterial))
	{
		Glass->SetVectorParameterValue(TEXT("Color"), GlassColor);
		Glass->SetScalarParameterValue(TEXT("Glow"), 0.6f);
		Glass->SetScalarParameterValue(TEXT("Opacity"), GlassOpacity);
	}

	if (ARootGameState* RootGameState = GetWorld()->GetGameState<ARootGameState>())
	{
		RootGameState->OnWeatherChanged.AddDynamic(this, &ARootGreenhouse::HandleWeatherChanged);
		HandleWeatherChanged(RootGameState->GetCurrentWeather());
	}
}

void ARootGreenhouse::HandleWeatherChanged(URootWeatherData* NewWeather)
{
	// 타일의 보호는 날짜가 바뀔 때 풀리므로 매일 아침 다시 걸어 줌
	for (ARootFarmTile* Tile : TActorRange<ARootFarmTile>(GetWorld()))
	{
		if (GetHorizontalDistanceTo(Tile) <= ProtectRadius)
		{
			Tile->ProtectToday();
		}
	}
}
