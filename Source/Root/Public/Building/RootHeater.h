#pragma once

#include "CoreMinimal.h"
#include "Building/RootBuilding.h"
#include "TimerManager.h"
#include "RootHeater.generated.h"

class UPointLightComponent;

// 전력이 있는 동안 주변의 펫이 얼지 않게 하는 난방기
UCLASS()
class ROOT_API ARootHeater : public ARootBuilding
{
	GENERATED_BODY()

public:
	ARootHeater();

	bool IsWarming(const AActor& Target) const;

protected:
	virtual void BeginPlay() override;

	// 전력이 있는 동안 켜지는 불빛
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Heater")
	TObjectPtr<UPointLightComponent> HeatLight;

	UPROPERTY(EditDefaultsOnly, Category = "Heater", meta = (ClampMin = "0", Units = "cm"))
	float WarmRadius = 700.0f;

private:
	void UpdateLight();

	FTimerHandle LightTimerHandle;
};
