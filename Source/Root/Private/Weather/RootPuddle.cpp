#include "Weather/RootPuddle.h"

#include "Components/SceneComponent.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Core/RootGameState.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Player/RootCharacter.h"
#include "UObject/ConstructorHelpers.h"
#include "Weather/RootWeatherData.h"

ARootPuddle::ARootPuddle()
{
	PrimaryActorTick.bCanEverTick = false;

	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	SetRootComponent(SceneRoot);

	SlowArea = CreateDefaultSubobject<USphereComponent>(TEXT("SlowArea"));
	SlowArea->SetupAttachment(SceneRoot);
	SlowArea->SetCollisionProfileName(TEXT("OverlapAllDynamic"));

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CylinderMesh(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	Surface = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Surface"));
	Surface->SetupAttachment(SceneRoot);
	Surface->SetStaticMesh(CylinderMesh.Object);
	Surface->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Surface->SetCastShadow(false);
}

void ARootPuddle::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);

	// 지름 100cm 원기둥을 두께 2cm의 원판으로 사용
	SlowArea->SetSphereRadius(Radius);
	Surface->SetRelativeScale3D(FVector(Radius / 50.0f, Radius / 50.0f, 0.02f));
	Surface->SetRelativeLocation(FVector(0.0f, 0.0f, 1.0f));
}

void ARootPuddle::BeginPlay()
{
	Super::BeginPlay();

	if (UMaterialInstanceDynamic* Material = Surface->CreateDynamicMaterialInstance(0))
	{
		Material->SetVectorParameterValue(TEXT("Color"), SurfaceColor);
	}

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
