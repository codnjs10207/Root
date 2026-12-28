#include "Weather/RootStormEffect.h"

#include "Audio/RootAudioSubsystem.h"
#include "Camera/PlayerCameraManager.h"
#include "CollisionQueryParams.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/HitResult.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "UObject/ConstructorHelpers.h"
#include "Weather/RootWeatherParticleComponent.h"

ARootStormEffect::ARootStormEffect()
{
	static ConstructorHelpers::FObjectFinder<UStaticMesh> RainMesh(TEXT("/Game/Root/Art/Weather/SM_Weather_Rain.SM_Weather_Rain"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> SplashMesh(TEXT("/Game/Root/Art/Weather/SM_Weather_Splash.SM_Weather_Splash"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> BoltMesh(TEXT("/Game/Root/Art/Weather/SM_Weather_Bolt.SM_Weather_Bolt"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> MaterialFinder(TEXT("/Game/Root/Art/Weather/M_WeatherParticle.M_WeatherParticle"));
	BoltMaterial = MaterialFinder.Object;

	Particles->SetStaticMesh(RainMesh.Object);
	FRootWeatherParticleSettings& Rain = Particles->Settings;
	Rain.Count = 900;
	Rain.Velocity = FVector(260.0f, 90.0f, -2200.0f);
	Rain.Scale = FVector(0.7f, 0.7f, 0.9f);
	Rain.AlignAxis = FVector::UpVector;
	Rain.ThinDistance = 380.0f;
	Rain.HideDistance = 100.0f;
	Rain.Color = FLinearColor(0.62f, 0.76f, 0.92f);
	Rain.Glow = 0.8f;
	Rain.Opacity = 0.3f;

	// 자리와 크기는 UpdateSplashes에서 월드 좌표로 정함
	Splashes = CreateDefaultSubobject<URootWeatherParticleComponent>(TEXT("Splashes"));
	Splashes->SetupAttachment(SceneRoot);
	Splashes->SetUsingAbsoluteLocation(true);
	Splashes->SetUsingAbsoluteRotation(true);
	Splashes->SetUsingAbsoluteScale(true);
	Splashes->SetStaticMesh(SplashMesh.Object);
	Splashes->Settings.Count = 90;
	Splashes->Settings.Color = FLinearColor(0.62f, 0.76f, 0.92f);
	Splashes->Settings.Glow = 0.8f;
	Splashes->Settings.Opacity = 0.4f;

	Bolt = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Bolt"));
	Bolt->SetupAttachment(SceneRoot);
	Bolt->SetUsingAbsoluteLocation(true);
	Bolt->SetUsingAbsoluteRotation(true);
	Bolt->SetStaticMesh(BoltMesh.Object);
	Bolt->SetCollisionProfileName(TEXT("NoCollision"));
	Bolt->SetCastShadow(false);
	Bolt->SetVisibility(false);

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

	if (UMaterialInstanceDynamic* Material = Bolt->CreateDynamicMaterialInstance(0, BoltMaterial))
	{
		Material->SetVectorParameterValue(TEXT("Color"), FLinearColor(0.7f, 0.82f, 1.0f));
		Material->SetScalarParameterValue(TEXT("Glow"), 6.0f);
		Material->SetScalarParameterValue(TEXT("Opacity"), 1.0f);
	}

	Splashes->SpawnParticles();
	const int32 SplashCount = Splashes->GetInstanceCount();
	SplashTransforms.Init(FTransform(FQuat::Identity, FVector::ZeroVector, FVector::ZeroVector), SplashCount);
	SplashSizes.Init(0.0f, SplashCount);
	for (int32 Index = 0; Index < SplashCount; ++Index)
	{
		// 한꺼번에 튀지 않도록 시작 시간을 흩음
		SplashTimes.Add(FMath::FRandRange(0.0f, SplashDuration));
	}

	ScheduleLightning();
}

void ARootStormEffect::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	Splashes->SetVisibility(!IsUnderRoof());
	if (!IsUnderRoof())
	{
		UpdateSplashes(DeltaTime);
	}

	if (FlashTimeLeft > 0.0f)
	{
		UpdateFlash(DeltaTime);
		return;
	}

	TimeUntilLightning -= DeltaTime;
	if (TimeUntilLightning <= 0.0f)
	{
		StartFlash();
	}
}

void ARootStormEffect::UpdateFlash(float DeltaTime)
{
	FlashTimeLeft = FMath::Max(FlashTimeLeft - DeltaTime, 0.0f);

	// 한 번 어두워졌다가 다시 번쩍이며 사라짐
	const float Remaining = FlashTimeLeft / FlashDuration;
	const float Brightness = IsUnderRoof() ? 0.0f : Remaining * FMath::Abs(FMath::Cos(Remaining * UE_PI * 1.5f));
	LightningLight->SetIntensity(FlashIntensity * Brightness);
	Bolt->SetVisibility(Brightness > 0.05f);
}

void ARootStormEffect::UpdateSplashes(float DeltaTime)
{
	if (SplashTransforms.IsEmpty())
	{
		return;
	}

	for (int32 Index = 0; Index < SplashTransforms.Num(); ++Index)
	{
		SplashTimes[Index] += DeltaTime;
		if (SplashTimes[Index] >= SplashDuration)
		{
			RestartSplash(Index);
		}

		// 작은 점에서 시작해 고리가 퍼지고, 물방울은 튀어 올랐다가 가라앉음
		const float Progress = FMath::Clamp(SplashTimes[Index] / SplashDuration, 0.0f, 1.0f);
		const float Width = SplashSizes[Index] * FMath::Sqrt(Progress);
		const float Height = SplashSizes[Index] * FMath::Sin(Progress * UE_PI);
		SplashTransforms[Index].SetScale3D(FVector(Width, Width, Height));
	}
	Splashes->BatchUpdateInstancesTransforms(0, SplashTransforms, true, true, true);
}

void ARootStormEffect::RestartSplash(int32 Index)
{
	SplashTimes[Index] = 0.0f;
	SplashSizes[Index] = 0.0f;

	const APawn* Pawn = UGameplayStatics::GetPlayerPawn(this, 0);
	if (!Pawn)
	{
		return;
	}

	const FVector Location = Pawn->GetActorLocation() + FVector(FMath::RandPointInCircle(SplashAreaRadius), 0.0f);
	FHitResult Hit;
	const FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(RootSplash), false, Pawn);
	if (GetWorld()->LineTraceSingleByChannel(
		Hit, Location + FVector(0.0f, 0.0f, 600.0f), Location - FVector(0.0f, 0.0f, 600.0f), ECC_Visibility, QueryParams))
	{
		SplashSizes[Index] = FMath::FRandRange(0.12f, 0.26f);
		SplashTransforms[Index].SetLocation(Hit.ImpactPoint + FVector(0.0f, 0.0f, 0.8f));
		SplashTransforms[Index].SetRotation(FQuat(FVector::UpVector, FMath::FRandRange(0.0f, UE_TWO_PI)));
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

	// 플레이어가 볼 수 있도록 카메라 앞쪽의 먼 하늘에 떨어뜨림
	if (const APlayerCameraManager* CameraManager = UGameplayStatics::GetPlayerCameraManager(this, 0))
	{
		const FRotator Facing(0.0f, CameraManager->GetCameraRotation().Yaw + FMath::FRandRange(-45.0f, 45.0f), 0.0f);
		const FVector Location = CameraManager->GetCameraLocation() + Facing.Vector() * FMath::FRandRange(7000.0f, 11000.0f);
		Bolt->SetWorldLocationAndRotation(Location - FVector(0.0f, 0.0f, 1500.0f), Facing);
		Bolt->SetWorldScale3D(FVector(1.0f, FMath::RandBool() ? 1.0f : -1.0f, 1.0f));
	}

	// 던전 안에서는 멀리서 울리는 정도로만 들림
	URootAudioSubsystem::Play(this, ERootSound::Thunder, IsUnderRoof() ? 0.25f : 0.8f, 0.08f);
}
