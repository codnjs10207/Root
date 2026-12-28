#include "Building/RootBuilding.h"

#include "Building/RootBuildableData.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Materials/MaterialInterface.h"
#include "Pet/RootPet.h"
#include "UObject/ConstructorHelpers.h"

ARootBuilding::ARootBuilding()
{
	PrimaryActorTick.bCanEverTick = false;

	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	SetRootComponent(SceneRoot);

	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	Mesh->SetupAttachment(SceneRoot);
	Mesh->SetCollisionProfileName(TEXT("BlockAllDynamic"));

	// 기능이 없는 건물은 벽으로 표시
	SetBuildingArt(TEXT("SM_Wall"), TEXT("M_Facility2"));
}

void ARootBuilding::SetBuildingArt(const TCHAR* MeshName, const TCHAR* MaterialName)
{
	const FString MeshPath = FString::Printf(TEXT("/Game/Root/Art/Props/%s.%s"), MeshName, MeshName);
	const FString MaterialPath = FString::Printf(TEXT("/Game/Root/Art/Props/%s.%s"), MaterialName, MaterialName);
	const ConstructorHelpers::FObjectFinder<UStaticMesh> MeshFinder(*MeshPath);
	const ConstructorHelpers::FObjectFinder<UMaterialInterface> MaterialFinder(*MaterialPath);

	Mesh->SetStaticMesh(MeshFinder.Object);
	Mesh->SetMaterial(0, MaterialFinder.Object);
	Mesh->SetRelativeScale3D(FVector::OneVector);
	Mesh->SetRelativeLocation(FVector::ZeroVector);
}

ARootBuilding* ARootBuilding::Spawn(UWorld* World, URootBuildableData* BuildingData, const FTransform& Transform)
{
	if (!World || !BuildingData || !BuildingData->BuildingClass)
	{
		return nullptr;
	}

	ARootBuilding* Building = World->SpawnActorDeferred<ARootBuilding>(BuildingData->BuildingClass, Transform, nullptr, nullptr,
		ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
	if (Building)
	{
		Building->Data = BuildingData;
		Building->FinishSpawning(Transform);
	}

	return Building;
}

bool ARootBuilding::IsInRange(const FVector& Center, const FVector& Location, float HalfSize)
{
	return FMath::Abs(Location.X - Center.X) <= HalfSize && FMath::Abs(Location.Y - Center.Y) <= HalfSize;
}

TArray<FRootItemStack> ARootBuilding::GetRefund() const
{
	return Data ? Data->Cost : TArray<FRootItemStack>();
}

FIntPoint ARootBuilding::GetSizeInTiles() const
{
	return Data ? Data->SizeInTiles : FIntPoint::ZeroValue;
}

bool ARootBuilding::IsPowered() const
{
	if (PowerDemand <= 0.0f)
	{
		return true;
	}

	float Supply = 0.0f;
	float Demand = 0.0f;
	for (const ARootBuilding* Building : TActorRange<ARootBuilding>(GetWorld()))
	{
		Supply += Building->GetPowerSupply();
		Demand += Building->GetPowerDemand();
	}

	for (const ARootPet* Pet : TActorRange<ARootPet>(GetWorld()))
	{
		Supply += Pet->GetPowerOutput();
	}

	return Supply >= Demand;
}
