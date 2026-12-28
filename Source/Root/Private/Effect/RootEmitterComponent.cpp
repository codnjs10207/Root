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

	// 늘어나는 입자로 쓰는 메시의 길이(cm)
	constexpr double RootStretchMeshSize = 100.0;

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
	if (bNewEmitting && !bEmitting)
	{
		LastSourceTransform = GetSourceTransform();
	}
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
		SpawnParticle(Particle, GetSourceTransform());
	}
	SetComponentTickEnabled(!Particles.IsEmpty());
}

void URootEmitterComponent::EmitAt(const FVector& Location)
{
	FParticle* Particle = Particles.FindByPredicate([](const FParticle& Candidate) { return !Candidate.bAlive; });
	if (!Particle)
	{
		return;
	}

	SpawnParticle(*Particle, GetSourceTransform());
	Particle->Location = Location;
	SetComponentTickEnabled(true);
}

void URootEmitterComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	PendingSpawns = bEmitting ? PendingSpawns + DeltaTime * Settings.Count / Settings.Life : 0.0f;

	const FTransform SourceTransform = GetSourceTransform();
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
			const bool bLanded = Settings.bStopAtFloor && Particle.Location.Z <= FloorHeight;
			Particle.bAlive = Particle.Age < Settings.Life && !bLanded;
			if (bLanded && OnLanded)
			{
				OnLanded(FVector(Particle.Location.X, Particle.Location.Y, FloorHeight));
			}
		}
		else if (PendingSpawns >= 1.0f)
		{
			PendingSpawns -= 1.0f;

			// 한 프레임에 여럿이 나와도 간격이 고르도록, 나왔어야 하는 때부터 나아간 자리에서 시작함
			const float Age = FMath::Min(PendingSpawns * Settings.Life / Settings.Count, Settings.Life * 0.5f);

			// 이어진 줄기는 그때 노즐이 있던 자리에서 나와야 꺾이지 않음
			FTransform Origin = SourceTransform;
			if (Settings.StretchTime > 0.0f)
			{
				Origin.Blend(SourceTransform, LastSourceTransform, FMath::Min(Age / FMath::Max(DeltaTime, UE_KINDA_SMALL_NUMBER), 1.0f));
			}
			SpawnParticle(Particle, Origin);
			Particle.Age = Age;
			Particle.Velocity.Z -= Settings.Gravity * Particle.Age;
			Particle.Location += Particle.Velocity * Particle.Age;
		}

		bAnyAlive |= Particle.bAlive;
	}

	LastSourceTransform = SourceTransform;

	// 줄기는 앞선 입자까지 이으므로 모두 움직인 뒤에 자리를 정함
	for (int32 Index = 0; Index < Particles.Num(); ++Index)
	{
		Transforms[Index] = Particles[Index].bAlive ? GetParticleTransform(Particles[Index]) : RootHiddenParticle;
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

FTransform URootEmitterComponent::GetSourceTransform() const
{
	return (Source ? Source.Get() : this)->GetComponentTransform();
}

void URootEmitterComponent::SpawnParticle(FParticle& Particle, const FTransform& Origin)
{
	const int32 NozzleIndex = Settings.Nozzles.IsEmpty() ? 0 : NextNozzle++ % Settings.Nozzles.Num();
	const FTransform Nozzle = Settings.Nozzles.IsEmpty() ? FTransform::Identity : Settings.Nozzles[NozzleIndex];
	if (Settings.StretchTime > 0.0f)
	{
		if (LastFromNozzle.IsEmpty())
		{
			LastFromNozzle.Init(INDEX_NONE, FMath::Max(Settings.Nozzles.Num(), 1));
		}
		Particle.Leader = LastFromNozzle[NozzleIndex];
		LastFromNozzle[NozzleIndex] = static_cast<int32>(&Particle - Particles.GetData());
	}
	const FTransform WorldNozzle = Nozzle * Origin;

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
	FVector Location = Particle.Location;
	FVector Along = Particle.Velocity;
	FVector Scale = FMath::Lerp(Settings.StartScale, Settings.EndScale, Progress);
	if (Settings.StretchTime > 0.0f)
	{
		double Length = Along.Size() * Settings.StretchTime;
		const FParticle* Leader = Particles.IsValidIndex(Particle.Leader) ? &Particles[Particle.Leader] : nullptr;

		// 자리는 다시 쓰이므로, 나보다 조금 먼저 나온 것이 아니면 이미 사라지고 다른 입자가 된 것
		if (Leader && Leader->bAlive && Leader->Age > Particle.Age && Leader->Age - Particle.Age <= Settings.StretchTime)
		{
			// 조금 더 길게 해 이웃한 마디와 겹침
			Along = Leader->Location - Particle.Location;
			Location += Along * 0.5;
			Length = Along.Size() * 1.1;
		}
		Scale.Z = Length / RootStretchMeshSize;
	}

	const FQuat Rotation = Settings.AlignAxis.IsNearlyZero()
		? FQuat(Particle.SpinAxis, FMath::DegreesToRadians(Particle.SpinAngle))
		: FQuat::FindBetweenVectors(Settings.AlignAxis, Along);

	return FTransform(Rotation, Location, Scale * Fade);
}
