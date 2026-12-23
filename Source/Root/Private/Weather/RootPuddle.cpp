#include "Weather/RootPuddle.h"

#include "Components/SceneComponent.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Core/RootGameState.h"
#include "Engine/StaticMesh.h"
#include "Engine/Texture.h"
#include "Engine/World.h"
#include "Materials/MaterialInterface.h"
#include "Player/RootCharacter.h"
#include "UObject/ConstructorHelpers.h"
#include "Weather/RootWeatherData.h"
#include "Weather/RootWeatherSurface.h"

namespace
{
	// 웅덩이 메시의 반지름
	constexpr float RootPuddleMeshRadius = 45.0f;
}

ARootPuddle::ARootPuddle()
{
	PrimaryActorTick.bCanEverTick = false;

	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	SetRootComponent(SceneRoot);

	SlowArea = CreateDefaultSubobject<USphereComponent>(TEXT("SlowArea"));
	SlowArea->SetupAttachment(SceneRoot);
	SlowArea->SetCollisionProfileName(TEXT("OverlapAllDynamic"));

	static ConstructorHelpers::FObjectFinder<UStaticMesh> PuddleMesh(TEXT("/Game/Root/Art/Weather/SM_Weather_Puddle.SM_Weather_Puddle"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> SurfaceFinder(TEXT("/Game/Root/Art/Weather/M_WeatherSurface.M_WeatherSurface"));
	static ConstructorHelpers::FObjectFinder<UTexture> TextureFinder(TEXT("/Game/Root/Art/Weather/T_Weather_Water.T_Weather_Water"));
	SurfaceMaterial = SurfaceFinder.Object;
	WaterTexture = TextureFinder.Object;

	Surface = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Surface"));
	Surface->SetupAttachment(SceneRoot);
	Surface->SetStaticMesh(PuddleMesh.Object);
	Surface->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Surface->SetCastShadow(false);
}

void ARootPuddle::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);

	SlowArea->SetSphereRadius(Radius);
	Surface->SetRelativeScale3D(FVector(Radius / RootPuddleMeshRadius, Radius / RootPuddleMeshRadius, 1.0f));
	Surface->SetRelativeLocation(FVector::ZeroVector);
}

void ARootPuddle::BeginPlay()
{
	Super::BeginPlay();

	FRootWeatherSurfaceSettings WaterSettings;
	WaterSettings.BaseTexture = WaterTexture;
	WaterSettings.Roughness = 0.04f;
	WaterSettings.Ripple = 1.0f;
	RootWeatherSurface::ApplyMaterial(Surface, SurfaceMaterial, WaterSettings);

	if (ARootGameState* RootGameState = GetWorld()->GetGameState<ARootGameState>())
	{
		RootGameState->OnWeatherChanged.AddDynamic(this, &ARootPuddle::HandleWeatherChanged);
		HandleWeatherChanged(RootGameState->GetCurrentWeather());
	}
}

void ARootPuddle::HandleWeatherChanged(URootWeatherData* NewWeather)
{
	// 콜리전을 끄면 안에 있던 플레이어의 EndOverlap도 불려 속도가 돌아옴
	const bool bActive = ActiveWeather && ActiveWeather == NewWeather;
	SetActorHiddenInGame(!bActive);
	SetActorEnableCollision(bActive);
}

void ARootPuddle::NotifyActorBeginOverlap(AActor* OtherActor)
{
	Super::NotifyActorBeginOverlap(OtherActor);

	if (ARootCharacter* RootCharacter = Cast<ARootCharacter>(OtherActor))
	{
		RootCharacter->SetSpeedModifier(this, SpeedScale);
	}
}

void ARootPuddle::NotifyActorEndOverlap(AActor* OtherActor)
{
	Super::NotifyActorEndOverlap(OtherActor);

	if (ARootCharacter* RootCharacter = Cast<ARootCharacter>(OtherActor))
	{
		RootCharacter->ClearSpeedModifier(this);
	}
}
