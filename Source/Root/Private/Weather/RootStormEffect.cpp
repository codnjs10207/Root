#include "Weather/RootStormEffect.h"

#include "Camera/PlayerCameraManager.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/SceneComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundBase.h"

ARootStormEffect::ARootStormEffect()
{
	PrimaryActorTick.bCanEverTick = true;

	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	SetRootComponent(SceneRoot);

	// 하늘의 태양과 겹치지 않도록 대기 효과에서 제외
	LightningLight = CreateDefaultSubobject<UDirectionalLightComponent>(TEXT("LightningLight"));
	LightningLight->SetupAttachment(SceneRoot);
	LightningLight->SetMobility(EComponentMobility::Movable);
	LightningLight->SetRelativeRotation(FRotator(-60.0f, 30.0f, 0.0f));
	LightningLight->SetIntensity(0.0f);
	LightningLight->SetLightColor(FLinearColor(0.7f, 0.8f, 1.0f));
	LightningLight->SetCastShadows(false);
	LightningLight->bAtmosphereSunLight = false;
}

void ARootStormEffect::BeginPlay()
{
	Super::BeginPlay();

	ScheduleLightning();
}

void ARootStormEffect::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	FollowCamera();

	if (FlashTimeLeft > 0.0f)
	{
		FlashTimeLeft = FMath::Max(FlashTimeLeft - DeltaTime, 0.0f);
		LightningLight->SetIntensity(FlashIntensity * FlashTimeLeft / FlashDuration);
		return;
	}

	TimeUntilLightning -= DeltaTime;
	if (TimeUntilLightning <= 0.0f)
	{
		StartFlash();
	}
}

void ARootStormEffect::FollowCamera()
{
	if (const APlayerCameraManager* CameraManager = UGameplayStatics::GetPlayerCameraManager(this, 0))
	{
		SetActorLocation(CameraManager->GetCameraLocation());
	}
}

void ARootStormEffect::ScheduleLightning()
{
	TimeUntilLightning = FMath::FRandRange(MinLightningInterval, FMath::Max(MinLightningInterval, MaxLightningInterval));
}

void ARootStormEffect::StartFlash()
{
	FlashTimeLeft = FlashDuration;
	ScheduleLightning();

	if (ThunderSound)
	{
		UGameplayStatics::PlaySound2D(this, ThunderSound);
	}
}
