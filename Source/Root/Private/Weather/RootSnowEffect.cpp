#include "Weather/RootSnowEffect.h"

ARootSnowEffect::ARootSnowEffect()
{
	ParticleCount = 350;
	ParticleVelocity = FVector(90.0f, 40.0f, -160.0f);
	ParticleScale = FVector(0.035f);
	ParticleColor = FLinearColor(0.3f, 0.7f, 1.0f);
}
