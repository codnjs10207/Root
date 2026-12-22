#pragma once

#include "CoreMinimal.h"
#include "Weather/RootWeatherEffect.h"
#include "RootStormEffect.generated.h"

class UDirectionalLightComponent;
class USoundBase;

// 뇌우 동안 비를 내리고 불규칙하게 번개를 번쩍임
UCLASS()
class ROOT_API ARootStormEffect : public ARootWeatherEffect
{
	GENERATED_BODY()

public:
	ARootStormEffect();

	virtual void Tick(float DeltaTime) override;

protected:
	virtual void BeginPlay() override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Storm")
	TObjectPtr<UDirectionalLightComponent> LightningLight;

	UPROPERTY(EditDefaultsOnly, Category = "Storm", meta = (ClampMin = "0.5", Units = "s"))
	float MinLightningInterval = 5.0f;

	UPROPERTY(EditDefaultsOnly, Category = "Storm", meta = (ClampMin = "0.5", Units = "s"))
	float MaxLightningInterval = 14.0f;

	UPROPERTY(EditDefaultsOnly, Category = "Storm", meta = (ClampMin = "0.05", Units = "s"))
	float FlashDuration = 0.35f;

	UPROPERTY(EditDefaultsOnly, Category = "Storm", meta = (ClampMin = "0"))
	float FlashIntensity = 15.0f;

	UPROPERTY(EditDefaultsOnly, Category = "Storm")
	TObjectPtr<USoundBase> ThunderSound;

private:
	void ScheduleLightning();
	void StartFlash();

	float TimeUntilLightning = 0.0f;
	float FlashTimeLeft = 0.0f;
};
