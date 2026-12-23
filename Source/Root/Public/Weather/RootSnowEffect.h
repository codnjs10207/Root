#pragma once

#include "CoreMinimal.h"
#include "Weather/RootWeatherEffect.h"
#include "RootSnowEffect.generated.h"

class UInstancedStaticMeshComponent;
class UMaterialInterface;
class UTexture;

// 한파에 흩날리는 푸른 전자기 눈꽃과 바닥에 낀 얼음
UCLASS()
class ROOT_API ARootSnowEffect : public ARootWeatherEffect
{
	GENERATED_BODY()

public:
	ARootSnowEffect();

protected:
	virtual void BeginPlay() override;

	// 움직이지 않는 얼음판. 미끄러운 것은 바닥 전체이고 얼음판은 장식임
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Ice")
	TObjectPtr<UInstancedStaticMeshComponent> IcePatches;

	UPROPERTY(EditDefaultsOnly, Category = "Ice", meta = (ClampMin = "0", ClampMax = "200"))
	int32 IceCount = 60;

	// 날씨 액터를 중심으로 얼음판을 까는 반지름
	UPROPERTY(EditDefaultsOnly, Category = "Ice", meta = (ClampMin = "0", Units = "cm"))
	float IceAreaRadius = 2400.0f;

	UPROPERTY(EditDefaultsOnly, Category = "Ice", meta = (ClampMin = "10", Units = "cm"))
	float MinIceRadius = 60.0f;

	UPROPERTY(EditDefaultsOnly, Category = "Ice", meta = (ClampMin = "10", Units = "cm"))
	float MaxIceRadius = 190.0f;

private:
	void PlaceIce(const FVector& Center);

	// 물건이나 농사 타일이 없는 평평한 바닥이면 true
	bool IsOpenFloor(const FVector& Location, float Radius) const;
	bool FindFloor(const FVector& Location, FVector& OutFloor) const;

	UPROPERTY()
	TObjectPtr<UMaterialInterface> SurfaceMaterial;

	UPROPERTY()
	TObjectPtr<UTexture> IceTexture;
};
