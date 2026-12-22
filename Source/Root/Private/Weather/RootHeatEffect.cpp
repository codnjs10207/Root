#include "Weather/RootHeatEffect.h"

ARootHeatEffect::ARootHeatEffect()
{
	ParticleCount = 150;
	ParticleVelocity = FVector(160.0f, 60.0f, 90.0f);
	ParticleScale = FVector(0.025f);
	ParticleColor = FLinearColor(1.0f, 0.25f, 0.05f);
}
