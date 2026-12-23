#pragma once

#include "CoreMinimal.h"
#include "Weather/RootWeatherEffect.h"
#include "RootHeatEffect.generated.h"

// 태양풍에 실려 날아가는 붉은 불티와 열풍
UCLASS()
class ROOT_API ARootHeatEffect : public ARootWeatherEffect
{
	GENERATED_BODY()

public:
	ARootHeatEffect();
};
