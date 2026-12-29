#include "Combat/RootAttackArea.h"

namespace
{
	// 바닥에서 이보다 높거나 낮은 곳에는 닿지 않음
	constexpr double RootAttackAreaHeight = 300.0;
}

FRootAttackArea FRootAttackArea::MakeCircle(const FVector& Ground, float Radius)
{
	return MakeRing(Ground, 0.0f, Radius);
}

FRootAttackArea FRootAttackArea::MakeRing(const FVector& Ground, float InnerRadius, float Radius)
{
	FRootAttackArea Area;
	Area.Ground = Ground;
	Area.Length = Radius;
	Area.InnerRadius = InnerRadius;
	return Area;
}

FRootAttackArea FRootAttackArea::MakeFan(const FVector& Ground, const FVector& Direction, float Radius, float HalfAngle)
{
	FRootAttackArea Area = MakeCircle(Ground, Radius);
	Area.Direction = Direction.GetSafeNormal2D(UE_SMALL_NUMBER, FVector::ForwardVector);
	Area.HalfAngle = HalfAngle;
	return Area;
}

FRootAttackArea FRootAttackArea::MakeLane(const FVector& Ground, const FVector& Direction, float Length, float HalfWidth)
{
	FRootAttackArea Area;
	Area.Ground = Ground;
	Area.Direction = Direction.GetSafeNormal2D(UE_SMALL_NUMBER, FVector::ForwardVector);
	Area.Length = Length;
	Area.HalfWidth = HalfWidth;
	return Area;
}

bool FRootAttackArea::Contains(const FVector& Location) const
{
	const FVector Offset = Location - Ground;
	if (FMath::Abs(Offset.Z) > RootAttackAreaHeight)
	{
		return false;
	}

	const double Along = FVector::DotProduct(FVector(Offset.X, Offset.Y, 0.0), Direction);
	if (HalfWidth > 0.0f)
	{
		const double Across = Offset.Y * Direction.X - Offset.X * Direction.Y;
		return Along >= 0.0 && Along <= Length && FMath::Abs(Across) <= HalfWidth;
	}

	const double Distance = Offset.Size2D();
	return Distance >= InnerRadius && Distance <= Length && Along >= Distance * FMath::Cos(FMath::DegreesToRadians(HalfAngle));
}
