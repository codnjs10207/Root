#pragma once

#include "CoreMinimal.h"
#include "Weather/RootWeatherEffect.h"
#include "RootHeatEffect.generated.h"

// 태양풍에 실려 떠오르는 붉은 불티
UCLASS()
class ROOT_API ARootHeatEffect : public ARootWeatherEffect
{
	GENERATED_BODY()

public:
	ARootHeatEffect();
};
