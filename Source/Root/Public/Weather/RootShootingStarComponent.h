#pragma once

#include "Components/InstancedStaticMeshComponent.h"
#include "CoreMinimal.h"
#include "RootShootingStarComponent.generated.h"

// 별똥별 하나가 지나가는 길과 모양. 자리와 거리는 컴포넌트를 기준으로 함
struct FRootShootingStar
{
	FVector Start = FVector::ZeroVector;
	FVector Direction = FVector::ForwardVector;
	double Travel = 0.0;
	double Length = 0.0;
	double Width = 0.0;
	float Brightness = 1.0f;

	// Progress(0~1)만큼 지나갔을 때 머리가 있는 자리. 끝으로 갈수록 조금씩 느려짐
	FVector GetHead(float Progress) const;
};

// 밝은 머리와 하늘색으로 옅어지는 꼬리를 가진 별똥별, 또는 그 자리에 남는 별가루.
// 빛나는 그림을 붙인 판을 별마다 하나씩, 늘 보는 쪽을 향하게 놓음
UCLASS()
class ROOT_API URootShootingStarComponent : public UInstancedStaticMeshComponent
{
	GENERATED_BODY()

public:
	URootShootingStarComponent();

	// 별을 모두 보이지 않는 채로 만듦
	void SpawnStars(int32 Count, const FLinearColor& Color, float Glow);

	// Eye는 보는 사람의 자리. Progress가 0~1을 벗어나면 보이지 않음
	void PlaceStar(int32 Index, const FRootShootingStar& Star, float Progress, const FVector& Eye);

	void PlaceDust(int32 Index, const FVector& Location, double Size, float Brightness, const FVector& Eye);

	void Hide(int32 Index);

	// Place와 Hide로 바꾼 것을 화면에 보냄
	void Commit();

private:
	void Place(int32 Index, const FTransform& Transform, float Brightness);

	TArray<FTransform> Transforms;
};
