#include "Combat/RootWeaponTrail.h"

#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	// 띠가 남는 시간
	constexpr float RootBladeTrailTime = 0.10f;

	// 1인칭에서는 띠가 눈앞을 덮으므로 짧게, 날의 끝에만 남김
	constexpr float RootViewTrailTime = 0.04f;
	constexpr double RootViewTrailBase = 0.6;

	// 띠가 시작하는 자리. 손잡이 쪽 끝에서 날의 끝까지의 비율
	constexpr double RootBladeTrailBase = 0.25;

	// 프레임 사이를 몇 조각으로 나눠 둥글게 잇는지, 날을 따라 몇 조각으로 나누는지
	constexpr int32 RootBladeTrailSteps = 6;
	constexpr int32 RootBladeTrailRows = 4;
}

URootWeaponTrail::URootWeaponTrail(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = false;

	// 몸과 1인칭 손의 자세가 모두 정해진 뒤에 따라감
	PrimaryComponentTick.TickGroup = TG_PostUpdateWork;

	static ConstructorHelpers::FObjectFinder<UMaterialInterface> TrailFinder(TEXT("/Game/Root/Art/Effect/M_Fx_Trail.M_Fx_Trail"));
	TrailMaterial = TrailFinder.Object;

	SetUsingAbsoluteLocation(true);
	SetUsingAbsoluteRotation(true);
	SetUsingAbsoluteScale(true);
	SetCollisionEnabled(ECollisionEnabled::NoCollision);
	SetCanEverAffectNavigation(false);
	SetCastShadow(false);
}

void URootWeaponTrail::Follow(const UStaticMeshComponent& Weapon, const FLinearColor& Color, float Delay, float Duration)
{
	Source = &Weapon;
	ElapsedTime = 0.0f;
	StartTime = Delay;
	EndTime = Delay + Duration;
	Samples.Reset();

	// 1인칭 손에 든 무기는 줄여 그리므로 띠도 똑같이 그려야 날과 어긋나지 않음
	SetFirstPersonPrimitiveType(Weapon.FirstPersonPrimitiveType);
	SetOnlyOwnerSee(Weapon.bOnlyOwnerSee);
	const bool bFirstPerson = Weapon.FirstPersonPrimitiveType == EFirstPersonPrimitiveType::FirstPerson;
	TrailTime = bFirstPerson ? RootViewTrailTime : RootBladeTrailTime;
	TrailBase = bFirstPerson ? RootViewTrailBase : RootBladeTrailBase;

	if (!Material)
	{
		Material = UMaterialInstanceDynamic::Create(TrailMaterial, this);
	}
	if (Material)
	{
		Material->SetVectorParameterValue(TEXT("Color"), Color);
	}
	SetComponentTickEnabled(true);
}

void URootWeaponTrail::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	ElapsedTime += DeltaTime;
	if (ElapsedTime >= StartTime && ElapsedTime <= EndTime)
	{
		AddSample();
	}
	Samples.RemoveAll([this](const FSample& Sample) { return ElapsedTime - Sample.Time > TrailTime; });
	UpdateRibbon();

	if (ElapsedTime > EndTime && Samples.IsEmpty())
	{
		SetComponentTickEnabled(false);
	}
}

void URootWeaponTrail::AddSample()
{
	const UStaticMeshComponent* Weapon = Source.Get();
	const UStaticMesh* Mesh = Weapon ? Weapon->GetStaticMesh() : nullptr;
	if (!Mesh || !Weapon->GetVisibleFlag())
	{
		return;
	}

	const FBox MeshBox = Mesh->GetBoundingBox();
	const FTransform& Transform = Weapon->GetComponentTransform();
	FSample& Sample = Samples.AddDefaulted_GetRef();
	Sample.Base = Transform.TransformPosition(FVector(0.0, 0.0, MeshBox.Max.Z * TrailBase));
	Sample.Tip = Transform.TransformPosition(FVector(0.0, 0.0, MeshBox.Max.Z));
	Sample.Time = ElapsedTime;
}

void URootWeaponTrail::UpdateRibbon()
{
	if (Samples.Num() < 2)
	{
		ClearAllMeshSections();
		return;
	}

	const int32 Columns = (Samples.Num() - 1) * RootBladeTrailSteps + 1;
	const int32 Rows = RootBladeTrailRows + 1;
	TArray<FVector> Vertices;
	TArray<FVector2D> UVs;
	TArray<int32> Triangles;
	Vertices.Reserve(Columns * Rows);
	UVs.Reserve(Columns * Rows);
	Triangles.Reserve((Columns - 1) * RootBladeTrailRows * 6);

	for (int32 Column = 0; Column < Columns; ++Column)
	{
		// 앞뒤 자리까지 네 점을 지나는 곡선으로 이음
		const int32 Index = FMath::Min(Column / RootBladeTrailSteps, Samples.Num() - 2);
		const float Alpha = static_cast<float>(Column - Index * RootBladeTrailSteps) / RootBladeTrailSteps;
		const FSample& From = Samples[Index];
		const FSample& To = Samples[Index + 1];
		const FSample& Before = Samples[FMath::Max(Index - 1, 0)];
		const FSample& After = Samples[FMath::Min(Index + 2, Samples.Num() - 1)];
		const auto Curve = [Alpha](const FVector& P0, const FVector& P1, const FVector& P2, const FVector& P3)
		{
			return FMath::CubicInterp(P1, (P2 - P0) * 0.5, P2, (P3 - P1) * 0.5, Alpha);
		};
		const FVector Base = Curve(Before.Base, From.Base, To.Base, After.Base);
		const FVector Tip = Curve(Before.Tip, From.Tip, To.Tip, After.Tip);

		// 텍스처는 오른쪽이 최신, 아래가 날의 끝
		const float Age = (ElapsedTime - FMath::Lerp(From.Time, To.Time, Alpha)) / TrailTime;
		for (int32 Row = 0; Row < Rows; ++Row)
		{
			const float Along = static_cast<float>(Row) / RootBladeTrailRows;
			Vertices.Add(FMath::Lerp(Base, Tip, Along));
			UVs.Add(FVector2D(1.0f - FMath::Clamp(Age, 0.0f, 1.0f), Along));
		}
		if (Column == 0)
		{
			continue;
		}
		for (int32 Row = 0; Row < RootBladeTrailRows; ++Row)
		{
			const int32 Old = (Column - 1) * Rows + Row;
			const int32 New = Column * Rows + Row;
			Triangles.Append({ Old, New, Old + 1, Old + 1, New, New + 1 });
		}
	}

	CreateMeshSection_LinearColor(0, Vertices, Triangles, TArray<FVector>(), UVs, TArray<FLinearColor>(), TArray<FProcMeshTangent>(), false);
	SetMaterial(0, Material);
}
