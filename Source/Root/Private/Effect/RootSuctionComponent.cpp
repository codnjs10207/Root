#include "Effect/RootSuctionComponent.h"

#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	// 엔진 기본 도형의 한 변
	constexpr double RootBasicShapeSize = 100.0;

	constexpr double RootSuctionInnerRadius = 10.0;
	constexpr double RootSuctionInnerDepth = 4.0;
	constexpr double RootSuctionMinDepth = 12.0;
	constexpr double RootSuctionMaxDepth = 75.0;

	// 바닥 가까이에서 줄기가 꺾이지 않고 부드럽게 휘는 정도
	constexpr double RootSuctionFloorSoftness = 24.0;

	// 안으로 갈수록 빨라져 줄기도 길어짐
	constexpr float RootSuctionTrailStep = 0.018f;

	constexpr float RootSuctionSpinSpeed = 4.0f;

	const FTransform RootHiddenStream(FQuat::Identity, FVector::ZeroVector, FVector::ZeroVector);
}

URootSuctionComponent::URootSuctionComponent()
{
	PrimaryComponentTick.bCanEverTick = true;

	static ConstructorHelpers::FObjectFinder<UMaterialInterface> MaterialFinder(
		TEXT("/Game/Root/Art/Weather/M_WeatherParticle.M_WeatherParticle"));
	GlowMaterial = MaterialFinder.Object;

	SetCollisionProfileName(TEXT("NoCollision"));
	SetCastShadow(false);
	SetCanEverAffectNavigation(false);
}

void URootSuctionComponent::BeginPlay()
{
	Super::BeginPlay();

	if (SolidMaterial)
	{
		SetMaterial(0, SolidMaterial);
	}
	else if (UMaterialInstanceDynamic* Material = CreateDynamicMaterialInstance(0, GlowMaterial))
	{
		Material->SetVectorParameterValue(TEXT("Color"), Color);
		Material->SetScalarParameterValue(TEXT("Glow"), Glow);
		Material->SetScalarParameterValue(TEXT("Opacity"), 0.8f);
	}

	Streams.SetNum(Count);
	for (int32 Index = 0; Index < Streams.Num(); ++Index)
	{
		FStream& Stream = Streams[Index];
		Stream.Angle = FMath::FRandRange(0.0, UE_DOUBLE_TWO_PI);
		Stream.Radius = FMath::FRandRange(MinRadius, FMath::Max(MinRadius, MaxRadius));
		Stream.Turns = FMath::FRandRange(0.55, 1.0);
		Stream.Depth = FMath::FRandRange(RootSuctionMinDepth, RootSuctionMaxDepth) * (Index % 2 == 0 ? 1.0 : -1.0);
		Stream.Phase = FMath::FRand();
		Stream.SpinAxis = FMath::VRand();
	}

	Transforms.Init(RootHiddenStream, Count * FMath::Max(TrailSegments, 1));
	AddInstances(Transforms, false);
	UpdateStreams();
}

void URootSuctionComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	// 화면 밖이나 멀리 있는 던전의 포털은 계산하지 않음
	if (WasRecentlyRendered(0.5f))
	{
		Time += DeltaTime;
		UpdateStreams();
	}
}

FVector URootSuctionComponent::GetPosition(const FStream& Stream, float Progress) const
{
	const double Pull = FMath::Pow(Progress, 1.9);
	const double Radius = FMath::Lerp(Stream.Radius, RootSuctionInnerRadius, Pull);
	const double Angle = Stream.Angle + Stream.Turns * UE_DOUBLE_TWO_PI * FMath::Pow(Progress, 1.6);
	const double Depth = Stream.Depth * (1.0 - FMath::Pow(Progress, 1.4)) + FMath::Sign(Stream.Depth) * RootSuctionInnerDepth;

	const double Height = FloorDistance + Radius * FMath::Sin(Angle);
	const double SoftHeight = RootSuctionFloorSoftness * FMath::Loge(1.0 + FMath::Exp(Height / RootSuctionFloorSoftness));
	return FVector(Depth, Radius * FMath::Cos(Angle), SoftHeight - FloorDistance);
}

void URootSuctionComponent::UpdateStreams()
{
	const int32 InstancesPerStream = FMath::Max(TrailSegments, 1);
	for (int32 Index = 0; Index < Streams.Num(); ++Index)
	{
		const FStream& Stream = Streams[Index];
		const float Progress = FMath::Frac(Stream.Phase + Time / Life);
		const float Fade = FMath::SmoothStep(0.0f, 0.18f, Progress) * (1.0f - FMath::SmoothStep(0.9f, 1.0f, Progress));
		const float Width = Size * Fade * (1.0f - 0.62f * Progress);
		if (TrailSegments > 0)
		{
			UpdateTrail(Stream, Progress, Width, Index * InstancesPerStream);
		}
		else
		{
			Transforms[Index] = FTransform(FQuat(Stream.SpinAxis, Time * RootSuctionSpinSpeed + Index), GetPosition(Stream, Progress),
				FVector(1.0, 0.8, 0.35) * Width / RootBasicShapeSize);
		}
	}

	if (!Transforms.IsEmpty())
	{
		BatchUpdateInstancesTransforms(0, Transforms, false, true, true);
	}
}

void URootSuctionComponent::UpdateTrail(const FStream& Stream, float Progress, float Width, int32 FirstInstance)
{
	const float Step = RootSuctionTrailStep * (1.0f + 1.5f * Progress);
	FVector Head = GetPosition(Stream, Progress);
	for (int32 Segment = 0; Segment < TrailSegments; ++Segment)
	{
		// 꼬리로 갈수록 가늘어짐
		const FVector Tail = GetPosition(Stream, FMath::Max(Progress - Step * (Segment + 1), 0.0f));
		const FVector Direction = Head - Tail;
		const double Thickness = Width * (1.0 - static_cast<double>(Segment) / TrailSegments) / RootBasicShapeSize;
		Transforms[FirstInstance + Segment] = FTransform(FQuat::FindBetweenVectors(FVector::UpVector, Direction), (Head + Tail) * 0.5,
			FVector(Thickness, Thickness, Direction.Size() * 1.04 / RootBasicShapeSize));
		Head = Tail;
	}
}
