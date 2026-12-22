#include "Building/RootGreenhouse.h"

#include "Components/StaticMeshComponent.h"
#include "Core/RootGameState.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Farming/RootFarmTile.h"

ARootGreenhouse::ARootGreenhouse()
{
	// 온실 메시를 정하기 전까지 높이 200cm 기둥으로 표시
	Mesh->SetRelativeScale3D(FVector(0.3f, 0.3f, 2.0f));
	Mesh->SetRelativeLocation(FVector(0.0f, 0.0f, 100.0f));
}

void ARootGreenhouse::BeginPlay()
{
	Super::BeginPlay();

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
