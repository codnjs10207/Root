#include "Effect/RootEmitterComponent.h"

#include "GameFramework/Actor.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	// 보이지 않는 입자는 크기를 0으로 접어 둠
	const FTransform RootHiddenParticle(FQuat::Identity, FVector::ZeroVector, FVector::ZeroVector);

	// 수명의 마지막 부분에서 줄어들며 사라지는 비율
	constexpr float RootParticleFadeRatio = 0.25f;

	// 튕길 때 옆으로 가는 속도와 도는 속도가 남는 비율, 멈춘 것으로 보는 속도(cm/s)
	constexpr float RootBounceFriction = 0.55f;
	constexpr float RootBounceRestSpeed = 70.0f;
}

URootEmitterComponent::URootEmitterComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = false;

	static ConstructorHelpers::FObjectFinder<UMaterialInterface> MaterialFinder(
		TEXT("/Game/Root/Art/Weather/M_WeatherParticle.M_WeatherParticle"));
	ParticleMaterial = MaterialFinder.Object;

	SetCollisionProfileName(TEXT("NoCollision"));
	SetCastShadow(false);
	SetCanEverAffectNavigation(false);
}

void URootEmitterComponent::BeginPlay()
{
	Super::BeginPlay();

	if (UMaterialInstanceDynamic* Material = CreateDynamicMaterialInstance(0, Settings.Material ? Settings.Material.Get() : ParticleMaterial.Get()))
	{
		Material->SetVectorParameterValue(TEXT("Color"), Settings.Color);
		Material->SetScalarParameterValue(TEXT("Glow"), Settings.Glow);
		Material->SetScalarParameterValue(TEXT("Opacity"), Settings.Opacity);
	}

	Particles.SetNum(Settings.Count);
	Transforms.Init(RootHiddenParticle, Settings.Count);
	AddInstances(Transforms, false);
}

void URootEmitterComponent::SetEmitting(bool bNewEmitting)
{
	bEmitting = bNewEmitting;
	if (bEmitting)
	{
		SetComponentTickEnabled(true);
	}
}

void URootEmitterComponent::Burst()
{
	for (FParticle& Particle : Particles)
	{
		SpawnParticle(Particle);
	}
	SetComponentTickEnabled(!Particles.IsEmpty());
}

void URootEmitterComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	PendingSpawns = bEmitting ? PendingSpawns + DeltaTime * Settings.Count / Settings.Life : 0.0f;

	const float FloorHeight = GetOwner()->GetActorLocation().Z + Settings.FloorOffset;
	bool bAnyAlive = false;
	for (int32 Index = 0; Index < Particles.Num(); ++Index)
	{
		FParticle& Particle = Particles[Index];
		if (Particle.bAlive)
		{
			Particle.Age += DeltaTime;
			if (!Particle.bResting)
			{
				Particle.Velocity.Z -= Settings.Gravity * DeltaTime;
				Particle.Location += Particle.Velocity * DeltaTime;
				Particle.SpinAngle += Particle.SpinSpeed * DeltaTime;
				BounceParticle(Particle, FloorHeight);
			}
			Particle.bAlive = Particle.Age < Settings.Life
				&& (!Settings.bStopAtFloor || Particle.Location.Z > FloorHeight);
		}
		else if (PendingSpawns >= 1.0f)
		{
			PendingSpawns -= 1.0f;
			SpawnParticle(Particle);
		}

		bAnyAlive |= Particle.bAlive;
		Transforms[Index] = Particle.bAlive ? GetParticleTransform(Particle) : RootHiddenParticle;
	}

	if (!Transforms.IsEmpty())
	{
		BatchUpdateInstancesTransforms(0, Transforms, true, true, true);
	}

	if (!bEmitting && !bAnyAlive)
	{
		SetComponentTickEnabled(false);
	}
}

void URootEmitterComponent::BounceParticle(FParticle& Particle, float FloorHeight) const
{
	if (Settings.Bounciness <= 0.0f || Particle.Location.Z > FloorHeight || Particle.Velocity.Z >= 0.0f)
	{
		return;
	}

	Particle.Location.Z = FloorHeight;
	Particle.bResting = Particle.Velocity.Z > -RootBounceRestSpeed;
	Particle.Velocity *= FVector(RootBounceFriction, RootBounceFriction, -Settings.Bounciness);
	Particle.SpinSpeed *= RootBounceFriction;
}

void URootEmitterComponent::SpawnParticle(FParticle& Particle) const
{
	const FTransform Nozzle = Settings.Nozzles.IsEmpty()
		? FTransform::Identity
		: Settings.Nozzles[FMath::RandHelper(Settings.Nozzles.Num())];
	const FTransform WorldNozzle = Nozzle * GetComponentTransform();

	const FRotator Spread(
		FMath::FRandRange(-Settings.PitchSpread, Settings.PitchSpread),
		FMath::FRandRange(-Settings.YawSpread, Settings.YawSpread),
		0.0f);
	const FVector Direction = WorldNozzle.TransformVectorNoScale(Spread.Vector());

	Particle.Location = WorldNozzle.GetLocation();
	Particle.Velocity = Direction * FMath::FRandRange(Settings.MinSpeed, FMath::Max(Settings.MinSpeed, Settings.MaxSpeed));
	Particle.SpinAxis = Settings.SpinSpeed != 0.0f ? FMath::VRand() : FVector::UpVector;
	Particle.SpinAngle = 0.0f;
	Particle.SpinSpeed = Settings.SpinSpeed;
	if (Settings.Bounciness > 0.0f)
	{
		// 바닥에 멈춘 조각들이 같은 모습으로 눕지 않게 함
		Particle.SpinAngle = FMath::FRandRange(0.0f, 360.0f);
		Particle.SpinSpeed *= FMath::FRandRange(0.6f, 1.3f);
	}
	Particle.Age = 0.0f;
	Particle.bAlive = true;
	Particle.bResting = false;
}

FTransform URootEmitterComponent::GetParticleTransform(const FParticle& Particle) const
{
	const float Progress = FMath::Clamp(Particle.Age / Settings.Life, 0.0f, 1.0f);
	const float Fade = FMath::Min((1.0f - Progress) / RootParticleFadeRatio, 1.0f);
	const FQuat Rotation = Settings.AlignAxis.IsNearlyZero()
		? FQuat(Particle.SpinAxis, FMath::DegreesToRadians(Particle.SpinAngle))
		: FQuat::FindBetweenVectors(Settings.AlignAxis, Particle.Velocity);

	return FTransform(Rotation, Particle.Location, FMath::Lerp(Settings.StartScale, Settings.EndScale, Progress) * Fade);
}
