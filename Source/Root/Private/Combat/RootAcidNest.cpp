#include "Combat/RootAcidNest.h"

#include "Combat/RootAcidProjectile.h"
#include "Combat/RootHealthComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"

namespace
{
	// SKM_AcidNest의 입 위치에 있는 뼈 이름
	const FName RootAcidNestMouthBone(TEXT("mouth"));
}

ARootAcidNest::ARootAcidNest()
{
	GetCapsuleComponent()->InitCapsuleSize(70.0f, 70.0f);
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

	// 입 뼈가 없는 임시 메시에서는 몸 가운데 위쪽에서 발사
	const FVector SpawnLocation = GetMesh()->DoesSocketExist(RootAcidNestMouthBone)
		? GetMesh()->GetSocketLocation(RootAcidNestMouthBone)
		: GetActorLocation() + FVector(0.0f, 0.0f, 40.0f);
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
