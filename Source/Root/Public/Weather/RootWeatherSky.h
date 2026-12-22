#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "RootWeatherSky.generated.h"

class AExponentialHeightFog;
class ALight;
class UPostProcessComponent;
class URootWeatherData;

// 맵에 하나 놓으면 날씨에 맞춰 햇빛, 안개, 화면 색을 바꿈
UCLASS()
class ROOT_API ARootWeatherSky : public AActor
{
	GENERATED_BODY()

public:
	ARootWeatherSky();

protected:
	virtual void BeginPlay() override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Weather")
	TObjectPtr<UPostProcessComponent> PostProcess;

private:
	void FindSkyActors();

	UFUNCTION()
	void HandleWeatherChanged(URootWeatherData* NewWeather);

	UPROPERTY(Transient)
	TObjectPtr<ALight> Sun;

	UPROPERTY(Transient)
	TObjectPtr<AExponentialHeightFog> Fog;

	UPROPERTY(Transient)
	TObjectPtr<AActor> EffectActor;

	// 맵에 설정된 맑은 날의 값
	float ClearSunIntensity = 0.0f;
	FLinearColor ClearSunColor = FLinearColor::White;
	float ClearFogDensity = 0.0f;
};
