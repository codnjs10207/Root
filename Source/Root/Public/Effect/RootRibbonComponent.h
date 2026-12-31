#pragma once

#include "CoreMinimal.h"
#include "ProceduralMeshComponent.h"
#include "RootRibbonComponent.generated.h"

class UMaterialInstanceDynamic;
class UMaterialInterface;

// 띠가 지나는 한 점
struct FRootRibbonPoint
{
	FVector Location = FVector::ZeroVector;
	float Width = 0.0f;

	// 0에서 1
	float Strength = 1.0f;
};

// 카메라를 보는 이어진 빛의 띠. 점은 월드 좌표
UCLASS()
class ROOT_API URootRibbonComponent : public UProceduralMeshComponent
{
	GENERATED_BODY()

public:
	URootRibbonComponent(const FObjectInitializer& ObjectInitializer);

	// CoreGlow는 가운데 심의 밝기, White는 심이 하얘지는 정도(0에서 1)
	void SetColor(const FLinearColor& Color, float CoreGlow = 5.0f, float White = 0.35f);

	// 띠 한 가닥을 그림. 매 프레임 다시 불러야 카메라를 계속 봄
	void Draw(int32 Strand, TConstArrayView<FRootRibbonPoint> Points);

	// 곧은 광선을 켬. Duration초 동안 가늘어지다가 스스로 꺼짐
	void Shoot(const FVector& Start, const FVector& End, const FLinearColor& Color, float Duration);

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

private:
	void DrawBeam();

	UPROPERTY()
	TObjectPtr<UMaterialInterface> RibbonMaterial;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> Material;

	FVector BeamStart = FVector::ZeroVector;
	FVector BeamEnd = FVector::ZeroVector;
	float BeamTime = 0.0f;
	float BeamDuration = 0.0f;
};
