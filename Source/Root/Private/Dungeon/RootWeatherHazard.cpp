#include "Dungeon/RootWeatherHazard.h"

#include "Components/BoxComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Core/RootGameState.h"
#include "Engine/StaticMesh.h"
#include "Engine/Texture.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInterface.h"
#include "Pet/RootPet.h"
#include "TimerManager.h"
#include "UObject/ConstructorHelpers.h"
#include "Weather/RootWeatherData.h"
#include "Weather/RootWeatherParticleComponent.h"
#include "Weather/RootWeatherSurface.h"

namespace
{
	// 달궈진 바닥 메시의 폭
	constexpr float RootHeatMeshWidth = 88.0f;

	// 불티가 올라가는 높이의 절반
	constexpr float RootEmberHalfHeight = 110.0f;
}

ARootWeatherHazard::ARootWeatherHazard()
{
	// 위험한 날에만 불티를 움직임
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false;

	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	SetRootComponent(SceneRoot);

	DamageArea = CreateDefaultSubobject<UBoxComponent>(TEXT("DamageArea"));
	DamageArea->SetupAttachment(SceneRoot);
	DamageArea->SetCollisionProfileName(TEXT("OverlapAllDynamic"));

	static ConstructorHelpers::FObjectFinder<UStaticMesh> HeatMesh(TEXT("/Game/Root/Art/Weather/SM_Weather_Heat.SM_Weather_Heat"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> EmberMesh(TEXT("/Game/Root/Art/Weather/SM_Weather_Ember.SM_Weather_Ember"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> SurfaceFinder(TEXT("/Game/Root/Art/Weather/M_WeatherSurface.M_WeatherSurface"));
	static ConstructorHelpers::FObjectFinder<UTexture> TextureFinder(TEXT("/Game/Root/Art/Weather/T_Weather_Heat.T_Weather_Heat"));
	SurfaceMaterial = SurfaceFinder.Object;
	HeatTexture = TextureFinder.Object;

	Surface = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Surface"));
	Surface->SetupAttachment(SceneRoot);
	Surface->SetStaticMesh(HeatMesh.Object);
	Surface->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Surface->SetCastShadow(false);

	Embers = CreateDefaultSubobject<URootWeatherParticleComponent>(TEXT("Embers"));
	Embers->SetupAttachment(SceneRoot);
	Embers->SetStaticMesh(EmberMesh.Object);
	Embers->Settings.Count = 90;
	Embers->Settings.Velocity = FVector(0.0f, 0.0f, 85.0f);
	Embers->Settings.Scale = FVector(0.025f);
	Embers->Settings.ScaleVariation = 0.6f;
	Embers->Settings.SwayDistance = 18.0f;
	Embers->Settings.SpinSpeed = 160.0f;
	Embers->Settings.Color = FLinearColor(1.0f, 0.25f, 0.03f);
	Embers->Settings.Glow = 3.0f;

	HeatLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("HeatLight"));
	HeatLight->SetupAttachment(SceneRoot);
	HeatLight->SetIntensityUnits(ELightUnits::Candelas);
	HeatLight->SetIntensity(25.0f);
	HeatLight->SetLightColor(FLinearColor(1.0f, 0.22f, 0.04f));
	HeatLight->SetCastShadows(false);
}

void ARootWeatherHazard::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);

	DamageArea->SetBoxExtent(Size * 0.5f);
	DamageArea->SetRelativeLocation(FVector(0.0f, 0.0f, Size.Z * 0.5f));
	Surface->SetRelativeScale3D(FVector(Size.X / RootHeatMeshWidth, Size.Y / RootHeatMeshWidth, 1.0f));
	Surface->SetRelativeLocation(FVector(0.0f, 0.0f, 0.3f));

	Embers->SetRelativeLocation(FVector(0.0f, 0.0f, RootEmberHalfHeight));
	Embers->Settings.Extent = FVector(Size.X * 0.4f, Size.Y * 0.4f, RootEmberHalfHeight);

	HeatLight->SetRelativeLocation(FVector(0.0f, 0.0f, 90.0f));
	HeatLight->SetAttenuationRadius(Size.Size2D());
}

void ARootWeatherHazard::BeginPlay()
{
	Super::BeginPlay();

	FRootWeatherSurfaceSettings HeatSettings;
	HeatSettings.BaseTexture = HeatTexture;
	HeatSettings.Roughness = 0.8f;
	HeatSettings.Glow = 4.0f;
	RootWeatherSurface::ApplyMaterial(Surface, SurfaceMaterial, HeatSettings);
	Embers->SpawnParticles();

	if (ARootGameState* RootGameState = GetWorld()->GetGameState<ARootGameState>())
	{
		RootGameState->OnWeatherChanged.AddDynamic(this, &ARootWeatherHazard::HandleWeatherChanged);
		HandleWeatherChanged(RootGameState->GetCurrentWeather());
	}
}

void ARootWeatherHazard::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	Embers->Advance(DeltaTime);
}

void ARootWeatherHazard::HandleWeatherChanged(URootWeatherData* NewWeather)
{
	const bool bActive = ActiveWeather && ActiveWeather == NewWeather;
	SetActorHiddenInGame(!bActive);
	SetActorEnableCollision(bActive);
	SetActorTickEnabled(bActive);
	HeatLight->SetVisibility(bActive);

	if (bActive)
	{
		GetWorldTimerManager().SetTimer(DamageTimerHandle, this, &ARootWeatherHazard::DamagePlayers, 1.0f, true);
	}
	else
	{
		GetWorldTimerManager().ClearTimer(DamageTimerHandle);
	}
}

void ARootWeatherHazard::DamagePlayers()
{
	TArray<AActor*> OverlappingPawns;
	DamageArea->GetOverlappingActors(OverlappingPawns, APawn::StaticClass());

	for (AActor* Actor : OverlappingPawns)
	{
		if (CastChecked<APawn>(Actor)->IsPlayerControlled() && !ARootPet::IsCooled(*Actor))
		{
			UGameplayStatics::ApplyDamage(Actor, DamagePerSecond, nullptr, this, nullptr);
		}
	}
}
