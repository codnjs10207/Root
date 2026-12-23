#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "TimerManager.h"
#include "RootWeatherHazard.generated.h"

class UBoxComponent;
class UMaterialInterface;
class UPointLightComponent;
class URootWeatherParticleComponent;
class URootWeatherData;
class UStaticMeshComponent;
class UTexture;

// 바깥 날씨가 태양풍인 날 던전 바닥이 달궈지는 위험 구역
UCLASS()
class ROOT_API ARootWeatherHazard : public AActor
{
	GENERATED_BODY()

public:
	ARootWeatherHazard();

	virtual void Tick(float DeltaTime) override;

protected:
	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void BeginPlay() override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Hazard")
	TObjectPtr<USceneComponent> SceneRoot;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Hazard")
	TObjectPtr<UBoxComponent> DamageArea;

	// 붉게 갈라진 바닥
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Hazard")
	TObjectPtr<UStaticMeshComponent> Surface;

	// 바닥에서 피어오르는 불티
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Hazard")
	TObjectPtr<URootWeatherParticleComponent> Embers;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Hazard")
	TObjectPtr<UPointLightComponent> HeatLight;

	// 이 날씨인 날에만 나타남
	UPROPERTY(EditAnywhere, Category = "Hazard")
	TObjectPtr<URootWeatherData> ActiveWeather;

	// 액터 위치를 바닥 중앙으로 하는 가로, 세로, 높이
	UPROPERTY(EditAnywhere, Category = "Hazard")
	FVector Size = FVector(600.0f, 600.0f, 50.0f);

	UPROPERTY(EditAnywhere, Category = "Hazard", meta = (ClampMin = "0"))
	float DamagePerSecond = 5.0f;

private:
	void DamagePlayers();

	UFUNCTION()
	void HandleWeatherChanged(URootWeatherData* NewWeather);

	UPROPERTY()
	TObjectPtr<UMaterialInterface> SurfaceMaterial;

	UPROPERTY()
	TObjectPtr<UTexture> HeatTexture;

	FTimerHandle DamageTimerHandle;
};
