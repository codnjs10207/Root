#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "TimerManager.h"
#include "RootWeatherHazard.generated.h"

class UBoxComponent;
class URootWeatherData;
class UStaticMeshComponent;

// 바깥 날씨에 따라 차오르는 던전의 위험 구역 (예: 태양풍의 열기, 뇌우의 고인 물)
UCLASS()
class ROOT_API ARootWeatherHazard : public AActor
{
	GENERATED_BODY()

public:
	ARootWeatherHazard();

protected:
	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void BeginPlay() override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Hazard")
	TObjectPtr<USceneComponent> SceneRoot;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Hazard")
	TObjectPtr<UBoxComponent> DamageArea;

	// 위험 구역의 윗면을 보여 주는 판
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Hazard")
	TObjectPtr<UStaticMeshComponent> Surface;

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

	FTimerHandle DamageTimerHandle;
};
