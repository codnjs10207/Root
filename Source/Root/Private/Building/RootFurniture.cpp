#include "Building/RootFurniture.h"

#include "Building/RootBuildableData.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"

namespace
{
	// 도는 부분이 1초에 도는 각도
	constexpr float RootSpinSpeed = 45.0f;
}

ARootFurniture::ARootFurniture()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false;

	Light = CreateDefaultSubobject<UPointLightComponent>(TEXT("Light"));
	Light->SetupAttachment(Mesh);
	Light->SetAttenuationRadius(550.0f);
	Light->SetCastShadows(false);
	Light->SetVisibility(false);

	Spinner = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Spinner"));
	Spinner->SetupAttachment(Mesh);
	Spinner->SetCollisionProfileName(TEXT("NoCollision"));
	Spinner->SetCanEverAffectNavigation(false);
}

void ARootFurniture::BeginPlay()
{
	Super::BeginPlay();

	const URootBuildableData* Furniture = GetData();
	if (!Furniture || !Furniture->Mesh)
	{
		return;
	}

	// 기본 모습의 머티리얼을 비워 메시에 지정된 것을 씀
	Mesh->EmptyOverrideMaterials();
	Mesh->SetStaticMesh(Furniture->Mesh);
	if (Furniture->bWalkable)
	{
		Mesh->SetCollisionResponseToChannel(ECC_Pawn, ECR_Ignore);
		Mesh->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
	}
	if (Furniture->LightIntensity > 0.0f)
	{
		Light->SetRelativeLocation(FVector(0.0f, 0.0f, Furniture->LightHeight));
		Light->SetLightColor(Furniture->LightColor);
		Light->SetIntensity(Furniture->LightIntensity);
		Light->SetVisibility(true);
	}
	if (Furniture->SpinMesh)
	{
		Spinner->SetStaticMesh(Furniture->SpinMesh);
		Spinner->SetRelativeLocation(Furniture->SpinLocation);
		SetActorTickEnabled(true);
	}
}

void ARootFurniture::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	Spinner->AddLocalRotation(FRotator(0.0f, 0.0f, RootSpinSpeed * DeltaSeconds));
}
