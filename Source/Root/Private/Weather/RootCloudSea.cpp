#include "Weather/RootCloudSea.h"

#include "Components/LightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/DirectionalLight.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	// 지름 1m인 공을 키우는 배율. 카메라가 늘 이 안에 있어야 구름이 보임
	constexpr double RootDomeScale = 2000.0;

	// 5km 떨어진 던전에서는 그리지 않음
	constexpr float RootDomeDrawDistance = 300000.0f;

	// 반투명한 것 중에서 가장 먼저 그려, 입자와 포털이 구름 앞에 보이게 함
	constexpr int32 RootCloudSortPriority = -100;
}

ARootCloudSea::ARootCloudSea()
{
	PrimaryActorTick.bCanEverTick = false;

	static ConstructorHelpers::FObjectFinder<UStaticMesh> SphereMesh(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> CloudMaterial(TEXT("/Game/Root/Art/Weather/M_CloudSea.M_CloudSea"));

	Dome = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Dome"));
	SetRootComponent(Dome);
	Dome->SetStaticMesh(SphereMesh.Object);
	Dome->SetMaterial(0, CloudMaterial.Object);
	Dome->SetRelativeScale3D(FVector(RootDomeScale));
	Dome->SetCollisionProfileName(TEXT("NoCollision"));
	Dome->SetCanEverAffectNavigation(false);
	Dome->SetCastShadow(false);
	Dome->SetCullDistance(RootDomeDrawDistance);
	Dome->SetTranslucentSortPriority(RootCloudSortPriority);
}

void ARootCloudSea::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);

	if (TActorIterator<ADirectionalLight> Sun(GetWorld()); Sun)
	{
		const ULightComponent* SunLight = Sun->GetLightComponent();
		MatchSun(-SunLight->GetForwardVector(), SunLight->GetLightColor() * SunLight->Intensity);
	}
}

UMaterialInstanceDynamic* ARootCloudSea::GetMaterial()
{
	if (!Material)
	{
		Material = Dome->CreateDynamicMaterialInstance(0);
	}
	return Material;
}

void ARootCloudSea::SetCloudHeight(float Height)
{
	if (GetMaterial())
	{
		Material->SetScalarParameterValue(TEXT("Bottom"), Height);
	}
}

void ARootCloudSea::MatchSun(const FVector& ToSun, const FLinearColor& LightColor)
{
	SetLight(ToSun, LightColor * SunScale, LightColor * ShadeColor, LightColor * HazeColor);
}

void ARootCloudSea::SetLight(const FVector& ToSun, const FLinearColor& Light, const FLinearColor& Shade, const FLinearColor& Haze)
{
	if (!GetMaterial())
	{
		return;
	}

	Material->SetVectorParameterValue(TEXT("ToSun"), FLinearColor(ToSun.X, ToSun.Y, ToSun.Z));
	Material->SetVectorParameterValue(TEXT("SunColor"), Light);
	Material->SetVectorParameterValue(TEXT("ShadeColor"), Shade);
	Material->SetVectorParameterValue(TEXT("HazeColor"), Haze);
}
