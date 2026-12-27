#include "Effect/RootEffect.h"

#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Effect/RootEmitterComponent.h"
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
	// SM_Fx_Ring의 반지름
	constexpr float RootRingMeshRadius = 50.0f;

	// 소용돌이 두 줄을 이루는 점의 수, 높이, 반지름
	constexpr int32 RootSpiralCount = 96;
	constexpr float RootSpiralHeight = 190.0f;
	constexpr float RootSpiralRadius = 62.0f;
	constexpr float RootSpiralTurns = 1.6f;

	const FRotator RootUpward(90.0f, 0.0f, 0.0f);

	// 1인칭에서는 눈에서 이보다 가까운 빛을 약하게 함. 벽에 붙어 쏘면 화면이 하얗게 뜸
	constexpr double RootFullLightDistance = 350.0;
}

ARootEffect::ARootEffect()
{
	PrimaryActorTick.bCanEverTick = true;

	static ConstructorHelpers::FObjectFinder<UStaticMesh> RingMesh(TEXT("/Game/Root/Art/Effect/SM_Fx_Ring.SM_Fx_Ring"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> SparkMesh(TEXT("/Game/Root/Art/Effect/SM_Fx_Spark.SM_Fx_Spark"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> GearMesh(TEXT("/Game/Root/Art/Effect/SM_Fx_Gear.SM_Fx_Gear"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> SphereMesh(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> GlowFinder(TEXT("/Game/Root/Art/Weather/M_WeatherParticle.M_WeatherParticle"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> MetalFinder(TEXT("/Game/Root/Art/Effect/M_Fx_Metal.M_Fx_Metal"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> OverlayFinder(TEXT("/Game/Root/Art/Materials/M_BuildOverlay.M_BuildOverlay"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> DustFinder(TEXT("/Game/Root/Art/Effect/M_Fx_Dust.M_Fx_Dust"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> OilFinder(TEXT("/Game/Root/Art/Effect/M_Oil.M_Oil"));
	GlowMaterial = GlowFinder.Object;
	DustMaterial = DustFinder.Object;
	OilMaterial = OilFinder.Object;
	OverlayMaterial = OverlayFinder.Object;

	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot")));

	const auto CreateEmitter = [this](const TCHAR* Name, UStaticMesh* Mesh)
	{
		URootEmitterComponent* Emitter = CreateDefaultSubobject<URootEmitterComponent>(Name);
		Emitter->SetupAttachment(RootComponent);
		Emitter->SetStaticMesh(Mesh);
		Emitter->Settings.Count = 0;
		return Emitter;
	};
	Sparks = CreateEmitter(TEXT("Sparks"), SparkMesh.Object);
	Sparks->Settings.AlignAxis = FVector::ForwardVector;
	Pieces = CreateEmitter(TEXT("Pieces"), GearMesh.Object);
	Pieces->Settings.Material = MetalFinder.Object;
	Pieces->Settings.SpinSpeed = 540.0f;
	Puffs = CreateEmitter(TEXT("Puffs"), SphereMesh.Object);

	Ring = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Ring"));
	Ring->SetupAttachment(RootComponent);
	Ring->SetStaticMesh(RingMesh.Object);
	Ring->SetCollisionProfileName(TEXT("NoCollision"));
	Ring->SetCanEverAffectNavigation(false);
	Ring->SetCastShadow(false);
	Ring->SetVisibility(false);

	Spiral = CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("Spiral"));
	Spiral->SetupAttachment(RootComponent);
	Spiral->SetStaticMesh(SphereMesh.Object);
	Spiral->SetCollisionProfileName(TEXT("NoCollision"));
	Spiral->SetCanEverAffectNavigation(false);
	Spiral->SetCastShadow(false);

	Light = CreateDefaultSubobject<UPointLightComponent>(TEXT("Light"));
	Light->SetupAttachment(RootComponent);
	Light->SetRelativeLocation(FVector(0.0f, 0.0f, 40.0f));
	Light->SetIntensityUnits(ELightUnits::Candelas);
	Light->SetAttenuationRadius(600.0f);
	Light->SetCastShadows(false);
	Light->SetVisibility(false);
}

void ARootEffect::Spawn(const UObject* Source, ERootEffect Effect, const FVector& Location, const FRotator& Rotation)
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
		EffectActor->Configure(Effect);
		EffectActor->FinishSpawning(Transform);
	}
}

void ARootEffect::Flash(AActor& Actor, const FLinearColor& FlashColor, float Opacity, float FlashDuration)
{
	UMaterialInstanceDynamic* Material =
		UMaterialInstanceDynamic::Create(GetDefault<ARootEffect>()->OverlayMaterial, &Actor);
	if (!Material)
	{
		return;
	}
	Material->SetVectorParameterValue(TEXT("Color"), FlashColor);
	Material->SetScalarParameterValue(TEXT("Opacity"), Opacity);

	TInlineComponentArray<UMeshComponent*> FlashMeshes(&Actor);
	for (UMeshComponent* Mesh : FlashMeshes)
	{
		if (!Mesh->IsA<UInstancedStaticMeshComponent>())
		{
			Mesh->SetOverlayMaterial(Material);
		}
	}

	FTimerHandle ClearTimer;
	Actor.GetWorldTimerManager().SetTimer(ClearTimer, FTimerDelegate::CreateWeakLambda(&Actor,
		[&Actor, WeakMaterial = TWeakObjectPtr<UMaterialInstanceDynamic>(Material)]()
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
	}), FlashDuration, false);
}

void ARootEffect::ConfigureDust(int32 Count, float Speed, float Life, float StartSize, float EndSize, float Opacity)
{
	FRootEmitterSettings& Puff = Puffs->Settings;
	Puff.Material = DustMaterial;
	Puff.Count = Count;
	Puff.MinSpeed = Speed * 0.35f;
	Puff.MaxSpeed = Speed;
	Puff.Gravity = -20.0f;
	Puff.Life = Life;
	Puff.StartScale = FVector(StartSize);
	Puff.EndScale = FVector(EndSize);
	Puff.Color = FLinearColor(0.42f, 0.37f, 0.31f);
	Puff.Opacity = Opacity;
}

void ARootEffect::Configure(ERootEffect Effect)
{
	FRootEmitterSettings& Spark = Sparks->Settings;
	FRootEmitterSettings& Piece = Pieces->Settings;
	FRootEmitterSettings& Puff = Puffs->Settings;

	switch (Effect)
	{
	case ERootEffect::Hit:
		Color = FLinearColor(1.0f, 0.62f, 0.25f);
		Duration = 0.35f;
		LightIntensity = 60.0f;
		Spark.Count = 26;
		Spark.MinSpeed = 220.0f;
		Spark.MaxSpeed = 620.0f;
		Spark.YawSpread = 180.0f;
		Spark.PitchSpread = 80.0f;
		Spark.Gravity = 500.0f;
		Spark.Life = 0.28f;
		Spark.StartScale = FVector(0.34f, 0.5f, 0.5f);
		Spark.EndScale = FVector(0.12f, 0.25f, 0.25f);
		Spark.Glow = 6.0f;
		Piece.Count = 3;
		Piece.MinSpeed = 180.0f;
		Piece.MaxSpeed = 320.0f;
		Piece.YawSpread = 180.0f;
		Piece.PitchSpread = 60.0f;
		Piece.Life = 0.6f;
		Piece.StartScale = Piece.EndScale = FVector(0.10f);
		break;

	case ERootEffect::Break:
		Color = FLinearColor(1.0f, 0.55f, 0.2f);
		Duration = 0.6f;
		LightIntensity = 140.0f;
		RingRadius = 130.0f;
		Spark.Count = 40;
		Spark.MinSpeed = 260.0f;
		Spark.MaxSpeed = 760.0f;
		Spark.YawSpread = 180.0f;
		Spark.PitchSpread = 85.0f;
		Spark.Gravity = 700.0f;
		Spark.Life = 0.45f;
		Spark.StartScale = FVector(0.4f, 0.6f, 0.6f);
		Spark.EndScale = FVector(0.15f, 0.3f, 0.3f);
		Spark.Glow = 6.0f;
		Piece.Count = 12;
		Piece.Nozzles = { FTransform(RootUpward) };
		Piece.MinSpeed = 260.0f;
		Piece.MaxSpeed = 520.0f;
		Piece.YawSpread = 50.0f;
		Piece.PitchSpread = 50.0f;
		Piece.Life = 0.95f;
		Piece.StartScale = FVector(0.2f);
		Piece.EndScale = FVector(0.16f);
		Puff.Count = 14;
		Puff.MinSpeed = 40.0f;
		Puff.MaxSpeed = 130.0f;
		Puff.YawSpread = 180.0f;
		Puff.PitchSpread = 60.0f;
		Puff.Gravity = -60.0f;
		Puff.Life = 0.8f;
		Puff.StartScale = FVector(0.2f);
		Puff.EndScale = FVector(0.55f);
		Puff.Color = FLinearColor(0.10f, 0.09f, 0.08f);
		Puff.Opacity = 0.2f;
		break;

	case ERootEffect::Water:
		Color = FLinearColor(1.0f, 0.55f, 0.1f);
		Duration = 0.7f;
		RingRadius = 52.0f;
		Puff.Material = OilMaterial;
		Puff.Count = 16;
		Puff.Nozzles = { FTransform(RootUpward, FVector(0.0f, 0.0f, 5.0f)) };
		Puff.MinSpeed = 70.0f;
		Puff.MaxSpeed = 150.0f;
		Puff.YawSpread = 38.0f;
		Puff.PitchSpread = 38.0f;
		Puff.Gravity = 900.0f;
		Puff.Life = 0.4f;
		Puff.StartScale = FVector(0.036f);
		Puff.EndScale = FVector(0.02f);
		Puff.bStopAtFloor = true;
		Spark.Count = 10;
		Spark.MinSpeed = 40.0f;
		Spark.MaxSpeed = 90.0f;
		Spark.YawSpread = 10.0f;
		Spark.PitchSpread = 10.0f;
		Spark.Gravity = 0.0f;
		Spark.Life = 0.7f;
		Spark.StartScale = FVector(0.06f, 0.2f, 0.2f);
		Spark.EndScale = FVector(0.03f, 0.1f, 0.1f);
		Spark.Glow = 3.0f;
		for (int32 Index = 0; Index < 8; ++Index)
		{
			const FVector Offset = FRotator(0.0f, Index * 45.0f, 0.0f).RotateVector(FVector(22.0f, 0.0f, 4.0f));
			Spark.Nozzles.Add(FTransform(RootUpward, Offset));
		}
		break;

	case ERootEffect::Harvest:
		Color = FLinearColor(1.0f, 0.72f, 0.28f);
		Duration = 0.8f;
		LightIntensity = 25.0f;
		RingRadius = 78.0f;
		Spark.Count = 16;
		Spark.MinSpeed = 120.0f;
		Spark.MaxSpeed = 300.0f;
		Spark.YawSpread = 12.0f;
		Spark.PitchSpread = 12.0f;
		Spark.Gravity = 60.0f;
		Spark.Life = 0.75f;
		Spark.StartScale = FVector(0.14f, 0.35f, 0.35f);
		Spark.EndScale = FVector(0.06f, 0.2f, 0.2f);
		Spark.Glow = 4.0f;
		for (int32 Index = 0; Index < 10; ++Index)
		{
			const FVector Offset = FRotator(0.0f, Index * 36.0f, 0.0f).RotateVector(FVector(38.0f, 0.0f, 10.0f));
			Spark.Nozzles.Add(FTransform(RootUpward, Offset));
		}
		Piece.Count = 5;
		Piece.Nozzles = { FTransform(RootUpward, FVector(0.0f, 0.0f, 30.0f)) };
		Piece.MinSpeed = 230.0f;
		Piece.MaxSpeed = 330.0f;
		Piece.YawSpread = 22.0f;
		Piece.PitchSpread = 22.0f;
		Piece.Life = 0.7f;
		Piece.StartScale = Piece.EndScale = FVector(0.12f);
		break;

	case ERootEffect::Evolve:
		Color = FLinearColor(1.0f, 0.66f, 0.38f);
		Duration = 1.7f;
		LightIntensity = 90.0f;
		RingRadius = 95.0f;
		bSpiral = true;
		Spark.Count = 18;
		Spark.MinSpeed = 90.0f;
		Spark.MaxSpeed = 170.0f;
		Spark.YawSpread = 4.0f;
		Spark.PitchSpread = 4.0f;
		Spark.Gravity = 0.0f;
		Spark.Life = 1.5f;
		Spark.StartScale = FVector(0.2f, 0.3f, 0.3f);
		Spark.EndScale = FVector(0.08f, 0.15f, 0.15f);
		Spark.Glow = 4.0f;
		for (int32 Index = 0; Index < 9; ++Index)
		{
			const FVector Offset = FRotator(0.0f, Index * 40.0f, 0.0f).RotateVector(FVector(75.0f, 0.0f, 4.0f));
			Spark.Nozzles.Add(FTransform(RootUpward, Offset));
		}
		break;

	case ERootEffect::Landing:
	case ERootEffect::Shockwave:
	{
		const bool bLarge = Effect == ERootEffect::Shockwave;
		Color = bLarge ? FLinearColor(1.0f, 0.36f, 0.10f) : FLinearColor(0.75f, 0.8f, 0.85f);
		Duration = bLarge ? 0.55f : 0.7f;
		RingRadius = bLarge ? 520.0f : 150.0f;
		LightIntensity = bLarge ? 200.0f : 0.0f;
		Puff.Count = bLarge ? 60 : 44;
		for (int32 Index = 0; Index < 24; ++Index)
		{
			const FRotator Outward(12.0f, Index * 15.0f, 0.0f);
			Puff.Nozzles.Add(FTransform(Outward, Outward.RotateVector(FVector(40.0f, 0.0f, 6.0f))));
		}
		Puff.MinSpeed = bLarge ? 350.0f : 70.0f;
		Puff.MaxSpeed = bLarge ? 700.0f : 170.0f;
		Puff.YawSpread = 8.0f;
		Puff.PitchSpread = 8.0f;
		Puff.Gravity = -15.0f;
		Puff.Life = 0.9f;
		Puff.StartScale = FVector(0.12f);
		Puff.EndScale = FVector(bLarge ? 0.75f : 0.45f);
		Puff.Color = FLinearColor(0.42f, 0.42f, 0.42f);
		Puff.Glow = 0.8f;
		Puff.Opacity = 0.16f;
		break;
	}

	case ERootEffect::Plant:
	case ERootEffect::Land:
		Duration = 0.5f;
		ConfigureDust(20, 85.0f, 0.55f, 0.12f, 0.28f, 0.2f);
		for (int32 Index = 0; Index < 12; ++Index)
		{
			const FRotator Outward(20.0f, Index * 30.0f, 0.0f);
			Puff.Nozzles.Add(FTransform(Outward, Outward.RotateVector(FVector(14.0f, 0.0f, 2.0f))));
		}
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

	case ERootEffect::Step:
		Duration = 0.4f;
		ConfigureDust(5, 55.0f, 0.5f, 0.08f, 0.22f, 0.18f);
		Puff.Nozzles = { FTransform(FRotator(30.0f, 180.0f, 0.0f), FVector(-6.0f, 0.0f, 4.0f)) };
		Puff.YawSpread = 40.0f;
		break;

	case ERootEffect::Dash:
		Duration = 0.5f;
		ConfigureDust(18, 240.0f, 0.6f, 0.14f, 0.42f, 0.13f);
		Puff.Nozzles = { FTransform(FRotator(12.0f, 180.0f, 0.0f), FVector(-10.0f, 0.0f, 8.0f)) };
		Puff.YawSpread = 28.0f;
		break;
	}

	Spark.Color = Color;
	Piece.Color = FLinearColor(0.50f, 0.32f, 0.10f);
	SetLifeSpan(FMath::Max3(Duration, Spark.Count > 0 ? Spark.Life : 0.0f, FMath::Max(Piece.Life, Puff.Life)) + 0.1f);
}

void ARootEffect::BeginPlay()
{
	Super::BeginPlay();

	Sparks->Burst();
	Pieces->Burst();
	Puffs->Burst();

	if (RingRadius > 0.0f)
	{
		RingMaterial = Ring->CreateDynamicMaterialInstance(0, GlowMaterial);
		if (RingMaterial)
		{
			RingMaterial->SetVectorParameterValue(TEXT("Color"), Color);
			RingMaterial->SetScalarParameterValue(TEXT("Glow"), 4.0f);
		}
		Ring->SetVisibility(true);
		UpdateRing(0.0f);
	}

	if (bSpiral)
	{
		if (UMaterialInstanceDynamic* SpiralMaterial = Spiral->CreateDynamicMaterialInstance(0, GlowMaterial))
		{
			SpiralMaterial->SetVectorParameterValue(TEXT("Color"), Color);
			SpiralMaterial->SetScalarParameterValue(TEXT("Glow"), 4.0f);
			SpiralMaterial->SetScalarParameterValue(TEXT("Opacity"), 1.0f);
		}
		SpiralTransforms.Init(FTransform(FQuat::Identity, FVector::ZeroVector, FVector::ZeroVector), RootSpiralCount);
		Spiral->AddInstances(SpiralTransforms, false);
	}

	const APlayerController* Player = GetWorld()->GetFirstPlayerController();
	const ARootCharacter* Character = Player ? Player->GetPawn<ARootCharacter>() : nullptr;
	if (Character && Character->IsFirstPerson())
	{
		const double Distance = FVector::Dist(Character->GetView()->GetEyeLocation(), GetActorLocation());
		LightIntensity *= static_cast<float>(FMath::Square(FMath::Min(Distance / RootFullLightDistance, 1.0)));
	}

	Light->SetVisibility(LightIntensity > 0.0f);
	Light->SetLightColor(Color);
	Light->SetIntensity(LightIntensity);
}

void ARootEffect::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	ElapsedTime += DeltaSeconds;
	const float Progress = FMath::Min(ElapsedTime / Duration, 1.0f);
	if (RingRadius > 0.0f)
	{
		UpdateRing(Progress);
	}
	if (bSpiral)
	{
		UpdateSpiral(Progress);
	}
	if (LightIntensity > 0.0f)
	{
		// 소용돌이는 서서히 밝아졌다가 꺼지고, 나머지는 번쩍인 뒤 바로 꺼짐
		Light->SetIntensity(LightIntensity * (bSpiral ? FMath::Sin(Progress * UE_PI) : FMath::Square(1.0f - Progress)));
	}
}

void ARootEffect::UpdateRing(float Progress)
{
	// 소용돌이의 고리는 제자리에 머물고, 나머지는 빠르게 퍼지다 느려짐
	const float Spread = bSpiral ? FMath::Min(Progress * 6.0f, 1.0f) : 1.0f - FMath::Square(1.0f - Progress);
	const float Scale = FMath::Max(RingRadius * Spread / RootRingMeshRadius, 0.01f);
	Ring->SetRelativeScale3D(FVector(Scale, Scale, FMath::Min(Scale, 1.5f)));
	if (RingMaterial)
	{
		RingMaterial->SetScalarParameterValue(TEXT("Opacity"), FMath::Min((1.0f - Progress) * 2.0f, 1.0f));
	}
}

void ARootEffect::UpdateSpiral(float Progress)
{
	const float Rise = FMath::Min(Progress * 1.8f, 1.0f);
	const float Fade = FMath::Min((1.0f - Progress) * 4.0f, 1.0f);
	for (int32 Index = 0; Index < RootSpiralCount; ++Index)
	{
		// 짝수와 홀수가 서로 반대편에서 감아 올라감
		const float Along = static_cast<float>(Index / 2) / (RootSpiralCount / 2);
		const float Angle = Along * RootSpiralTurns * UE_TWO_PI + Progress * 9.0f + (Index % 2) * UE_PI;
		const float Radius = RootSpiralRadius * (1.0f - Along * 0.35f);
		const float Size = Along <= Rise ? 0.035f * Fade * (1.0f - Along * 0.5f) : 0.0f;
		SpiralTransforms[Index] = FTransform(FQuat::Identity,
			FVector(FMath::Cos(Angle) * Radius, FMath::Sin(Angle) * Radius, Along * RootSpiralHeight), FVector(Size));
	}
	Spiral->BatchUpdateInstancesTransforms(0, SpiralTransforms, false, true, true);
}
