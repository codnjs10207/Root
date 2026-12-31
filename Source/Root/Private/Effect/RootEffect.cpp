#include "Effect/RootEffect.h"

#include "CollisionQueryParams.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Effect/RootEmitterComponent.h"
#include "Effect/RootRibbonComponent.h"
#include "Engine/HitResult.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Player/RootCharacter.h"
#include "Player/RootViewComponent.h"
#include "TimerManager.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	// 펫을 감싸고 올라가는 빛줄기의 수, 점의 수, 높이, 반지름, 도는 횟수
	constexpr int32 RootRibbonCount = 3;
	constexpr int32 RootRibbonPoints = 48;
	constexpr float RootRibbonHeight = 100.0f;
	constexpr float RootRibbonRadius = 58.0f;
	constexpr float RootRibbonTurns = 1.5f;
	constexpr float RootRibbonWidth = 10.0f;

	// 꼬리까지 다 오르는 시간(초)과, 전체 길이에 견준 꼬리의 길이
	constexpr float RootRibbonRiseTime = 1.6f;
	constexpr float RootRibbonTail = 0.85f;

	const FLinearColor RootEvolveColor(1.0f, 0.50f, 0.16f);
	const FLinearColor RootRibbonColor(1.0f, 0.38f, 0.08f);

	const FRotator RootUpward(90.0f, 0.0f, 0.0f);

	// 1인칭에서는 눈에서 이보다 가까운 빛을 약하게 함. 벽에 붙어 쏘면 화면이 하얗게 뜸
	constexpr double RootFullLightDistance = 350.0;

	// 타격으로 게임이 멈춘 동안에도 이펙트는 이 속도로 움직임
	constexpr float RootFrozenGameSpeed = 0.4f;
	constexpr float RootFrozenEffectSpeed = 0.42f;

	// 튀는 조각이 닿을 바닥을 찾는 거리
	constexpr double RootFloorSearchDistance = 400.0;
	constexpr float RootDefaultFloorDepth = 60.0f;

	// 충격파가 다 퍼졌을 때의 반지름(cm)과, 고리 그림 안에서 고리가 있는 자리
	constexpr float RootShockwaveRadius = 520.0f;
	constexpr float RootShockSpriteRadius = 0.78f;

	const FLinearColor RootFlashColor(1.0f, 0.60f, 0.26f);
	const FLinearColor RootFrostColor(0.30f, 0.75f, 1.0f);
	const FLinearColor RootDustColor(0.42f, 0.37f, 0.31f);
	// 폭발의 그을음. 햇빛을 받아도 하얗게 뜨지 않도록 어두움
	const FLinearColor RootSootColor(0.03f, 0.027f, 0.025f);
	const FLinearColor RootSootDustColor(0.17f, 0.145f, 0.12f);
	const FLinearColor RootSmokeColor(0.21f, 0.19f, 0.18f);

	void ShowOverlay(AActor& Actor, UMaterialInstanceDynamic& Material, float Duration)
	{
		TInlineComponentArray<UMeshComponent*> OverlayMeshes(&Actor);
		for (UMeshComponent* Mesh : OverlayMeshes)
		{
			if (!Mesh->IsA<UInstancedStaticMeshComponent>())
			{
				Mesh->SetOverlayMaterial(&Material);
			}
		}

		FTimerHandle ClearTimer;
		Actor.GetWorldTimerManager().SetTimer(ClearTimer, FTimerDelegate::CreateWeakLambda(&Actor,
			[&Actor, WeakMaterial = TWeakObjectPtr<UMaterialInstanceDynamic>(&Material)]()
		{
			// 그사이 다른 색으로 다시 빛나기 시작했으면 그 색은 그대로 둠
			TInlineComponentArray<UMeshComponent*> Meshes(&Actor);
			for (UMeshComponent* Mesh : Meshes)
			{
				if (WeakMaterial.IsValid() && Mesh->GetOverlayMaterial() == WeakMaterial.Get())
				{
					Mesh->SetOverlayMaterial(nullptr);
				}
			}
		}), Duration, false);
	}
}

ARootEffect::ARootEffect()
{
	PrimaryActorTick.bCanEverTick = true;

	static ConstructorHelpers::FObjectFinder<UStaticMesh> GearMesh(TEXT("/Game/Root/Art/Effect/SM_Fx_Gear.SM_Fx_Gear"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> SphereMesh(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> MetalFinder(TEXT("/Game/Root/Art/Effect/M_Fx_Metal.M_Fx_Metal"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> OverlayFinder(TEXT("/Game/Root/Art/Materials/M_BuildOverlay.M_BuildOverlay"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> EvolveFinder(TEXT("/Game/Root/Art/Effect/M_Fx_Evolve.M_Fx_Evolve"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> OilFinder(TEXT("/Game/Root/Art/Effect/M_Oil.M_Oil"));
	OilMaterial = OilFinder.Object;
	OverlayMaterial = OverlayFinder.Object;
	EvolveMaterial = EvolveFinder.Object;

	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot")));

	const auto CreateEmitter = [this](const TCHAR* Name, UStaticMesh* Mesh)
	{
		URootEmitterComponent* Emitter = CreateDefaultSubobject<URootEmitterComponent>(Name);
		Emitter->SetupAttachment(RootComponent);
		Emitter->SetStaticMesh(Mesh);
		Emitter->Settings.Count = 0;
		return Emitter;
	};
	Pieces = CreateEmitter(TEXT("Pieces"), GearMesh.Object);
	Pieces->Settings.Material = MetalFinder.Object;
	Pieces->Settings.SpinSpeed = 540.0f;
	Drops = CreateEmitter(TEXT("Drops"), SphereMesh.Object);
	Drops->Settings.Material = OilMaterial;

	Light = CreateDefaultSubobject<UPointLightComponent>(TEXT("Light"));
	Light->SetupAttachment(RootComponent);
	Light->SetRelativeLocation(FVector(0.0f, 0.0f, 40.0f));
	Light->SetIntensityUnits(ELightUnits::Candelas);
	Light->SetAttenuationRadius(600.0f);

	// 매끈한 바닥에 비친 빛이 하얀 얼룩으로 뜨지 않게 함
	Light->SetSpecularScale(0.1f);
	Light->SetCastShadows(false);
	Light->SetVisibility(false);
}

void ARootEffect::Spawn(const UObject* Source, ERootEffect Effect, const FVector& Location, const FRotator& Rotation, const FLinearColor& Tint)
{
	UWorld* World = Source ? Source->GetWorld() : nullptr;
	if (!World)
	{
		return;
	}

	const FTransform Transform(Rotation, Location);
	if (ARootEffect* EffectActor = World->SpawnActorDeferred<ARootEffect>(StaticClass(), Transform, nullptr, nullptr,
		ESpawnActorCollisionHandlingMethod::AlwaysSpawn))
	{
		EffectActor->Configure(Effect, Tint);
		EffectActor->FinishSpawning(Transform);
	}
}

float ARootEffect::GetVisualSpeed(const AActor& Actor)
{
	// 속도를 바꾼 프레임의 시간은 아직 예전 속도이므로, 정해 둔 배율이 아니라 이번 프레임에 실제로 흐른 비율을 씀
	const UWorld* World = Actor.GetWorld();
	const float GameSpeed = World->GetDeltaSeconds() / FMath::Max(World->DeltaRealTimeSeconds, UE_SMALL_NUMBER);
	return GameSpeed < RootFrozenGameSpeed ? RootFrozenEffectSpeed / FMath::Max(GameSpeed, UE_KINDA_SMALL_NUMBER) : 1.0f;
}

void ARootEffect::Flash(AActor& Actor, const FLinearColor& FlashColor, float Opacity, float FlashDuration)
{
	if (UMaterialInstanceDynamic* Material = UMaterialInstanceDynamic::Create(GetDefault<ARootEffect>()->OverlayMaterial, &Actor))
	{
		Material->SetVectorParameterValue(TEXT("Color"), FlashColor);
		Material->SetScalarParameterValue(TEXT("Opacity"), Opacity);
		ShowOverlay(Actor, *Material, FlashDuration);
	}
}

void ARootEffect::Envelop(AActor& Actor)
{
	if (UMaterialInstanceDynamic* Material = UMaterialInstanceDynamic::Create(GetDefault<ARootEffect>()->EvolveMaterial, &Actor))
	{
		// 덮이고 걷히는 것은 재질이 시간을 보고 스스로 함
		Material->SetVectorParameterValue(TEXT("Color"), RootEvolveColor);
		Material->SetScalarParameterValue(TEXT("StartTime"), static_cast<float>(Actor.GetWorld()->GetTimeSeconds()));
		Material->SetScalarParameterValue(TEXT("ChangeTime"), EvolveChangeTime);
		Material->SetScalarParameterValue(TEXT("EndTime"), EvolveFlashTime);
		ShowOverlay(Actor, *Material, EvolveFlashTime);
	}
}

FRootSpriteLayer& ARootEffect::AddLayer(ERootSprite Sprite, int32 Count)
{
	FRootSpriteLayer& Layer = Layers.AddDefaulted_GetRef();
	Layer.Sprite = Sprite;
	Layer.Count = Count;
	return Layer;
}

FRootSpriteLayer& ARootEffect::AddDust(int32 Count, float Speed, float Life, float Size, float Opacity)
{
	FRootSpriteLayer& Dust = AddLayer(ERootSprite::Dust, Count);
	Dust.Color = RootDustColor;
	Dust.Speed = FVector2f(Speed * 0.35f, Speed);
	Dust.Life = FVector2f(Life * 0.7f, Life);
	Dust.Size = FVector2f(Size * 0.65f, Size);
	Dust.Grow = FVector2f(0.6f, 1.4f);
	Dust.Drag = 3.2f;
	Dust.Gravity = -10.0f;
	Dust.Strength = Opacity;
	Dust.FadePower = 0.8f;
	return Dust;
}

void ARootEffect::AddFlash(const FVector& Location, float Size, float Brightness, float Life)
{
	FRootSpriteLayer& Flash = AddLayer(ERootSprite::Flash, 1);
	Flash.Origin = Location;
	Flash.Color = RootFlashColor;
	Flash.Size = FVector2f(Size);
	Flash.Grow = FVector2f(0.75f, 1.5f);
	Flash.Life = FVector2f(Life);
	Flash.Strength = Brightness;
	Flash.FadePower = 1.6f;

	FRootSpriteLayer& Glow = AddLayer(ERootSprite::Glow, 1);
	Glow.Origin = Location;
	Glow.Color = RootFlashColor;
	Glow.Size = FVector2f(Size * 0.8f);
	Glow.Grow = FVector2f(1.0f, 2.0f);
	Glow.Life = FVector2f(Life);
	Glow.Strength = Brightness * 0.12f;
	Glow.FadePower = 2.0f;
}

void ARootEffect::Configure(ERootEffect Effect, const FLinearColor& Tint)
{
	FRootEmitterSettings& Piece = Pieces->Settings;
	Piece.Color = FLinearColor(0.50f, 0.32f, 0.10f);

	switch (Effect)
	{
	case ERootEffect::Hit:
	{
		Color = RootFlashColor;
		Duration = 0.18f;
		LightIntensity = 3.0f;
		AddFlash(FVector::ZeroVector, 54.0f, 1.2f, 0.10f);

		// 때린 쪽으로 쏟아지는 불티와, 사방으로 튀는 짧은 불티
		FRootSpriteLayer& Main = AddLayer(ERootSprite::Spark, 58);
		Main.Direction = FVector(0.6, 0.0, 0.8);
		Main.Cone = 50.0f;
		Main.Speed = FVector2f(250.0f, 950.0f);
		Main.Life = FVector2f(0.12f, 0.50f);
		Main.Size = FVector2f(0.45f, 0.95f);
		Main.Grow = FVector2f(1.0f, 0.45f);
		Main.Drag = 5.0f;
		Main.Gravity = 700.0f;
		Main.StretchTime = 0.026f;
		Main.Strength = 5.0f;
		Main.FadePower = 0.9f;
		Main.Heat = 0.55f;
		Main.Cooling = 0.9f;
		Main.bBounce = true;

		FRootSpriteLayer& Wide = AddLayer(ERootSprite::Spark, 26);
		Wide.Cone = 100.0f;
		Wide.Speed = FVector2f(100.0f, 500.0f);
		Wide.Life = FVector2f(0.10f, 0.32f);
		Wide.Size = FVector2f(0.3f, 0.5f);
		Wide.Grow = FVector2f(1.0f, 0.45f);
		Wide.Drag = 6.0f;
		Wide.Gravity = 600.0f;
		Wide.StretchTime = 0.018f;
		Wide.Strength = 5.0f;
		Wide.Heat = 0.55f;
		Wide.bBounce = true;

		FRootSpriteLayer& Embers = AddLayer(ERootSprite::Spark, 16);
		Embers.Direction = FVector(1.0, 0.0, 0.6);
		Embers.Cone = 70.0f;
		Embers.Speed = FVector2f(50.0f, 220.0f);
		Embers.Life = FVector2f(0.5f, 1.05f);
		Embers.Size = FVector2f(0.3f, 0.5f);
		Embers.Drag = 2.5f;
		Embers.Gravity = 60.0f;
		Embers.StretchTime = 0.012f;
		Embers.Drift = 5.0f;
		Embers.Strength = 3.0f;
		Embers.Heat = 0.67f;
		Embers.bTwinkle = true;

		FRootSpriteLayer& Haze = AddLayer(ERootSprite::Smoke, 6);
		Haze.Direction = FVector::ForwardVector;
		Haze.Cone = 55.0f;
		Haze.Scatter = 8.0f;
		Haze.Color = RootSmokeColor;
		Haze.Speed = FVector2f(40.0f, 150.0f);
		Haze.Life = FVector2f(0.40f, 0.70f);
		Haze.Size = FVector2f(30.0f, 56.0f);
		Haze.Grow = FVector2f(0.6f, 1.3f);
		Haze.Drag = 4.0f;
		Haze.Gravity = -20.0f;
		Haze.Strength = 0.12f;
		Haze.FadePower = 0.7f;
		break;
	}

	case ERootEffect::Frost:
	{
		Color = RootFrostColor;
		Duration = 0.4f;
		LightIntensity = 8.0f;

		FRootSpriteLayer& Mist = AddLayer(ERootSprite::Smoke, 7);
		Mist.Direction = FVector::ForwardVector;
		Mist.Cone = 60.0f;
		Mist.Scatter = 8.0f;
		Mist.Color = FLinearColor(0.42f, 0.58f, 0.68f);
		Mist.Speed = FVector2f(40.0f, 150.0f);
		Mist.Life = FVector2f(0.45f, 0.80f);
		Mist.Size = FVector2f(34.0f, 62.0f);
		Mist.Grow = FVector2f(0.6f, 1.3f);
		Mist.Drag = 4.0f;
		Mist.Gravity = -20.0f;
		Mist.Strength = 0.30f;
		Mist.FadePower = 0.7f;

		// 짧고 굵은 얼음 조각이 무겁게 떨어짐
		FRootSpriteLayer& Shards = AddLayer(ERootSprite::Glow, 14);
		Shards.Direction = FVector::ForwardVector;
		Shards.Cone = 60.0f;
		Shards.Color = FLinearColor(0.55f, 0.85f, 1.0f);
		Shards.Speed = FVector2f(150.0f, 450.0f);
		Shards.Life = FVector2f(0.35f, 0.70f);
		Shards.Size = FVector2f(1.2f, 2.6f);
		Shards.Drag = 1.5f;
		Shards.Gravity = 980.0f;
		Shards.StretchTime = 0.012f;
		Shards.Strength = 2.2f;
		Shards.bBounce = true;
		Shards.bTwinkle = true;
		break;
	}

	case ERootEffect::Muzzle:
	{
		Color = RootFlashColor;
		Duration = 0.10f;
		LightIntensity = 14.0f;
		AddFlash(FVector(3.0, 0.0, 0.0), 36.0f, 6.0f, 0.075f);

		FRootSpriteLayer& Tongue = AddLayer(ERootSprite::Fire, 4);
		Tongue.Direction = FVector::ForwardVector;
		Tongue.Cone = 10.0f;
		Tongue.Color = RootSmokeColor;
		Tongue.Speed = FVector2f(120.0f, 360.0f);
		Tongue.Life = FVector2f(0.07f, 0.11f);
		Tongue.Size = FVector2f(16.0f, 26.0f);
		Tongue.Grow = FVector2f(0.7f, 1.3f);
		Tongue.Drag = 9.0f;
		Tongue.Heat = 1.0f;
		Tongue.Cooling = 0.7f;
		Tongue.FadePower = 0.6f;

		FRootSpriteLayer& Sparks = AddLayer(ERootSprite::Spark, 30);
		Sparks.Direction = FVector::ForwardVector;
		Sparks.Cone = 24.0f;
		Sparks.Speed = FVector2f(300.0f, 1200.0f);
		Sparks.Life = FVector2f(0.08f, 0.26f);
		Sparks.Size = FVector2f(0.14f, 0.28f);
		Sparks.Grow = FVector2f(1.0f, 0.5f);
		Sparks.Drag = 7.0f;
		Sparks.Gravity = 300.0f;
		Sparks.StretchTime = 0.014f;
		Sparks.Strength = 9.0f;
		Sparks.Heat = 1.0f;

		FRootSpriteLayer& Smoke = AddLayer(ERootSprite::Smoke, 8);
		Smoke.Direction = FVector::ForwardVector;
		Smoke.Cone = 30.0f;
		Smoke.Scatter = 2.0f;
		Smoke.Color = FLinearColor(0.40f, 0.38f, 0.36f);
		Smoke.Speed = FVector2f(50.0f, 170.0f);
		Smoke.Life = FVector2f(0.45f, 0.95f);
		Smoke.Size = FVector2f(9.0f, 20.0f);
		Smoke.Grow = FVector2f(0.5f, 1.4f);
		Smoke.Drag = 4.5f;
		Smoke.Gravity = -35.0f;
		Smoke.Strength = 0.34f;
		Smoke.FadePower = 0.9f;
		break;
	}

	case ERootEffect::Break:
	{
		Color = FLinearColor(1.0f, 0.50f, 0.18f);
		Duration = 0.45f;
		LightIntensity = 8.0f;
		AddFlash(FVector::ZeroVector, 130.0f, 0.5f, 0.10f);

		FRootSpriteLayer& Pressure = AddLayer(ERootSprite::Warp, 1);
		Pressure.Size = FVector2f(50.0f);
		Pressure.Grow = FVector2f(1.0f, 8.5f);
		Pressure.Life = FVector2f(0.22f);
		Pressure.FadePower = 1.3f;

		FRootSpriteLayer& Ground = AddDust(22, 690.0f, 1.0f, 70.0f, 0.26f);
		Ground.Color = RootSootDustColor;
		Ground.bOutward = true;
		Ground.Origin = FVector(0.0, 0.0, -30.0);
		Ground.Speed = FVector2f(420.0f, 690.0f);
		Ground.Drag = 6.0f;

		FRootSpriteLayer& Smoke = AddLayer(ERootSprite::Smoke, 13);
		Smoke.Cone = 80.0f;
		Smoke.Scatter = 25.0f;
		Smoke.Color = RootSootColor;
		Smoke.Speed = FVector2f(50.0f, 260.0f);
		Smoke.Life = FVector2f(0.8f, 1.5f);
		Smoke.Size = FVector2f(90.0f, 170.0f);
		Smoke.Grow = FVector2f(0.55f, 1.3f);
		Smoke.Drag = 2.6f;
		Smoke.Gravity = -70.0f;
		Smoke.Strength = 0.72f;
		Smoke.FadePower = 0.75f;

		FRootSpriteLayer& Fire = AddLayer(ERootSprite::Fire, 18);
		Fire.Cone = 95.0f;
		Fire.Scatter = 26.0f;
		Fire.Color = RootSootColor;
		Fire.Speed = FVector2f(40.0f, 170.0f);
		Fire.Life = FVector2f(0.40f, 0.75f);
		Fire.Size = FVector2f(45.0f, 115.0f);
		Fire.Grow = FVector2f(0.6f, 1.3f);
		Fire.Drag = 4.0f;
		Fire.Gravity = -60.0f;
		Fire.FadePower = 0.5f;
		Fire.Heat = 0.8f;
		Fire.Cooling = 0.9f;

		FRootSpriteLayer& Sparks = AddLayer(ERootSprite::Spark, 130);
		Sparks.Cone = 105.0f;
		Sparks.Scatter = 10.0f;
		Sparks.Speed = FVector2f(200.0f, 1050.0f);
		Sparks.Life = FVector2f(0.25f, 1.0f);
		Sparks.Size = FVector2f(0.4f, 0.8f);
		Sparks.Grow = FVector2f(1.0f, 0.5f);
		Sparks.Drag = 3.2f;
		Sparks.Gravity = 980.0f;
		Sparks.StretchTime = 0.026f;
		Sparks.Strength = 5.0f;
		Sparks.Heat = 0.6f;
		Sparks.Cooling = 0.8f;
		Sparks.bBounce = true;

		FRootSpriteLayer& Embers = AddLayer(ERootSprite::Spark, 46);
		Embers.Cone = 80.0f;
		Embers.Scatter = 20.0f;
		Embers.Speed = FVector2f(60.0f, 320.0f);
		Embers.Life = FVector2f(0.7f, 1.6f);
		Embers.Size = FVector2f(0.3f, 0.55f);
		Embers.Drag = 2.2f;
		Embers.Gravity = -35.0f;
		Embers.StretchTime = 0.012f;
		Embers.Drift = 9.0f;
		Embers.Strength = 3.0f;
		Embers.Heat = 0.7f;
		Embers.bTwinkle = true;

		Piece.Count = 17;
		Piece.Nozzles = { FTransform(RootUpward) };
		Piece.MinSpeed = 180.0f;
		Piece.MaxSpeed = 460.0f;
		Piece.YawSpread = 70.0f;
		Piece.PitchSpread = 70.0f;
		Piece.Life = 1.5f;
		Piece.Bounciness = 0.38f;
		Piece.StartScale = Piece.EndScale = FVector(0.13f);
		break;
	}

	case ERootEffect::Water:
	{
		Duration = 1.2f;

		// 줄기가 닿은 자리의 방울은 URootWorkMotionComponent가 따로 튀김
		FRootEmitterSettings& Drop = Drops->Settings;
		Drop.Count = 12;
		Drop.Nozzles = { FTransform(RootUpward, FVector(0.0f, 0.0f, 5.0f)) };
		Drop.MinSpeed = 60.0f;
		Drop.MaxSpeed = 130.0f;
		Drop.YawSpread = 34.0f;
		Drop.PitchSpread = 34.0f;
		Drop.Life = 0.3f;
		Drop.StartScale = FVector(0.007f);
		Drop.EndScale = FVector(0.004f);
		Drop.bStopAtFloor = true;

		FRootSpriteLayer& Motes = AddLayer(ERootSprite::Glow, 22);
		Motes.Origin = FVector(0.0, 0.0, 5.0);
		Motes.Cone = 40.0f;
		Motes.Scatter = 20.0f;
		Motes.Color = FLinearColor(1.0f, 0.58f, 0.18f);
		Motes.Speed = FVector2f(10.0f, 42.0f);
		Motes.Life = FVector2f(0.8f, 1.5f);
		Motes.Size = FVector2f(1.5f, 2.9f);
		Motes.Drag = 1.0f;
		Motes.Gravity = -22.0f;
		Motes.Drift = 4.0f;
		Motes.Strength = 2.6f;
		Motes.bTwinkle = true;
		Motes.Delay = 0.25f;
		break;
	}

	case ERootEffect::Harvest:
	{
		Color = FLinearColor(1.0f, 0.62f, 0.25f);
		Duration = 0.5f;
		LightIntensity = 1.5f;

		FRootSpriteLayer& Wave = AddLayer(ERootSprite::Shock, 1);
		Wave.Origin = FVector(0.0, 0.0, 2.0);
		Wave.Color = FLinearColor(1.0f, 0.60f, 0.22f);
		Wave.Size = FVector2f(116.0f);
		Wave.Grow = FVector2f(0.28f, 1.0f);
		Wave.Life = FVector2f(0.42f);
		Wave.Strength = 0.9f;
		Wave.FadePower = 1.8f;
		Wave.bFlat = true;

		FRootSpriteLayer& Dust = AddDust(12, 100.0f, 0.8f, 40.0f, 0.42f);
		Dust.Origin = FVector(0.0, 0.0, 5.0);
		Dust.Cone = 85.0f;
		Dust.Scatter = 10.0f;

		FRootSpriteLayer& Flash = AddLayer(ERootSprite::Flash, 1);
		Flash.Origin = FVector(0.0, 0.0, 18.0);
		Flash.Color = FLinearColor(1.0f, 0.72f, 0.34f);
		Flash.Size = FVector2f(62.0f);
		Flash.Grow = FVector2f(0.6f, 1.2f);
		Flash.Life = FVector2f(0.16f);
		Flash.Strength = 3.6f;
		Flash.FadePower = 1.6f;

		FRootSpriteLayer& Sparks = AddLayer(ERootSprite::Spark, 26);
		Sparks.Cone = 58.0f;
		Sparks.Scatter = 6.0f;
		Sparks.Speed = FVector2f(140.0f, 340.0f);
		Sparks.Life = FVector2f(0.22f, 0.50f);
		Sparks.Size = FVector2f(0.3f, 0.45f);
		Sparks.Drag = 2.4f;
		Sparks.Gravity = 700.0f;
		Sparks.StretchTime = 0.02f;
		Sparks.Strength = 7.0f;
		Sparks.Heat = 0.8f;

		FRootSpriteLayer& Motes = AddLayer(ERootSprite::Glow, 40);
		Motes.Origin = FVector(0.0, 0.0, 5.0);
		Motes.Cone = 42.0f;
		Motes.Scatter = 17.0f;
		Motes.Color = FLinearColor(1.0f, 0.42f, 0.07f);
		Motes.Speed = FVector2f(70.0f, 260.0f);
		Motes.Life = FVector2f(0.55f, 1.25f);
		Motes.Size = FVector2f(2.2f, 4.4f);
		Motes.Drag = 2.6f;
		Motes.Gravity = -25.0f;
		Motes.Drift = 8.0f;
		Motes.Strength = 2.2f;
		Motes.FadePower = 0.6f;
		Motes.bTwinkle = true;

		Piece.Count = 12;
		Piece.Nozzles = { FTransform(RootUpward, FVector(0.0f, 0.0f, 6.0f)) };
		Piece.MinSpeed = 150.0f;
		Piece.MaxSpeed = 290.0f;
		Piece.YawSpread = 44.0f;
		Piece.PitchSpread = 44.0f;
		Piece.Life = 0.85f;
		Piece.Bounciness = 0.3f;
		Piece.StartScale = Piece.EndScale = FVector(0.045f);
		break;
	}

	case ERootEffect::Evolve:
		ConfigureEvolve();
		break;

	case ERootEffect::LaserMuzzle:
	case ERootEffect::LaserHit:
		ConfigureLaser(Effect == ERootEffect::LaserHit, Tint);
		break;

	case ERootEffect::Landing:
	case ERootEffect::Shockwave:
	{
		const bool bLarge = Effect == ERootEffect::Shockwave;
		Color = FLinearColor(1.0f, 0.36f, 0.10f);
		Duration = bLarge ? 0.55f : 0.7f;
		LightIntensity = bLarge ? 40.0f : 0.0f;

		// 저항을 이기고 퍼지는 거리는 속도 나누기 Drag
		FRootSpriteLayer& Dust = AddDust(bLarge ? 48 : 26, bLarge ? 2000.0f : 520.0f, 1.1f, bLarge ? 130.0f : 62.0f, 0.36f);
		Dust.bOutward = true;
		Dust.Origin = FVector(0.0, 0.0, 10.0);
		Dust.Speed.X = Dust.Speed.Y * (bLarge ? 0.88f : 0.7f);
		Dust.Drag = 4.2f;
		if (bLarge)
		{
			Dust.Color = FLinearColor(0.34f, 0.28f, 0.22f);
			Dust.Count = 90;
			Dust.Speed = FVector2f(1700.0f, 2150.0f);
			Dust.Size = FVector2f(110.0f, 210.0f);
			Dust.Grow.X = 0.4f;
			Dust.Strength = 0.8f;

			// 바닥을 타고 퍼지는 뜨거운 빛과, 같은 자리에서 화면을 밀어내는 압력
			for (const ERootSprite Sprite : { ERootSprite::Shock, ERootSprite::Warp })
			{
				FRootSpriteLayer& Wave = AddLayer(Sprite, 1);
				Wave.Origin = FVector(0.0, 0.0, 4.0);
				Wave.Color = FLinearColor(1.0f, 0.22f, 0.04f);
				Wave.Size = FVector2f(RootShockwaveRadius * 2.0f / RootShockSpriteRadius);
				Wave.Grow = FVector2f(0.08f, 1.0f);
				Wave.Life = FVector2f(Duration);
				Wave.Strength = Sprite == ERootSprite::Shock ? 0.5f : 3.0f;
				Wave.FadePower = 2.0f;
				Wave.bFlat = true;
			}

			// 바닥을 휩쓸고 그을음으로 식는 불길. 서로 겹쳐야 조각나 보이지 않음
			FRootSpriteLayer& Blaze = AddLayer(ERootSprite::Fire, 110);
			Blaze.bOutward = true;
			Blaze.Origin = FVector(0.0, 0.0, 14.0);
			Blaze.Scatter = 12.0f;
			Blaze.Color = RootSootColor;
			Blaze.Speed = FVector2f(1850.0f, 2250.0f);
			Blaze.Life = FVector2f(0.25f, 0.45f);
			Blaze.Size = FVector2f(130.0f, 260.0f);
			Blaze.Strength = 0.55f;
			Blaze.Grow = FVector2f(0.5f, 1.4f);
			Blaze.Drag = 4.2f;
			Blaze.Gravity = -40.0f;
			Blaze.FadePower = 0.6f;
			Blaze.Heat = 0.65f;
			Blaze.Cooling = 1.0f;

			FRootSpriteLayer& Sparks = AddLayer(ERootSprite::Spark, 90);
			Sparks.Cone = 85.0f;
			Sparks.Scatter = 40.0f;
			Sparks.Speed = FVector2f(300.0f, 1300.0f);
			Sparks.Life = FVector2f(0.3f, 0.9f);
			Sparks.Size = FVector2f(0.6f, 1.1f);
			Sparks.Drag = 2.6f;
			Sparks.Gravity = 980.0f;
			Sparks.StretchTime = 0.026f;
			Sparks.Strength = 5.0f;
			Sparks.Heat = 0.6f;
			Sparks.bBounce = true;
		}
		break;
	}

	case ERootEffect::Steam:
	{
		Duration = 0.5f;
		FRootSpriteLayer& Jet = AddLayer(ERootSprite::Smoke, 14);
		Jet.Cone = 13.0f;
		Jet.Scatter = 90.0f;
		Jet.Origin = FVector(0.0, 0.0, 20.0);
		Jet.Color = FLinearColor(0.62f, 0.60f, 0.57f);
		Jet.Speed = FVector2f(120.0f, 900.0f);
		Jet.Life = FVector2f(0.55f, 1.1f);
		Jet.Size = FVector2f(80.0f, 160.0f);
		Jet.Grow = FVector2f(0.4f, 1.7f);
		Jet.Drag = 3.4f;
		Jet.Gravity = -90.0f;
		Jet.Strength = 0.42f;
		Jet.FadePower = 0.9f;
		Jet.EmitTime = 0.22f;

		FRootSpriteLayer& Dust = AddDust(6, 240.0f, 0.8f, 80.0f, 0.3f);
		Dust.bOutward = true;
		Dust.Origin = FVector(0.0, 0.0, 10.0);
		break;
	}

	case ERootEffect::Plant:
	case ERootEffect::Land:
	{
		Duration = 0.5f;
		FRootSpriteLayer& Dust = AddDust(14, 170.0f, 0.6f, 30.0f, 0.5f);
		Dust.bOutward = true;
		Dust.Origin = FVector(0.0, 0.0, 5.0);
		if (Effect == ERootEffect::Plant)
		{
			Piece.Count = 6;
			Piece.Nozzles = { FTransform(RootUpward, FVector(0.0f, 0.0f, 4.0f)) };
			Piece.MinSpeed = 120.0f;
			Piece.MaxSpeed = 210.0f;
			Piece.YawSpread = 40.0f;
			Piece.PitchSpread = 40.0f;
			Piece.Life = 0.45f;
			Piece.StartScale = Piece.EndScale = FVector(0.05f);
		}
		break;
	}

	case ERootEffect::Step:
	{
		Duration = 0.4f;
		FRootSpriteLayer& Dust = AddDust(4, 90.0f, 0.55f, 24.0f, 0.4f);
		Dust.Origin = FVector(-6.0, 0.0, 5.0);
		Dust.Direction = FVector(-1.0, 0.0, 0.5);
		Dust.Cone = 35.0f;
		break;
	}

	case ERootEffect::Dash:
	{
		Duration = 0.5f;
		FRootSpriteLayer& Dust = AddDust(18, 520.0f, 0.75f, 52.0f, 0.5f);
		Dust.Origin = FVector(-10.0, 0.0, 10.0);
		Dust.Direction = FVector(-1.0, 0.0, 0.2);
		Dust.Cone = 24.0f;
		Dust.Drag = 4.0f;
		break;
	}
	}

	float LongestLife = FMath::Max3(Duration, Piece.Count > 0 ? Piece.Life : 0.0f, Drops->Settings.Count > 0 ? Drops->Settings.Life : 0.0f);
	for (const FRootSpriteLayer& Layer : Layers)
	{
		LongestLife = FMath::Max(LongestLife, Layer.Delay + Layer.Life.Y);
	}
	SetLifeSpan(LongestLife + 0.1f);
}

void ARootEffect::ConfigureEvolve()
{
	Color = RootEvolveColor;
	Duration = 1.7f;
	LightIntensity = 3.0f;
	bEvolve = true;

	// 바닥에 번지는 따뜻한 빛과 한 번 퍼지는 옅은 고리
	FRootSpriteLayer& Pool = AddLayer(ERootSprite::SteadyGlow, 1);
	Pool.Origin = FVector(0.0, 0.0, 2.0);
	Pool.Color = Color;
	Pool.Size = FVector2f(210.0f);
	Pool.Grow = FVector2f(0.55f, 1.1f);
	Pool.Life = FVector2f(1.7f);
	Pool.Strength = 0.6f;
	Pool.FadePower = 0.8f;
	Pool.bFlat = true;

	FRootSpriteLayer& Wave = AddLayer(ERootSprite::SteadyShock, 1);
	Wave.Origin = FVector(0.0, 0.0, 2.5);
	Wave.Color = Color;
	Wave.Size = FVector2f(250.0f);
	Wave.Grow = FVector2f(0.2f, 1.0f);
	Wave.Life = FVector2f(0.75f);
	Wave.Strength = 1.3f;
	Wave.FadePower = 1.5f;
	Wave.bFlat = true;

	// 크기와 밝기가 다른 두 겹의 알갱이
	FRootSpriteLayer& Motes = AddLayer(ERootSprite::SteadyGlow, 34);
	Motes.Origin = FVector(0.0, 0.0, 8.0);
	Motes.Cone = 14.0f;
	Motes.Scatter = 55.0f;
	Motes.Color = Color;
	Motes.Speed = FVector2f(25.0f, 105.0f);
	Motes.Life = FVector2f(0.6f, 1.2f);
	Motes.Size = FVector2f(1.6f, 4.5f);
	Motes.Drag = 0.5f;
	Motes.Drift = 9.0f;
	Motes.Strength = 6.0f;
	Motes.EmitTime = 0.9f;
	Motes.bTwinkle = true;

	FRootSpriteLayer& Bright = AddLayer(ERootSprite::SteadyGlow, 9);
	Bright.Origin = FVector(0.0, 0.0, 8.0);
	Bright.Cone = 18.0f;
	Bright.Scatter = 48.0f;
	Bright.Color = Color;
	Bright.Speed = FVector2f(40.0f, 120.0f);
	Bright.Life = FVector2f(0.7f, 1.2f);
	Bright.Size = FVector2f(5.0f, 8.0f);
	Bright.Drift = 7.0f;
	Bright.Strength = 4.0f;
	Bright.EmitTime = 0.8f;

	// 모습이 바뀌는 순간의 부드러운 섬광, 바깥으로 튀는 불티, 옅은 김
	FRootSpriteLayer& Burst = AddLayer(ERootSprite::SteadyGlow, 1);
	Burst.Origin = FVector(0.0, 0.0, 34.0);
	Burst.Color = FLinearColor(1.0f, 0.62f, 0.28f);
	Burst.Size = FVector2f(210.0f);
	Burst.Grow = FVector2f(0.55f, 1.25f);
	Burst.Life = FVector2f(0.38f);
	Burst.Strength = 1.3f;
	Burst.FadePower = 1.7f;
	Burst.Delay = EvolveChangeTime - 0.04f;

	FRootSpriteLayer& Sparks = AddLayer(ERootSprite::Spark, 60);
	Sparks.Origin = FVector(0.0, 0.0, 34.0);
	Sparks.Cone = 100.0f;
	Sparks.Scatter = 22.0f;
	Sparks.Speed = FVector2f(140.0f, 520.0f);
	Sparks.Life = FVector2f(0.25f, 0.75f);
	Sparks.Size = FVector2f(0.5f, 1.05f);
	Sparks.Grow = FVector2f(1.0f, 0.5f);
	Sparks.Drag = 3.5f;
	Sparks.Gravity = 380.0f;
	Sparks.StretchTime = 0.026f;
	Sparks.Strength = 9.0f;
	Sparks.Heat = 0.6f;
	Sparks.Delay = EvolveChangeTime;
	Sparks.bBounce = true;

	FRootSpriteLayer& Steam = AddLayer(ERootSprite::Smoke, 9);
	Steam.Origin = FVector(0.0, 0.0, 22.0);
	Steam.Cone = 95.0f;
	Steam.Scatter = 22.0f;
	Steam.Color = FLinearColor(0.60f, 0.55f, 0.50f);
	Steam.Speed = FVector2f(35.0f, 120.0f);
	Steam.Life = FVector2f(0.6f, 0.95f);
	Steam.Size = FVector2f(40.0f, 75.0f);
	Steam.Grow = FVector2f(0.6f, 1.4f);
	Steam.Drag = 2.8f;
	Steam.Gravity = -40.0f;
	Steam.Strength = 0.16f;
	Steam.FadePower = 0.8f;
	Steam.Delay = EvolveChangeTime;
}

void ARootEffect::ConfigureLaser(bool bHit, const FLinearColor& Tint)
{
	Color = Tint;
	Duration = 0.2f;
	LightIntensity = bHit ? 0.7f : 0.3f;

	FRootSpriteLayer& Glow = AddLayer(ERootSprite::SteadyGlow, 1);
	Glow.Color = Tint;
	Glow.Size = FVector2f(bHit ? 46.0f : 26.0f);
	Glow.Grow = FVector2f(0.8f, 1.3f);
	Glow.Life = FVector2f(0.24f);
	Glow.Strength = bHit ? 2.4f : 2.0f;
	Glow.FadePower = 1.2f;

	// 한가운데는 광선의 심처럼 밝음
	FRootSpriteLayer& Core = AddLayer(ERootSprite::SteadyGlow, 1);
	Core.Color = FMath::Lerp(Tint, FLinearColor::White, 0.45f);
	Core.Size = FVector2f(bHit ? 15.0f : 10.0f);
	Core.Grow = FVector2f(1.0f, 0.6f);
	Core.Life = FVector2f(0.22f);
	Core.Strength = 5.0f;
	Core.FadePower = 1.0f;
	if (!bHit)
	{
		return;
	}

	FRootSpriteLayer& Flash = AddLayer(ERootSprite::SteadyFlash, 1);
	Flash.Color = FMath::Lerp(Tint, FLinearColor::White, 0.25f);
	Flash.Size = FVector2f(44.0f);
	Flash.Grow = FVector2f(0.7f, 1.3f);
	Flash.Life = FVector2f(0.10f);
	Flash.Strength = 2.6f;
	Flash.FadePower = 1.5f;

	FRootSpriteLayer& Sparks = AddLayer(ERootSprite::Spark, 14);
	Sparks.Direction = FVector::ForwardVector;
	Sparks.Cone = 65.0f;
	Sparks.Color = FMath::Lerp(Tint, FLinearColor::White, 0.2f);
	Sparks.Speed = FVector2f(110.0f, 430.0f);
	Sparks.Life = FVector2f(0.15f, 0.45f);
	Sparks.Size = FVector2f(0.3f, 0.6f);
	Sparks.Grow = FVector2f(1.0f, 0.5f);
	Sparks.Drag = 3.5f;
	Sparks.Gravity = 700.0f;
	Sparks.StretchTime = 0.022f;
	Sparks.Strength = 5.0f;
	Sparks.Heat = 1.0f;
	Sparks.Cooling = 0.3f;
	Sparks.bBounce = true;

	FRootSpriteLayer& Smoke = AddLayer(ERootSprite::Smoke, 4);
	Smoke.Direction = FVector::ForwardVector;
	Smoke.Cone = 45.0f;
	Smoke.Scatter = 3.0f;
	Smoke.Color = RootSmokeColor;
	Smoke.Speed = FVector2f(20.0f, 70.0f);
	Smoke.Life = FVector2f(0.4f, 0.7f);
	Smoke.Size = FVector2f(14.0f, 26.0f);
	Smoke.Grow = FVector2f(0.6f, 1.5f);
	Smoke.Drag = 3.0f;
	Smoke.Gravity = -35.0f;
	Smoke.Strength = 0.2f;
	Smoke.FadePower = 0.9f;
}

float ARootEffect::FindFloorHeight() const
{
	const FVector Start = GetActorLocation() + FVector(0.0, 0.0, 10.0);
	FHitResult Hit;
	const FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(RootEffectFloor), false, this);
	const bool bHit = GetWorld()->LineTraceSingleByObjectType(Hit, Start, Start - FVector(0.0, 0.0, RootFloorSearchDistance),
		FCollisionObjectQueryParams(ECC_WorldStatic), QueryParams);
	return static_cast<float>(bHit ? Hit.ImpactPoint.Z + 1.0 : GetActorLocation().Z - RootDefaultFloorDepth);
}

void ARootEffect::BeginPlay()
{
	Super::BeginPlay();

	// 1인칭에서 눈앞에 터지면 화면이 하얗게 되므로 가까울수록 어둡게 함
	const APlayerController* Player = GetWorld()->GetFirstPlayerController();
	const ARootCharacter* Character = Player ? Player->GetPawn<ARootCharacter>() : nullptr;
	if (Character && Character->IsFirstPerson())
	{
		const double Distance = FVector::Dist(Character->GetView()->GetEyeLocation(), GetActorLocation());
		const float Dimming = static_cast<float>(FMath::Square(FMath::Min(Distance / RootFullLightDistance, 1.0)));
		LightIntensity *= Dimming;
		for (FRootSpriteLayer& Layer : Layers)
		{
			if (Layer.Sprite == ERootSprite::Flash || Layer.Sprite == ERootSprite::SteadyFlash)
			{
				Layer.Strength *= FMath::Lerp(0.3f, 1.0f, Dimming);
			}
		}
	}

	const float FloorHeight = FindFloorHeight();
	if (bEvolve)
	{
		// 부화는 공중에서 부르므로 빛이 바닥에서 시작하게 맞춤
		FVector Location = GetActorLocation();
		Location.Z = FloorHeight;
		SetActorLocation(Location);
		Ribbons = NewObject<URootRibbonComponent>(this);
		Ribbons->SetupAttachment(RootComponent);
		Ribbons->RegisterComponent();
		Ribbons->SetColor(RootRibbonColor, 3.4f, 0.1f);
	}
	Pieces->Settings.FloorOffset = FloorHeight + 2.0f - static_cast<float>(GetActorLocation().Z);
	Pieces->Burst();
	Drops->Burst();
	for (const FRootSpriteLayer& Layer : Layers)
	{
		URootSpriteComponent* Sprites = NewObject<URootSpriteComponent>(this);
		Sprites->SetupAttachment(RootComponent);
		Sprites->RegisterComponent();
		Sprites->Burst(Layer, FloorHeight);
	}

	Light->SetVisibility(LightIntensity > 0.0f);
	Light->SetLightColor(Color);
	Light->SetIntensity(LightIntensity);
}

void ARootEffect::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	CustomTimeDilation = GetVisualSpeed(*this);

	ElapsedTime += DeltaSeconds;
	const float Progress = FMath::Min(ElapsedTime / Duration, 1.0f);
	if (bEvolve)
	{
		UpdateRibbons();
	}
	if (LightIntensity > 0.0f)
	{
		// 진화는 서서히 밝아져 모습이 바뀔 때 가장 밝고, 나머지는 번쩍인 뒤 바로 꺼짐
		Light->SetIntensity(LightIntensity * (bEvolve ? FMath::Sin(FMath::Pow(Progress, 1.6f) * UE_PI) : FMath::Square(1.0f - Progress)));
	}
}

void ARootEffect::UpdateRibbons()
{
	const float Head = ElapsedTime / RootRibbonRiseTime;
	for (int32 Strand = 0; Strand < RootRibbonCount; ++Strand)
	{
		// 가닥마다 조금씩 늦게 출발하고 감는 폭과 높이가 다름
		const float Offset = static_cast<float>(Strand) / RootRibbonCount;
		const float StrandHead = Head * (1.0f + RootRibbonTail) - Offset * 0.16f;
		FRootRibbonPoint Points[RootRibbonPoints];
		for (int32 Index = 0; Index < RootRibbonPoints; ++Index)
		{
			// Along은 꼬리 0에서 앞머리 1, Path는 바닥 0에서 끝 1
			const float Along = static_cast<float>(Index) / (RootRibbonPoints - 1);
			const float Path = StrandHead - RootRibbonTail * (1.0f - Along);
			const float Height = FMath::Clamp(Path, 0.0f, 1.0f);
			const float Angle = (Height * RootRibbonTurns + Offset) * UE_TWO_PI;
			const float Radius = RootRibbonRadius * (1.0f - 0.12f * Strand) * (1.0f - 0.5f * Height * Height);

			// 바닥에서 솟고 꼭대기에서 스러지므로 길의 양 끝도 옅음
			const float Edge = FMath::SmoothStep(0.0f, 0.10f, Path) * FMath::SmoothStep(0.0f, 0.35f, 1.0f - Path);
			const float Tip = FMath::Min((1.0f - Along) * 5.0f, 1.0f);
			Points[Index].Location = GetActorLocation()
				+ FVector(FMath::Cos(Angle) * Radius, FMath::Sin(Angle) * Radius, 3.0f + Height * RootRibbonHeight * (1.0f + 0.12f * Strand));
			Points[Index].Width = RootRibbonWidth * FMath::Pow(Along, 0.8f) * FMath::Lerp(0.12f, 1.0f, Tip) * (1.0f - 0.18f * Strand);
			Points[Index].Strength = FMath::Pow(Along, 1.4f) * FMath::SmoothStep(0.0f, 0.6f, Tip) * Edge;
		}
		Ribbons->Draw(Strand, Points);
	}
}
