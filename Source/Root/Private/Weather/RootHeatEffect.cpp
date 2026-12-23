#include "Weather/RootHeatEffect.h"

#include "Engine/StaticMesh.h"
#include "UObject/ConstructorHelpers.h"
#include "Weather/RootWeatherParticleComponent.h"

ARootHeatEffect::ARootHeatEffect()
{
	static ConstructorHelpers::FObjectFinder<UStaticMesh> EmberMesh(TEXT("/Game/Root/Art/Weather/SM_Weather_Ember.SM_Weather_Ember"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> WindMesh(TEXT("/Game/Root/Art/Weather/SM_Weather_Wind.SM_Weather_Wind"));

	Particles->SetStaticMesh(EmberMesh.Object);
	FRootWeatherParticleSettings& Ember = Particles->Settings;
	Ember.Count = 420;
	Ember.Velocity = FVector(280.0f, 100.0f, 70.0f);
	Ember.Scale = FVector(0.08f);
	Ember.ScaleVariation = 0.6f;
	Ember.SwayDistance = 30.0f;
	Ember.SpinSpeed = 200.0f;
	Ember.Color = FLinearColor(1.0f, 0.22f, 0.03f);
	Ember.Glow = 1.8f;

	// 길이 100cm 띠를 바람 방향으로 늘인 열풍
	DetailParticles->SetStaticMesh(WindMesh.Object);
	FRootWeatherParticleSettings& Wind = DetailParticles->Settings;
	Wind.Count = 45;
	Wind.Velocity = FVector(1500.0f, 540.0f, 40.0f);
	Wind.Scale = FVector(5.0f, 0.5f, 1.2f);
	Wind.AlignAxis = FVector::ForwardVector;
	Wind.Color = FLinearColor(1.0f, 0.62f, 0.35f);
	Wind.Opacity = 0.1f;
}
