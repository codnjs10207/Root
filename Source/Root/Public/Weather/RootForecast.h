#pragma once

#include "CoreMinimal.h"
#include "RootForecast.generated.h"

class URootWeatherData;

// 거신이 하루 동안 걸어갈 거리와 방향, 그곳의 날씨
USTRUCT()
struct FRootForecast
{
	GENERATED_BODY()

	// 맑은 날이면 nullptr
	UPROPERTY()
	TObjectPtr<URootWeatherData> Weather;

	// 단위는 km. 0이면 아직 정해지지 않았거나 한곳에 머무는 날
	UPROPERTY()
	float Distance = 0.0f;

	// 북쪽이 0이고 시계 방향으로 커지는 각도
	UPROPERTY()
	float Heading = 0.0f;

	bool IsSet() const { return Distance > 0.0f; }
};
