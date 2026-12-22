#include "Weather/RootStormEffect.h"

#include "Components/DirectionalLightComponent.h"
#include "Components/SceneComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundBase.h"

ARootStormEffect::ARootStormEffect()
{
	// 세로로 길게 늘인 빗줄기
	ParticleCount = 500;
	ParticleVelocity = FVector(0.0f, 0.0f, -1800.0f);
	ParticleScale = FVector(0.012f, 0.012f, 0.6f);
	ParticleColor = FLinearColor(0.35f, 0.45f, 0.6f);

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
