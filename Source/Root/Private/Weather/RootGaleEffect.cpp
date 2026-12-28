#include "Weather/RootGaleEffect.h"

#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "UObject/ConstructorHelpers.h"
#include "Weather/RootWeatherParticleComponent.h"
#include "Weather/RootWindComponent.h"

namespace
{
	// 돌풍이 가장 셀 때의 속도
	const FVector RootLeafVelocity(900.0, 324.0, -40.0);
	const FVector RootStreakVelocity(2300.0, 828.0, 0.0);
}

ARootGaleEffect::ARootGaleEffect()
{
	static ConstructorHelpers::FObjectFinder<UStaticMesh> LeafMesh(TEXT("/Game/Root/Art/Weather/SM_Weather_Leaf.SM_Weather_Leaf"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> WindMesh(TEXT("/Game/Root/Art/Weather/SM_Weather_Wind.SM_Weather_Wind"));

	Particles->SetStaticMesh(LeafMesh.Object);
	FRootWeatherParticleSettings& Leaf = Particles->Settings;
	Leaf.Count = 150;
	Leaf.Velocity = RootLeafVelocity;
	Leaf.Scale = FVector(0.2f);
	Leaf.ScaleVariation = 0.5f;
	Leaf.Extent = FVector(1300.0f, 1300.0f, 500.0f);
	Leaf.ThinDistance = 320.0f;
	Leaf.HideDistance = 110.0f;
	Leaf.SwayDistance = 60.0f;
	Leaf.SpinSpeed = 420.0f;
	Leaf.Color = FLinearColor(0.85f, 0.34f, 0.1f);
	Leaf.Glow = 0.7f;

	DetailParticles->SetStaticMesh(WindMesh.Object);
	FRootWeatherParticleSettings& Wind = DetailParticles->Settings;
	Wind.Count = 70;
	Wind.Velocity = RootStreakVelocity;
	Wind.Scale = FVector(6.0f, 0.5f, 1.4f);
	Wind.AlignAxis = FVector::ForwardVector;
	Wind.Color = FLinearColor(0.92f, 0.96f, 1.0f);
	Wind.Opacity = 0.16f;
}

void ARootGaleEffect::Tick(float DeltaTime)
{
	const float Gust = URootWindComponent::GetGust(GetWorld()->GetTimeSeconds());
	Particles->Settings.Velocity = RootLeafVelocity * Gust;
	DetailParticles->Settings.Velocity = RootStreakVelocity * Gust;

	Super::Tick(DeltaTime);
}
