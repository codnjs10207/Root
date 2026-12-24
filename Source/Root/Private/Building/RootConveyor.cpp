#include "Building/RootConveyor.h"

#include "Components/BoxComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Inventory/RootItemPickup.h"
#include "Materials/MaterialInterface.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	// 벨트 윗면의 높이. SM_Conveyor의 모양과 같아야 함
	constexpr float RootConveyorHeight = 34.0f;

	// 벨트가 도는 고리: 앞뒤 축의 거리, 축의 높이, 반지름
	constexpr float RootBeltHalfLength = 37.6f;
	constexpr float RootBeltAxisHeight = 22.4f;
	constexpr float RootBeltRadius = 11.2f;
	constexpr float RootBeltStraight = RootBeltHalfLength * 2.0f;
	constexpr float RootBeltArc = UE_PI * RootBeltRadius;
	constexpr float RootBeltLength = (RootBeltStraight + RootBeltArc) * 2.0f;
	constexpr int32 RootSlatCount = 42;

	// 고리 위의 거리로 쇠판의 자리와 기울기를 구함. 윗면은 앞쪽(+X)으로 흐름
	FTransform GetSlatTransform(float Distance)
	{
		const FVector Axis(0.0f, 0.0f, RootBeltAxisHeight);
		if (Distance < RootBeltStraight)
		{
			return FTransform(Axis + FVector(Distance - RootBeltHalfLength, 0.0f, RootBeltRadius));
		}
		Distance -= RootBeltStraight;
		if (Distance < RootBeltArc)
		{
			const FRotator Rotation(-FMath::RadiansToDegrees(Distance / RootBeltRadius), 0.0f, 0.0f);
			return FTransform(Rotation, Axis + FVector(RootBeltHalfLength, 0.0f, 0.0f) + Rotation.RotateVector(FVector::UpVector) * RootBeltRadius);
		}
		Distance -= RootBeltArc;
		if (Distance < RootBeltStraight)
		{
			return FTransform(FRotator(180.0f, 0.0f, 0.0f), Axis + FVector(RootBeltHalfLength - Distance, 0.0f, -RootBeltRadius));
		}
		Distance -= RootBeltStraight;
		const FRotator Rotation(180.0f - FMath::RadiansToDegrees(Distance / RootBeltRadius), 0.0f, 0.0f);
		return FTransform(Rotation, Axis - FVector(RootBeltHalfLength, 0.0f, 0.0f) + Rotation.RotateVector(FVector::UpVector) * RootBeltRadius);
	}
}

ARootConveyor::ARootConveyor()
{
	PrimaryActorTick.bCanEverTick = true;

	SetBuildingArt(TEXT("SM_Conveyor"), TEXT("M_Facility2"));

	static ConstructorHelpers::FObjectFinder<UStaticMesh> SlatMesh(TEXT("/Game/Root/Art/Props/SM_ConveyorSlat.SM_ConveyorSlat"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> SlatMaterial(TEXT("/Game/Root/Art/Props/M_Facility2.M_Facility2"));
	Belt = CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("Belt"));
	Belt->SetupAttachment(SceneRoot);
	Belt->SetStaticMesh(SlatMesh.Object);
	Belt->SetMaterial(0, SlatMaterial.Object);
	Belt->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Belt->SetCanEverAffectNavigation(false);

	CarryArea = CreateDefaultSubobject<UBoxComponent>(TEXT("CarryArea"));
	CarryArea->SetupAttachment(SceneRoot);
	CarryArea->SetBoxExtent(FVector(GridSize * 0.5f, GridSize * 0.5f, 40.0f));
	CarryArea->SetRelativeLocation(FVector(0.0f, 0.0f, 40.0f));
	CarryArea->SetCollisionProfileName(TEXT("OverlapAllDynamic"));

	// 상호작용 검사와 카메라에는 잡히지 않게 함
	CarryArea->SetCollisionResponseToChannel(ECC_Visibility, ECR_Ignore);
	CarryArea->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
}

void ARootConveyor::BeginPlay()
{
	Super::BeginPlay();

	SlatTransforms.SetNum(RootSlatCount);
	UpdateBelt();
	Belt->AddInstances(SlatTransforms, false);
}

void ARootConveyor::UpdateBelt()
{
	for (int32 Index = 0; Index < SlatTransforms.Num(); ++Index)
	{
		const float Distance = BeltOffset + RootBeltLength * Index / RootSlatCount;
		SlatTransforms[Index] = GetSlatTransform(FMath::Fmod(Distance, RootBeltLength));
	}
}

void ARootConveyor::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	// 화면에 보일 때만 쇠판을 움직임
	BeltOffset = FMath::Fmod(BeltOffset + Speed * DeltaTime, RootBeltLength);
	if (WasRecentlyRendered(0.5f))
	{
		UpdateBelt();
		Belt->BatchUpdateInstancesTransforms(0, SlatTransforms, false, true, true);
	}

	TArray<AActor*> Items;
	CarryArea->GetOverlappingActors(Items, ARootItemPickup::StaticClass());

	for (AActor* Item : Items)
	{
		// 이웃한 벨트와 겹치는 경계에서는 중심이 올라와 있는 벨트만 옮김
		FVector LocalLocation = GetActorTransform().InverseTransformPosition(Item->GetActorLocation());
		if (FMath::Abs(LocalLocation.X) > GridSize * 0.5f || FMath::Abs(LocalLocation.Y) > GridSize * 0.5f)
		{
			continue;
		}

		LocalLocation.X += Speed * DeltaTime;
		LocalLocation.Y = FMath::FInterpConstantTo(LocalLocation.Y, 0.0, DeltaTime, Speed);
		LocalLocation.Z = RootConveyorHeight;
		Item->SetActorLocation(GetActorTransform().TransformPosition(LocalLocation));
	}
}
