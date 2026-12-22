#pragma once

#include "CoreMinimal.h"
#include "Weather/RootWeatherEffect.h"
#include "RootSnowEffect.generated.h"

// 한파에 흩날리는 푸른 전자기 눈꽃
UCLASS()
class ROOT_API ARootSnowEffect : public ARootWeatherEffect
{
	GENERATED_BODY()

public:
	ARootSnowEffect();
};
