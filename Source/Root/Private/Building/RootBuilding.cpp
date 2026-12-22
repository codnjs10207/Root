#include "Building/RootBuilding.h"

#include "Building/RootBuildableData.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Pet/RootPet.h"
#include "UObject/ConstructorHelpers.h"

ARootBuilding::ARootBuilding()
{
	PrimaryActorTick.bCanEverTick = false;

	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	SetRootComponent(SceneRoot);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMesh(TEXT("/Engine/BasicShapes/Cube.Cube"));
	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	Mesh->SetupAttachment(SceneRoot);
	Mesh->SetStaticMesh(CubeMesh.Object);
	Mesh->SetRelativeScale3D(FVector(0.95f));
	Mesh->SetRelativeLocation(FVector(0.0f, 0.0f, 47.5f));
	Mesh->SetCollisionProfileName(TEXT("BlockAllDynamic"));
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
