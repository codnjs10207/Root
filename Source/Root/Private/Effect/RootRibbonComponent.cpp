#include "Effect/RootRibbonComponent.h"

#include "Camera/PlayerCameraManager.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	// 멀리서도 심이 끊겨 보이지 않게 하는 폭. 거리에 곱함
	constexpr double RootMinRibbonWidth = 0.007;

	// 띠가 눈 쪽으로 꺾여 짧아 보이는 자리는 좁혀야 잘린 막대처럼 보이지 않음
	constexpr double RootRibbonTurnSine = 0.4;
	constexpr double RootRibbonTurnWidth = 0.12;

	// 광선의 폭(cm)과 다 켜지기까지의 시간(초)
	constexpr float RootBeamWidth = 15.0f;
	constexpr float RootBeamRiseTime = 0.03f;

	// 양 끝이 가늘어지는 길이(cm)와 그 사이의 점
	constexpr float RootBeamTaper = 12.0f;
	constexpr int32 RootBeamTaperSteps = 6;
}

URootRibbonComponent::URootRibbonComponent(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = false;
	PrimaryComponentTick.TickGroup = TG_PostUpdateWork;

	static ConstructorHelpers::FObjectFinder<UMaterialInterface> RibbonFinder(TEXT("/Game/Root/Art/Effect/M_Fx_Ribbon.M_Fx_Ribbon"));
	RibbonMaterial = RibbonFinder.Object;

	SetUsingAbsoluteLocation(true);
	SetUsingAbsoluteRotation(true);
	SetUsingAbsoluteScale(true);
	SetCollisionEnabled(ECollisionEnabled::NoCollision);
	SetCanEverAffectNavigation(false);
	SetCastShadow(false);
}

void URootRibbonComponent::SetColor(const FLinearColor& Color, float CoreGlow, float White)
{
	if (!Material)
	{
		Material = UMaterialInstanceDynamic::Create(RibbonMaterial, this);
	}
	if (Material)
	{
		Material->SetVectorParameterValue(TEXT("Color"), Color);
		Material->SetScalarParameterValue(TEXT("CoreGlow"), CoreGlow);
		Material->SetScalarParameterValue(TEXT("White"), White);
	}
}

void URootRibbonComponent::Draw(int32 Strand, TConstArrayView<FRootRibbonPoint> Points)
{
	const APlayerController* Player = GetWorld()->GetFirstPlayerController();
	if (Points.Num() < 2 || !Player || !Player->PlayerCameraManager)
	{
		ClearMeshSection(Strand);
		return;
	}
	const FVector Eye = Player->PlayerCameraManager->GetCameraLocation();

	TArray<FVector> Vertices;
	TArray<FVector2D> UVs;
	TArray<FLinearColor> Colors;
	TArray<int32> Triangles;
	double Length = 0.0;
	for (int32 Index = 0; Index < Points.Num(); ++Index)
	{
		const FRootRibbonPoint& Point = Points[Index];
		const FVector Along = Points[FMath::Min(Index + 1, Points.Num() - 1)].Location - Points[FMath::Max(Index - 1, 0)].Location;
		const FVector ToEye = Eye - Point.Location;
		const FVector Side = FVector::CrossProduct(Along.GetSafeNormal(), ToEye.GetSafeNormal());
		const double Turn = FMath::Clamp(Side.Size() / RootRibbonTurnSine, RootRibbonTurnWidth, 1.0);
		const double Width = Point.Width > 0.0f ? FMath::Max<double>(Point.Width, ToEye.Size() * RootMinRibbonWidth) * Turn : 0.0;
		const FVector Half = Side.GetSafeNormal() * (Width * 0.5);
		if (Index > 0)
		{
			Length += FVector::Dist(Points[Index - 1].Location, Point.Location);
			const int32 New = Index * 2;
			Triangles.Append({ New - 2, New, New - 1, New - 1, New, New + 1 });
		}
		Vertices.Append({ Point.Location - Half, Point.Location + Half });
		UVs.Append({ FVector2D(Length / 100.0, 0.0), FVector2D(Length / 100.0, 1.0) });
		Colors.Append({ FLinearColor(Point.Strength, 0.0f, 0.0f), FLinearColor(Point.Strength, 0.0f, 0.0f) });
	}

	CreateMeshSection_LinearColor(Strand, Vertices, Triangles, TArray<FVector>(), UVs, Colors, TArray<FProcMeshTangent>(), false);
	SetMaterial(Strand, Material);
}

void URootRibbonComponent::Shoot(const FVector& Start, const FVector& End, const FLinearColor& Color, float Duration)
{
	BeamStart = Start;
	BeamEnd = End;
	BeamDuration = Duration;
	BeamTime = 0.0f;
	SetColor(Color);
	DrawBeam();
	SetComponentTickEnabled(true);
}

void URootRibbonComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	BeamTime += DeltaTime;
	if (BeamTime < BeamDuration)
	{
		DrawBeam();
	}
	else
	{
		ClearAllMeshSections();
		SetComponentTickEnabled(false);
	}
}

void URootRibbonComponent::DrawBeam()
{
	const float Left = 1.0f - BeamTime / BeamDuration;
	const float Power = FMath::Lerp(0.6f, 1.0f, FMath::Min(BeamTime / RootBeamRiseTime, 1.0f)) * FMath::Pow(Left, 0.7f);
	const float Length = static_cast<float>(FVector::Dist(BeamStart, BeamEnd));
	const float Taper = FMath::Min(RootBeamTaper, Length * 0.5f);

	TArray<FRootRibbonPoint> Points;
	for (int32 Index = 0; Index < (RootBeamTaperSteps + 1) * 2; ++Index)
	{
		const bool bNearStart = Index <= RootBeamTaperSteps;
		const float Step = static_cast<float>(bNearStart ? Index : RootBeamTaperSteps * 2 + 1 - Index) / RootBeamTaperSteps;
		const float Distance = bNearStart ? Taper * Step : Length - Taper * Step;
		FRootRibbonPoint& Point = Points.AddDefaulted_GetRef();
		Point.Location = FMath::Lerp(BeamStart, BeamEnd, static_cast<double>(Distance / FMath::Max(Length, 1.0f)));
		Point.Width = RootBeamWidth * FMath::Lerp(0.3f, 1.0f, Left) * FMath::Lerp(0.25f, 1.0f, FMath::Sqrt(Step));
		Point.Strength = Power * FMath::SmoothStep(0.0f, 1.0f, FMath::Lerp(0.25f, 1.0f, Step));
	}
	Draw(0, Points);
}
