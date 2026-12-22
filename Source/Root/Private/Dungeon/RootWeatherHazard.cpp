#include "Dungeon/RootWeatherHazard.h"

#include "Components/BoxComponent.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Core/RootGameState.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "Kismet/GameplayStatics.h"
#include "TimerManager.h"
#include "UObject/ConstructorHelpers.h"
#include "Weather/RootWeatherData.h"

ARootWeatherHazard::ARootWeatherHazard()
{
	PrimaryActorTick.bCanEverTick = false;

	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	SetRootComponent(SceneRoot);

	DamageArea = CreateDefaultSubobject<UBoxComponent>(TEXT("DamageArea"));
	DamageArea->SetupAttachment(SceneRoot);
	DamageArea->SetCollisionProfileName(TEXT("OverlapAllDynamic"));

	static ConstructorHelpers::FObjectFinder<UStaticMesh> PlaneMesh(TEXT("/Engine/BasicShapes/Plane.Plane"));
	Surface = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Surface"));
	Surface->SetupAttachment(SceneRoot);
	Surface->SetStaticMesh(PlaneMesh.Object);
	Surface->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Surface->SetCastShadow(false);
}

void ARootWeatherHazard::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);

	DamageArea->SetBoxExtent(Size * 0.5f);
	DamageArea->SetRelativeLocation(FVector(0.0f, 0.0f, Size.Z * 0.5f));
	Surface->SetRelativeScale3D(FVector(Size.X / 100.0f, Size.Y / 100.0f, 1.0f));
	Surface->SetRelativeLocation(FVector(0.0f, 0.0f, Size.Z));
}

void ARootWeatherHazard::BeginPlay()
{
	Super::BeginPlay();

	if (ARootGameState* RootGameState = GetWorld()->GetGameState<ARootGameState>())
	{
		RootGameState->OnWeatherChanged.AddDynamic(this, &ARootWeatherHazard::HandleWeatherChanged);
		HandleWeatherChanged(RootGameState->GetCurrentWeather());
	}
}

void ARootWeatherHazard::HandleWeatherChanged(URootWeatherData* NewWeather)
{
	const bool bActive = ActiveWeather && ActiveWeather == NewWeather;
	SetActorHiddenInGame(!bActive);
	SetActorEnableCollision(bActive);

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
		if (CastChecked<APawn>(Actor)->IsPlayerControlled())
		{
			UGameplayStatics::ApplyDamage(Actor, DamagePerSecond, nullptr, this, nullptr);
		}
	}
}
