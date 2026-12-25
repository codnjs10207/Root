#include "Combat/RootFireball.h"

#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Effect/RootEmitterComponent.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/ProjectileMovementComponent.h"
#include "UObject/ConstructorHelpers.h"

ARootFireball::ARootFireball()
{
	AcidColor = FLinearColor(0.36f, 0.05f, 0.004f);
	Movement->InitialSpeed = 1000.0f;
	Movement->MaxSpeed = 1000.0f;

	static ConstructorHelpers::FObjectFinder<UStaticMesh> SphereMesh(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	Flame = CreateDefaultSubobject<URootEmitterComponent>(TEXT("Flame"));
	Flame->SetupAttachment(RootComponent);

	// 날아가는 반대쪽으로 불길이 남음
	Flame->SetRelativeRotation(FRotator(0.0f, 180.0f, 0.0f));
	Flame->SetStaticMesh(SphereMesh.Object);
	Flame->Settings.Count = 36;
	Flame->Settings.MinSpeed = 140.0f;
	Flame->Settings.MaxSpeed = 340.0f;
	Flame->Settings.YawSpread = 16.0f;
	Flame->Settings.PitchSpread = 16.0f;
	Flame->Settings.Gravity = -120.0f;
	Flame->Settings.Life = 0.45f;
	Flame->Settings.StartScale = FVector(0.34f);
	Flame->Settings.EndScale = FVector(0.03f);
	Flame->Settings.Color = FLinearColor(1.0f, 0.06f, 0.004f);
	Flame->Settings.Glow = 0.8f;
	Flame->Settings.Opacity = 0.4f;

	Light = CreateDefaultSubobject<UPointLightComponent>(TEXT("Light"));
	Light->SetupAttachment(RootComponent);
	Light->SetIntensityUnits(ELightUnits::Candelas);
	Light->SetIntensity(18.0f);
	Light->SetLightColor(FLinearColor(1.0f, 0.34f, 0.08f));
	Light->SetAttenuationRadius(450.0f);
	Light->SetCastShadows(false);
}

void ARootFireball::BeginPlay()
{
	Super::BeginPlay();
	Flame->SetEmitting(true);
}
