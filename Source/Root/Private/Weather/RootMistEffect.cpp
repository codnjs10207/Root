#include "Weather/RootMistEffect.h"

#include "Engine/StaticMesh.h"
#include "UObject/ConstructorHelpers.h"
#include "Weather/RootWeatherParticleComponent.h"

ARootMistEffect::ARootMistEffect()
{
	static ConstructorHelpers::FObjectFinder<UStaticMesh> GlowMesh(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> WispMesh(TEXT("/Game/Root/Art/Weather/SM_Weather_Wind.SM_Weather_Wind"));

	Particles->SetStaticMesh(GlowMesh.Object);
	FRootWeatherParticleSettings& Glow = Particles->Settings;
	Glow.Count = 90;
	Glow.Velocity = FVector(14.0f, 9.0f, 6.0f);
	Glow.Scale = FVector(0.03f);
	Glow.ScaleVariation = 0.6f;
	Glow.Extent = FVector(1100.0f, 1100.0f, 420.0f);
	Glow.SwayDistance = 45.0f;
	Glow.Color = FLinearColor(1.0f, 0.86f, 0.5f);
	Glow.Glow = 2.2f;
	Glow.Opacity = 0.8f;

	// 길이 100cm 띠를 길게 늘여 천천히 흐르는 안개 줄기로 씀
	DetailParticles->SetStaticMesh(WispMesh.Object);
	FRootWeatherParticleSettings& Wisp = DetailParticles->Settings;
	Wisp.Count = 36;
	Wisp.Velocity = FVector(70.0f, 24.0f, 0.0f);
	Wisp.Scale = FVector(8.0f, 1.2f, 1.6f);
	Wisp.Extent = FVector(1600.0f, 1600.0f, 260.0f);
	Wisp.AlignAxis = FVector::ForwardVector;
	Wisp.Color = FLinearColor(0.8f, 0.86f, 0.9f);
	Wisp.Opacity = 0.025f;
}
