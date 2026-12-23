#pragma once

#include "CoreMinimal.h"
#include "Weather/RootWeatherEffect.h"
#include "RootStormEffect.generated.h"

class UDirectionalLightComponent;
class UMaterialInterface;
class USoundBase;
class UStaticMeshComponent;
class URootWeatherParticleComponent;

// 뇌우 동안 비를 내리고 불규칙하게 번개를 내리침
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

	// 먼 하늘에 잠깐 보이는 번개 줄기
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Storm")
	TObjectPtr<UStaticMeshComponent> Bolt;

	// 빗방울이 바닥에 부딪혀 튀는 물. Count만큼 플레이어 주변에서 되풀이됨
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Storm")
	TObjectPtr<URootWeatherParticleComponent> Splashes;

	UPROPERTY(EditDefaultsOnly, Category = "Storm", meta = (ClampMin = "0", Units = "cm"))
	float SplashAreaRadius = 1000.0f;

	UPROPERTY(EditDefaultsOnly, Category = "Storm", meta = (ClampMin = "0.05", Units = "s"))
	float SplashDuration = 0.3f;

	UPROPERTY(EditDefaultsOnly, Category = "Storm", meta = (ClampMin = "0.5", Units = "s"))
	float MinLightningInterval = 5.0f;

	UPROPERTY(EditDefaultsOnly, Category = "Storm", meta = (ClampMin = "0.5", Units = "s"))
	float MaxLightningInterval = 14.0f;

	UPROPERTY(EditDefaultsOnly, Category = "Storm", meta = (ClampMin = "0.05", Units = "s"))
	float FlashDuration = 0.35f;

	UPROPERTY(EditDefaultsOnly, Category = "Storm", meta = (ClampMin = "0"))
	float FlashIntensity = 3.0f;

	UPROPERTY(EditDefaultsOnly, Category = "Storm")
	TObjectPtr<USoundBase> ThunderSound;

private:
	void ScheduleLightning();
	void StartFlash();
	void UpdateFlash(float DeltaTime);
	void UpdateSplashes(float DeltaTime);

	// 플레이어 주변의 바닥을 골라 물이 튈 자리를 정함. 바닥이 없으면 크기를 0으로 둠
	void RestartSplash(int32 Index);

	UPROPERTY()
	TObjectPtr<UMaterialInterface> BoltMaterial;

	TArray<FTransform> SplashTransforms;
	TArray<float> SplashTimes;
	TArray<float> SplashSizes;

	float TimeUntilLightning = 0.0f;
	float FlashTimeLeft = 0.0f;
};
