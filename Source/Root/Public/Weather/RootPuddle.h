#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "RootPuddle.generated.h"

class URootWeatherData;
class UMaterialInterface;
class USphereComponent;
class UStaticMeshComponent;
class UTexture;

// 정해진 날씨에만 고이는 웅덩이. 밟고 있는 동안 플레이어가 느려짐
UCLASS()
class ROOT_API ARootPuddle : public AActor
{
	GENERATED_BODY()

public:
	ARootPuddle();

	virtual void NotifyActorBeginOverlap(AActor* OtherActor) override;
	virtual void NotifyActorEndOverlap(AActor* OtherActor) override;

protected:
	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void BeginPlay() override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Puddle")
	TObjectPtr<USceneComponent> SceneRoot;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Puddle")
	TObjectPtr<USphereComponent> SlowArea;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Puddle")
	TObjectPtr<UStaticMeshComponent> Surface;

	// 이 날씨인 날에만 나타남
	UPROPERTY(EditAnywhere, Category = "Puddle")
	TObjectPtr<URootWeatherData> ActiveWeather;

	UPROPERTY(EditAnywhere, Category = "Puddle", meta = (ClampMin = "10", Units = "cm"))
	float Radius = 200.0f;

	UPROPERTY(EditAnywhere, Category = "Puddle", meta = (ClampMin = "0.1", ClampMax = "1"))
	float SpeedScale = 0.6f;

private:
	UFUNCTION()
	void HandleWeatherChanged(URootWeatherData* NewWeather);

	UPROPERTY()
	TObjectPtr<UMaterialInterface> SurfaceMaterial;

	UPROPERTY()
	TObjectPtr<UTexture> WaterTexture;
};
