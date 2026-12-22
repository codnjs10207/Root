#pragma once

#include "CoreMinimal.h"
#include "Building/RootBuilding.h"
#include "RootHeater.generated.h"

// 전력이 있는 동안 주변의 펫이 얼지 않게 하는 난방기
UCLASS()
class ROOT_API ARootHeater : public ARootBuilding
{
	GENERATED_BODY()

public:
	ARootHeater();

	bool IsWarming(const AActor& Target) const;

protected:
	UPROPERTY(EditDefaultsOnly, Category = "Heater", meta = (ClampMin = "0", Units = "cm"))
	float WarmRadius = 700.0f;
};
