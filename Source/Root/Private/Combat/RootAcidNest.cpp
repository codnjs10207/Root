#include "Combat/RootAcidNest.h"

#include "Combat/RootAcidProjectile.h"
#include "Combat/RootHealthComponent.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"

ARootAcidNest::ARootAcidNest()
{
	ProjectileClass = ARootAcidProjectile::StaticClass();
	GetCharacterMovement()->MaxWalkSpeed = 0.0f;
	Health->SetMaxHealth(100.0f);

	SightRadius = 1200.0f;
	AttackRange = 1200.0f;
	AttackDamage = 8.0f;
	AttackInterval = 2.5f;
}

void ARootAcidNest::PerformAttack(APawn* Target)
{
	if (!ProjectileClass)
	{
		return;
	}

	const FVector SpawnLocation = GetActorLocation() + FVector(0.0f, 0.0f, 40.0f);
	const FRotator SpawnRotation = (Target->GetActorLocation() - SpawnLocation).Rotation();

	FActorSpawnParameters SpawnParameters;
	SpawnParameters.Owner = this;
	SpawnParameters.Instigator = this;
	SpawnParameters.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	if (ARootAcidProjectile* Projectile =
		GetWorld()->SpawnActor<ARootAcidProjectile>(ProjectileClass, SpawnLocation, SpawnRotation, SpawnParameters))
	{
		Projectile->SetDamage(AttackDamage);
	}
}
