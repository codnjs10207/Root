#include "Building/RootCabin.h"

#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Effect/RootEmitterComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"
#include "UObject/ConstructorHelpers.h"

ARootCabin::ARootCabin()
{
	PrimaryActorTick.bCanEverTick = false;

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CabinMesh(TEXT("/Game/Root/Art/Props/SM_Cabin.SM_Cabin"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> CabinMaterial(TEXT("/Game/Root/Art/Props/M_Cabin.M_Cabin"));
	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	SetRootComponent(Mesh);
	Mesh->SetStaticMesh(CabinMesh.Object);
	Mesh->SetMaterial(0, CabinMaterial.Object);
	Mesh->SetCollisionProfileName(TEXT("BlockAll"));

	WindowLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("WindowLight"));
	WindowLight->SetupAttachment(Mesh);
	WindowLight->SetRelativeLocation(FVector(8.0f, -275.0f, 190.0f));
	WindowLight->SetLightColor(FLinearColor(1.0f, 0.62f, 0.25f));
	WindowLight->SetIntensity(4000.0f);
	WindowLight->SetAttenuationRadius(650.0f);
	WindowLight->SetCastShadows(false);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> PuffMesh(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	Smoke = CreateDefaultSubobject<URootEmitterComponent>(TEXT("Smoke"));
	Smoke->SetupAttachment(Mesh);
	Smoke->SetRelativeLocation(FVector(-60.0f, -152.0f, 645.0f));
	Smoke->SetRelativeRotation(FRotator(90.0f, 0.0f, 0.0f));
	Smoke->SetStaticMesh(PuffMesh.Object);
	Smoke->Settings.Count = 24;
	Smoke->Settings.MinSpeed = 40.0f;
	Smoke->Settings.MaxSpeed = 65.0f;
	Smoke->Settings.PitchSpread = 14.0f;
	Smoke->Settings.YawSpread = 14.0f;
	Smoke->Settings.Gravity = -8.0f;
	Smoke->Settings.Life = 5.0f;
	Smoke->Settings.StartScale = FVector(0.15f);
	Smoke->Settings.EndScale = FVector(0.85f);
	Smoke->Settings.Color = FLinearColor(0.82f, 0.84f, 0.88f);
	Smoke->Settings.Glow = 1.0f;
	Smoke->Settings.Opacity = 0.16f;
}

void ARootCabin::BeginPlay()
{
	Super::BeginPlay();

	Smoke->SetEmitting(true);
}
