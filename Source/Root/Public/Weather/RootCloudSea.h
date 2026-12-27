#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "RootCloudSea.generated.h"

class UMaterialInstanceDynamic;
class UStaticMeshComponent;

// 농장 아래로 끝없이 펼쳐진 구름. 화면을 감싸는 큰 공에 입힌 머티리얼(M_CloudSea)이 구름을 그림
UCLASS()
class ROOT_API ARootCloudSea : public AActor
{
	GENERATED_BODY()

public:
	ARootCloudSea();

	// 구름의 밝기와 그늘의 방향을 햇빛에 맞춤
	// ToSun은 해나 달이 있는 쪽, LightColor는 세기를 곱한 빛의 색
	void MatchSun(const FVector& ToSun, const FLinearColor& LightColor);

	// 햇빛을 받은 쪽, 그늘진 쪽, 멀리서 녹아드는 색을 따로 정함
	void SetLight(const FVector& ToSun, const FLinearColor& Light, const FLinearColor& Shade, const FLinearColor& Haze);

	// 구름이 시작되는 높이(m). 정하지 않으면 머티리얼에 정해 둔 농장의 높이
	void SetCloudHeight(float Height);

protected:
	virtual void OnConstruction(const FTransform& Transform) override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Cloud")
	TObjectPtr<UStaticMeshComponent> Dome;

	// 햇빛을 받은 쪽의 밝기
	UPROPERTY(EditAnywhere, Category = "Cloud", meta = (ClampMin = "0"))
	float SunScale = 0.082f;

	// 그늘진 쪽의 밝기와 색
	UPROPERTY(EditAnywhere, Category = "Cloud")
	FLinearColor ShadeColor = FLinearColor(0.015f, 0.023f, 0.038f);

	// 멀리 있는 구름이 녹아드는 색
	UPROPERTY(EditAnywhere, Category = "Cloud")
	FLinearColor HazeColor = FLinearColor(0.043f, 0.056f, 0.076f);

private:
	UMaterialInstanceDynamic* GetMaterial();

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> Material;
};
