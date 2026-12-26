#pragma once

#include "CoreMinimal.h"
#include "Weather/RootWeatherEffect.h"
#include "RootGaleEffect.generated.h"

// 강풍에 휩쓸려 날아가는 구리 나뭇잎과 바람 줄기. 돌풍이 셀 때 더 빨라짐
UCLASS()
class ROOT_API ARootGaleEffect : public ARootWeatherEffect
{
	GENERATED_BODY()

public:
	ARootGaleEffect();

	virtual void Tick(float DeltaTime) override;
};
