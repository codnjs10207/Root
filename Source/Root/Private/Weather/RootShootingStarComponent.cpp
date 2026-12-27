#include "Weather/RootShootingStarComponent.h"

#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	// 엔진 기본 판의 한 변
	constexpr double RootStarPlaneSize = 100.0;

	// 별똥별 그림에서 머리의 가운데가 있는 자리(0은 꼬리 끝, 1은 앞쪽 끝)
	constexpr double RootStarHeadAnchor = 0.95;

	// 끝으로 갈수록 느려지는 정도. 1이면 같은 빠르기
	constexpr float RootStarEase = 1.25f;

	// 보이지 않는 별의 크기. 0이면 회전을 구할 수 없음
	const FTransform RootHiddenStar(FQuat::Identity, FVector::ZeroVector, FVector(0.0001));

	FQuat FaceEye(const FVector& Direction, const FVector& Location, const FVector& Eye)
	{
		return FRotationMatrix::MakeFromXZ(Direction, Eye - Location).ToQuat();
	}
}

FVector FRootShootingStar::GetHead(float Progress) const
{
	return Start + Direction * Travel * (1.0f - FMath::Pow(1.0f - Progress, RootStarEase));
}

URootShootingStarComponent::URootShootingStarComponent()
{
	PrimaryComponentTick.bCanEverTick = false;

	static ConstructorHelpers::FObjectFinder<UStaticMesh> PlaneMesh(TEXT("/Engine/BasicShapes/Plane.Plane"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> StarMaterial(TEXT("/Game/Root/Art/Effect/M_Fx_ShootingStar.M_Fx_ShootingStar"));
	SetStaticMesh(PlaneMesh.Object);
	SetMaterial(0, StarMaterial.Object);

	// 별마다의 밝기
	NumCustomDataFloats = 1;

	SetCollisionProfileName(TEXT("NoCollision"));
	SetCastShadow(false);
	SetCanEverAffectNavigation(false);
}

void URootShootingStarComponent::SpawnStars(int32 Count, const FLinearColor& Color, float Glow)
{
	if (UMaterialInstanceDynamic* Material = CreateDynamicMaterialInstance(0))
	{
		Material->SetVectorParameterValue(TEXT("Color"), Color);
		Material->SetScalarParameterValue(TEXT("Glow"), Glow);
	}
	Transforms.Init(RootHiddenStar, Count);
	AddInstances(Transforms, false);
}

void URootShootingStarComponent::PlaceStar(int32 Index, const FRootShootingStar& Star, float Progress, const FVector& Eye)
{
	if (Progress <= 0.0f || Progress >= 1.0f)
	{
		Hide(Index);
		return;
	}

	// 지나온 만큼만 꼬리가 자라고, 뒤쪽 절반에서 가늘어지며 사라짐
	const FVector Head = Star.GetHead(Progress);
	const double Length = FMath::Max(FMath::Min(Star.Length, FVector::Dist(Star.Start, Head)), Star.Width * 0.15);
	const double Fade = FMath::SmoothStep(0.5, 1.0, static_cast<double>(Progress));
	const double Width = Star.Width * (1.0 - 0.7 * Fade);
	const double PlaneLength = Length / RootStarHeadAnchor;
	const FVector Center = Head - Star.Direction * PlaneLength * (RootStarHeadAnchor - 0.5);
	Place(Index, FTransform(FaceEye(Star.Direction, Center, Eye), Center, FVector(PlaneLength, Width, RootStarPlaneSize) / RootStarPlaneSize),
		Star.Brightness * FMath::SmoothStep(0.0, 0.18, static_cast<double>(Progress)) * (1.0 - Fade));
}

void URootShootingStarComponent::PlaceDust(int32 Index, const FVector& Location, double Size, float Brightness, const FVector& Eye)
{
	Place(Index, FTransform(FaceEye(FVector::UpVector, Location, Eye), Location, FVector(Size, Size, RootStarPlaneSize) / RootStarPlaneSize), Brightness);
}

void URootShootingStarComponent::Hide(int32 Index)
{
	Place(Index, RootHiddenStar, 0.0f);
}

void URootShootingStarComponent::Place(int32 Index, const FTransform& Transform, float Brightness)
{
	if (Transforms.IsValidIndex(Index))
	{
		Transforms[Index] = Transform;
		SetCustomDataValue(Index, 0, Brightness);
	}
}

void URootShootingStarComponent::Commit()
{
	if (!Transforms.IsEmpty())
	{
		BatchUpdateInstancesTransforms(0, Transforms, false, true, true);
	}
}
