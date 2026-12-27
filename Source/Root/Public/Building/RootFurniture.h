#pragma once

#include "CoreMinimal.h"
#include "Building/RootBuilding.h"
#include "RootFurniture.generated.h"

class ARootSeat;
class UMaterialInstanceDynamic;
class UPointLightComponent;
class URootWeatherData;

// 상점에서 산 가구와 농장 장식. 모습, 불빛, 시간과 날씨에 따른 변화는 RootBuildableData에서 정함
UCLASS()
class ROOT_API ARootFurniture : public ARootBuilding
{
	GENERATED_BODY()

public:
	ARootFurniture();

	virtual void Tick(float DeltaSeconds) override;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Furniture")
	TObjectPtr<UPointLightComponent> Light;

	// 풍차의 날개처럼 도는 부분. SpinMesh가 없는 가구에서는 숨어 있음
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Furniture")
	TObjectPtr<UStaticMeshComponent> Spinner;

private:
	void SetupLight(const URootBuildableData& Furniture);
	void SetupSeat(const URootBuildableData& Furniture);
	void SetupReaction(const URootBuildableData& Furniture);
	void CollectReactiveMaterials(bool bWindow);
	void ApplyReaction();
	void HandleLanguageChanged();

	UFUNCTION()
	void HandleNightChanged(bool bNewNight);

	UFUNCTION()
	void HandleWeatherChanged(URootWeatherData* NewWeather);

	// 밤에 빛나거나 김이 서리는 칸의 머티리얼. 나무나 천처럼 변하지 않는 칸은 넣지 않음
	UPROPERTY(Transient)
	TArray<TObjectPtr<UMaterialInstanceDynamic>> ReactiveMaterials;

	UPROPERTY(Transient)
	TObjectPtr<ARootSeat> Seat;

	// 칸마다 머티리얼에 정해 둔 빛나는 세기. ReactiveMaterials와 순서가 같음
	TArray<float> FullGlows;

	// 지금 밤과 추위에 얼마나 가까운지. 0에서 1 사이를 천천히 오감
	float NightBlend = 0.0f;
	float FrostBlend = 0.0f;
	float TargetNight = 0.0f;
	float TargetFrost = 0.0f;

	FDelegateHandle LanguageHandle;
};
