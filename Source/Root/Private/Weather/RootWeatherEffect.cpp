#include "Weather/RootWeatherEffect.h"

#include "Camera/PlayerCameraManager.h"
#include "CollisionQueryParams.h"
#include "Components/SceneComponent.h"
#include "Core/RootGameState.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "Kismet/GameplayStatics.h"
#include "Weather/RootWeatherParticleComponent.h"

namespace
{
	// 머리 위 이 높이 안에 막힌 것이 있으면 실내로 봄
	constexpr float RootRoofCheckHeight = 3000.0f;
}

ARootWeatherEffect::ARootWeatherEffect()
{
	PrimaryActorTick.bCanEverTick = true;

	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	SetRootComponent(SceneRoot);

	Particles = CreateDefaultSubobject<URootWeatherParticleComponent>(TEXT("Particles"));
	Particles->SetupAttachment(SceneRoot);

	DetailParticles = CreateDefaultSubobject<URootWeatherParticleComponent>(TEXT("DetailParticles"));
	DetailParticles->SetupAttachment(SceneRoot);
}

void ARootWeatherEffect::BeginPlay()
{
	Super::BeginPlay();

	Particles->SpawnParticles();
	DetailParticles->SpawnParticles();
}

void ARootWeatherEffect::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	const APlayerCameraManager* CameraManager = UGameplayStatics::GetPlayerCameraManager(this, 0);
	if (!CameraManager)
	{
		return;
	}

	const FVector CameraLocation = CameraManager->GetCameraLocation();
	SetActorLocation(PhotoCenter.Get(CameraLocation));

	bUnderRoof = HasRoofAbove(CameraLocation);
	Particles->SetVisibility(!bUnderRoof);
	DetailParticles->SetVisibility(!bUnderRoof);
	if (!bUnderRoof)
	{
		Particles->Advance(DeltaTime);
		DetailParticles->Advance(DeltaTime);
	}
}

void ARootWeatherEffect::EnterPhoto(bool bNight)
{
	bInPhoto = true;
	bPhotoNight = bNight;
	SetTickableWhenPaused(true);
}

void ARootWeatherEffect::LeavePhoto()
{
	bInPhoto = false;
	SetTickableWhenPaused(false);
	SetPhotoArea({}, 1.0);
}

void ARootWeatherEffect::SetPhotoArea(const TOptional<FVector>& Center, double Spread)
{
	PhotoCenter = Center;
	Particles->SetSpread(Spread);
	DetailParticles->SetSpread(Spread);
}

bool ARootWeatherEffect::IsNightShown() const
{
	if (bInPhoto)
	{
		return bPhotoNight;
	}
	const ARootGameState* RootGameState = GetWorld()->GetGameState<ARootGameState>();
	return RootGameState && RootGameState->IsNight();
}

bool ARootWeatherEffect::HasRoofAbove(const FVector& Location) const
{
	const FCollisionQueryParams QueryParams(
		SCENE_QUERY_STAT(RootRoof), false, UGameplayStatics::GetPlayerPawn(this, 0));
	return GetWorld()->LineTraceTestByChannel(
		Location, Location + FVector(0.0f, 0.0f, RootRoofCheckHeight), ECC_Visibility, QueryParams);
}
