#include "Weather/RootWeatherParticleComponent.h"

#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "UObject/ConstructorHelpers.h"

URootWeatherParticleComponent::URootWeatherParticleComponent()
{
	PrimaryComponentTick.bCanEverTick = false;

	static ConstructorHelpers::FObjectFinder<UMaterialInterface> MaterialFinder(
		TEXT("/Game/Root/Art/Weather/M_WeatherParticle.M_WeatherParticle"));
	ParticleMaterial = MaterialFinder.Object;

	SetCollisionProfileName(TEXT("NoCollision"));
	SetCastShadow(false);
	SetCanEverAffectNavigation(false);
}

void URootWeatherParticleComponent::SpawnParticles()
{
	if (UMaterialInstanceDynamic* Material = CreateDynamicMaterialInstance(0, ParticleMaterial))
	{
		Material->SetVectorParameterValue(TEXT("Color"), Settings.Color);
		Material->SetScalarParameterValue(TEXT("Glow"), Settings.Glow);
		Material->SetScalarParameterValue(TEXT("Opacity"), Settings.Opacity);
	}

	const FBox SpawnBox(-Settings.Extent, Settings.Extent);
	for (int32 Index = 0; Index < Settings.Count; ++Index)
	{
		const FVector Offset = FMath::RandPointInBox(SpawnBox);
		const float ScaleFactor = FMath::FRandRange(1.0f - Settings.ScaleVariation, 1.0f + Settings.ScaleVariation);
		Locations.Add(GetComponentLocation() + Offset);
		SpinAxes.Add(FMath::VRand());
		TimeOffsets.Add(FMath::FRandRange(0.0f, 100.0f));
		Transforms.Emplace(FQuat::Identity, Offset, Settings.Scale * ScaleFactor);
	}
	AddInstances(Transforms, false);
}

void URootWeatherParticleComponent::SetSpread(double NewSpread)
{
	const double Ratio = NewSpread / Spread;
	const FVector Center = GetComponentLocation();
	for (int32 Index = 0; Index < Locations.Num(); ++Index)
	{
		Locations[Index] = Center + (Locations[Index] - Center) * Ratio;
		Transforms[Index].SetScale3D(Transforms[Index].GetScale3D() * Ratio);
	}
	Spread = NewSpread;
}

void URootWeatherParticleComponent::Advance(float DeltaTime)
{
	if (Locations.IsEmpty())
	{
		return;
	}

	ElapsedTime += DeltaTime;

	const FVector Center = GetComponentLocation();
	const FVector Extent = Settings.Extent * Spread;
	const bool bAligned = !Settings.AlignAxis.IsNearlyZero();
	const FQuat AlignedRotation = bAligned
		? FQuat::FindBetweenVectors(Settings.AlignAxis, Settings.Velocity)
		: FQuat::Identity;
	const float SpinRadians = FMath::DegreesToRadians(Settings.SpinSpeed);

	for (int32 Index = 0; Index < Locations.Num(); ++Index)
	{
		// 상자를 벗어난 입자는 반대쪽에서 다시 나타남
		FVector Offset = Locations[Index] + Settings.Velocity * DeltaTime - Center;
		Offset.X = FMath::Wrap(Offset.X, -Extent.X, Extent.X);
		Offset.Y = FMath::Wrap(Offset.Y, -Extent.Y, Extent.Y);
		Offset.Z = FMath::Wrap(Offset.Z, -Extent.Z, Extent.Z);
		Locations[Index] = Center + Offset;

		const float Time = ElapsedTime + TimeOffsets[Index];
		const FVector Sway(FMath::Sin(Time * 1.3f), FMath::Cos(Time * 0.9f), 0.0f);
		Transforms[Index].SetLocation(Offset + Sway * Settings.SwayDistance);
		Transforms[Index].SetRotation(bAligned ? AlignedRotation : FQuat(SpinAxes[Index], Time * SpinRadians));
	}
	BatchUpdateInstancesTransforms(0, Transforms, false, true, true);
}
