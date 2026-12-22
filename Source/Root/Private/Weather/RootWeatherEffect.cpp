#include "Weather/RootWeatherEffect.h"

#include "Camera/PlayerCameraManager.h"
#include "CollisionQueryParams.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/SceneComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	// 머리 위 이 높이 안에 막힌 것이 있으면 실내로 봄
	constexpr float RootRoofCheckHeight = 3000.0f;
}

ARootWeatherEffect::ARootWeatherEffect()
{
	PrimaryActorTick.bCanEverTick = true;

	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	SetRootComponent(SceneRoot);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMesh(TEXT("/Engine/BasicShapes/Cube.Cube"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> ShapeMaterial(
		TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
	Particles = CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("Particles"));
	Particles->SetupAttachment(SceneRoot);
	Particles->SetStaticMesh(CubeMesh.Object);
	Particles->SetMaterial(0, ShapeMaterial.Object);
	Particles->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Particles->SetCastShadow(false);
}

void ARootWeatherEffect::BeginPlay()
{
	Super::BeginPlay();

	if (UMaterialInstanceDynamic* Material = Particles->CreateDynamicMaterialInstance(0))
	{
		Material->SetVectorParameterValue(TEXT("Color"), ParticleColor);
	}

	const FBox SpawnBox(-ParticleExtent, ParticleExtent);
	for (int32 Index = 0; Index < ParticleCount; ++Index)
	{
		const FVector Location = FMath::RandPointInBox(SpawnBox);
		ParticleLocations.Add(GetActorLocation() + Location);
		ParticleTransforms.Emplace(FQuat::Identity, Location, ParticleScale);
	}
	Particles->AddInstances(ParticleTransforms, false);
}

void ARootWeatherEffect::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	const APlayerCameraManager* CameraManager = UGameplayStatics::GetPlayerCameraManager(this, 0);
	if (!CameraManager)
	{
		return;
	}

	const FVector CameraLocation = CameraManager->GetCameraLocation();
	SetActorLocation(CameraLocation);

	const bool bVisible = !IsUnderRoof(CameraLocation);
	Particles->SetVisibility(bVisible);
	if (!bVisible || ParticleLocations.IsEmpty())
	{
		return;
	}

	for (int32 Index = 0; Index < ParticleLocations.Num(); ++Index)
	{
		// 상자를 벗어난 입자는 반대쪽에서 다시 나타남
		FVector Offset = ParticleLocations[Index] + ParticleVelocity * DeltaTime - CameraLocation;
		Offset.X = FMath::Wrap(Offset.X, -ParticleExtent.X, ParticleExtent.X);
		Offset.Y = FMath::Wrap(Offset.Y, -ParticleExtent.Y, ParticleExtent.Y);
		Offset.Z = FMath::Wrap(Offset.Z, -ParticleExtent.Z, ParticleExtent.Z);

		ParticleLocations[Index] = CameraLocation + Offset;
		ParticleTransforms[Index].SetLocation(Offset);
	}
	Particles->BatchUpdateInstancesTransforms(0, ParticleTransforms, false, true, true);
}

bool ARootWeatherEffect::IsUnderRoof(const FVector& Location) const
{
	const FCollisionQueryParams QueryParams(
		SCENE_QUERY_STAT(RootRoof), false, UGameplayStatics::GetPlayerPawn(this, 0));
	return GetWorld()->LineTraceTestByChannel(
		Location, Location + FVector(0.0f, 0.0f, RootRoofCheckHeight), ECC_Visibility, QueryParams);
}
