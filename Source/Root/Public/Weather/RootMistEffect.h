#pragma once

#include "CoreMinimal.h"
#include "Weather/RootWeatherEffect.h"
#include "RootMistEffect.generated.h"

// 짙은 안개 속을 떠다니는 희미한 빛과 낮게 흐르는 안개 줄기
UCLASS()
class ROOT_API ARootMistEffect : public ARootWeatherEffect
{
	GENERATED_BODY()

public:
	ARootMistEffect();
};
