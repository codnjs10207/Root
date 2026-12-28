#include "Building/RootSprinkler.h"

#include "Building/RootHarvester.h"
#include "Components/StaticMeshComponent.h"
#include "Effect/RootSprinklerSprayComponent.h"
#include "Engine/StaticMesh.h"
#include "Farming/RootFarmTile.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	// 작물이 칸의 가운데에서 이만큼 벗어나도 모서리의 다리에 닿지 않음
	constexpr double RootCropTolerance = 15.0;
}

ARootSprinkler::ARootSprinkler()
{
	SetBuildingArt(TEXT("SM_SprinklerTower"), TEXT("M_Facility"));

	// 가는 다리 옆을 지날 때마다 카메라가 당겨지지 않게 함
	Mesh->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> RotorFinder(TEXT("/Game/Root/Art/Props/SM_SprinklerRotor.SM_SprinklerRotor"));
	Rotor = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Rotor"));
	Rotor->SetupAttachment(Mesh);
	Rotor->SetStaticMesh(RotorFinder.Object);
	Rotor->SetMaterial(0, Mesh->GetMaterial(0));
	Rotor->SetCollisionProfileName(TEXT("NoCollision"));
	Rotor->SetCanEverAffectNavigation(false);

	OilSpray = CreateDefaultSubobject<URootSprinklerSprayComponent>(TEXT("OilSpray"));
	OilSpray->SetupAttachment(SceneRoot);
}

void ARootSprinkler::BeginPlay()
{
	Super::BeginPlay();

	OilSpray->SetRotor(Rotor);
}

bool ARootSprinkler::CanShareTile(const ARootBuilding& Other) const
{
	return Other.IsA<ARootHarvester>();
}

bool ARootSprinkler::LeavesRoomForCrop(const FVector& Offset) const
{
	return FMath::Abs(Offset.X) <= RootCropTolerance && FMath::Abs(Offset.Y) <= RootCropTolerance;
}

void ARootSprinkler::OnWorkStarted()
{
	OilSpray->Start(SprayDuration);
}

void ARootSprinkler::WorkOnTile(ARootFarmTile& Tile)
{
	// 물이 닿는 차례대로 가운데 칸부터 바깥 칸으로 젖음
	Tile.WaterIfNeeded(URootSprinklerSprayComponent::GetArrivalTime(static_cast<float>(FVector::Dist2D(GetActorLocation(), Tile.GetActorLocation()))));
}
