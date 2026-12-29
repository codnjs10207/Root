#pragma once

#include "CoreMinimal.h"

// 공격이 닿는 바닥의 모양. 바닥의 예고 표시와 실제로 맞았는지의 판정이 같은 값을 써서 서로 어긋나지 않음
struct ROOT_API FRootAttackArea
{
	static FRootAttackArea MakeCircle(const FVector& Ground, float Radius);

	// InnerRadius 안쪽은 안전한 고리
	static FRootAttackArea MakeRing(const FVector& Ground, float InnerRadius, float Radius);

	// Direction의 양옆으로 HalfAngle도씩 펼친 부채꼴
	static FRootAttackArea MakeFan(const FVector& Ground, const FVector& Direction, float Radius, float HalfAngle);

	// Ground에서 Direction으로 뻗은 길
	static FRootAttackArea MakeLane(const FVector& Ground, const FVector& Direction, float Length, float HalfWidth);

	bool Contains(const FVector& Location) const;

	// 원이나 부채꼴의 중심, 또는 길이 시작하는 자리의 바닥
	FVector Ground = FVector::ZeroVector;

	// 바닥과 나란한 단위 벡터
	FVector Direction = FVector::ForwardVector;

	// 반지름 또는 길의 길이(cm)
	float Length = 0.0f;
	float InnerRadius = 0.0f;
	float HalfAngle = 180.0f;

	// 0보다 크면 길, 아니면 원이나 부채꼴
	float HalfWidth = 0.0f;
};
