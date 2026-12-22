#include "Combat/RootHealthComponent.h"

#include "GameFramework/Actor.h"

URootHealthComponent::URootHealthComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void URootHealthComponent::BeginPlay()
{
	Super::BeginPlay();

	Health = MaxHealth;
	GetOwner()->OnTakeAnyDamage.AddDynamic(this, &URootHealthComponent::HandleDamage);
}

void URootHealthComponent::Heal(float Amount)
{
	Health = FMath::Clamp(Health + Amount, 0.0f, MaxHealth);
}

void URootHealthComponent::RestoreFull()
{
	Health = MaxHealth;
}

void URootHealthComponent::SetMaxHealth(float NewMaxHealth)
{
	MaxHealth = NewMaxHealth;
	Health = NewMaxHealth;
}

void URootHealthComponent::HandleDamage(AActor* DamagedActor, float Damage, const UDamageType* DamageType,
	AController* InstigatedBy, AActor* DamageCauser)
{
	if (IsDepleted() || Damage <= 0.0f)
	{
		return;
	}

	Health = FMath::Max(Health - Damage, 0.0f);
	if (IsDepleted())
	{
		OnDepleted.Broadcast(InstigatedBy);
	}
}
