#include "Combat/RootCombatComponent.h"

#include "Animation/AnimMontage.h"
#include "CollisionQueryParams.h"
#include "CollisionShape.h"
#include "Combat/RootHealthComponent.h"
#include "Core/RootPlayerState.h"
#include "DayCycle/RootBatteryComponent.h"
#include "Engine/OverlapResult.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "Kismet/GameplayStatics.h"
#include "Quest/RootQuestComponent.h"
#include "Skill/RootSkillComponent.h"
#include "TimerManager.h"

URootCombatComponent::URootCombatComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

ACharacter* URootCombatComponent::GetCharacter() const
{
	return CastChecked<ACharacter>(GetOwner());
}

ARootPlayerState* URootCombatComponent::GetRootPlayerState() const
{
	return GetCharacter()->GetPlayerState<ARootPlayerState>();
}

const FRootWeaponTier* URootCombatComponent::GetCurrentWeaponTier() const
{
	// 0단계가 기본 무기이므로 배열의 인덱스는 하나 작음
	const ARootPlayerState* RootPlayerState = GetRootPlayerState();
	const int32 TierIndex = RootPlayerState ? RootPlayerState->GetWeaponTier() - 1 : INDEX_NONE;
	return WeaponTiers.IsValidIndex(TierIndex) ? &WeaponTiers[TierIndex] : nullptr;
}

const FRootWeaponTier* URootCombatComponent::GetNextWeaponTier() const
{
	const ARootPlayerState* RootPlayerState = GetRootPlayerState();
	const int32 TierIndex = RootPlayerState ? RootPlayerState->GetWeaponTier() : INDEX_NONE;
	return WeaponTiers.IsValidIndex(TierIndex) ? &WeaponTiers[TierIndex] : nullptr;
}

void URootCombatComponent::UpgradeWeapon()
{
	const FRootWeaponTier* NextTier = GetNextWeaponTier();
	if (NextTier && GetRootPlayerState()->GetInventory()->RemoveItems(NextTier->Cost))
	{
		GetRootPlayerState()->SetWeaponTier(GetRootPlayerState()->GetWeaponTier() + 1);
		URootQuestComponent::Report(this, ERootQuestGoal::Upgrade);
	}
}

int32 URootCombatComponent::GetMiningBonus() const
{
	const FRootWeaponTier* Tier = GetCurrentWeaponTier();
	return Tier ? Tier->MiningBonus : 0;
}

void URootCombatComponent::TryAttack()
{
	const double Now = GetWorld()->GetTimeSeconds();
	if (bGuarding || Now < NextAttackTime)
	{
		return;
	}
	NextAttackTime = Now + AttackInterval;

	// 카메라가 보는 쪽을 공격
	ACharacter* Character = GetCharacter();
	Character->SetActorRotation(FRotator(0.0f, Character->GetControlRotation().Yaw, 0.0f));

	const FRootWeaponTier* Tier = GetCurrentWeaponTier();
	if (UAnimMontage* Montage = Tier && Tier->AttackMontage ? Tier->AttackMontage.Get() : AttackMontage.Get())
	{
		Character->PlayAnimMontage(Montage);
	}

	OnAttackStarted.Broadcast();
	ConsumeBattery(AttackBatteryCost);
	GetWorld()->GetTimerManager().SetTimer(
		AttackHitTimerHandle, this, &URootCombatComponent::ApplyAttackHit, AttackHitDelay, false);
}

void URootCombatComponent::SetGuarding(bool bNewGuarding)
{
	if (bGuarding != bNewGuarding)
	{
		bGuarding = bNewGuarding;
		OnGuardChanged.Broadcast(bGuarding);
	}
}

void URootCombatComponent::ApplyAttackHit()
{
	ACharacter* Character = GetCharacter();
	const FVector Center = Character->GetActorLocation() + Character->GetActorForwardVector() * AttackReach;

	FCollisionObjectQueryParams ObjectParams;
	ObjectParams.AddObjectTypesToQuery(ECC_Pawn);
	ObjectParams.AddObjectTypesToQuery(ECC_WorldDynamic);

	TArray<FOverlapResult> Overlaps;
	const FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(RootAttack), false, Character);
	GetWorld()->OverlapMultiByObjectType(Overlaps, Center, FQuat::Identity, ObjectParams,
		FCollisionShape::MakeSphere(AttackRadius), QueryParams);

	// 액터 하나에 콜리전이 여러 개여도 한 번만 맞게 함
	TSet<AActor*> HitActors;
	for (const FOverlapResult& Overlap : Overlaps)
	{
		AActor* HitActor = Overlap.GetActor();
		const APawn* HitPawn = Cast<APawn>(HitActor);
		const bool bIsPlayer = HitPawn && HitPawn->IsPlayerControlled();
		if (HitActor && !bIsPlayer && HitActor->FindComponentByClass<URootHealthComponent>())
		{
			HitActors.Add(HitActor);
		}
	}

	const FRootWeaponTier* Tier = GetCurrentWeaponTier();
	const ARootPlayerState* RootPlayerState = GetRootPlayerState();
	const float SkillBonus = RootPlayerState ? RootPlayerState->GetSkills()->GetBonus(ERootSkill::AttackPower) : 0.0f;
	const float Damage = (Tier ? Tier->AttackDamage : AttackDamage) * (1.0f + SkillBonus);

	for (AActor* HitActor : HitActors)
	{
		UGameplayStatics::ApplyDamage(HitActor, Damage, Character->GetController(), Character, nullptr);
	}
}

void URootCombatComponent::TryDash()
{
	const double Now = GetWorld()->GetTimeSeconds();
	if (Now < NextDashTime)
	{
		return;
	}
	NextDashTime = Now + DashInterval;
	InvulnerableUntil = Now + DashInvulnerableTime;

	// 이동 입력이 없으면 바라보는 쪽으로 대시
	ACharacter* Character = GetCharacter();
	FVector Direction = Character->GetLastMovementInputVector().GetSafeNormal2D();
	if (Direction.IsNearlyZero())
	{
		Direction = Character->GetActorForwardVector();
	}

	Character->LaunchCharacter(Direction * DashSpeed, true, false);
	ConsumeBattery(DashBatteryCost);
}

float URootCombatComponent::ModifyIncomingDamage(float Damage) const
{
	if (GetWorld()->GetTimeSeconds() < InvulnerableUntil)
	{
		return 0.0f;
	}

	const ARootPlayerState* RootPlayerState = GetRootPlayerState();
	const float Defense = RootPlayerState ? RootPlayerState->GetSkills()->GetBonus(ERootSkill::Defense) : 0.0f;
	const float ReducedDamage = Damage * FMath::Max(1.0f - Defense, 0.0f);
	return bGuarding ? ReducedDamage * GuardDamageScale : ReducedDamage;
}

void URootCombatComponent::ConsumeBattery(float Cost) const
{
	if (const ARootPlayerState* RootPlayerState = GetRootPlayerState())
	{
		const float Saving = RootPlayerState->GetSkills()->GetBonus(ERootSkill::BatteryEfficiency);
		RootPlayerState->GetBattery()->Consume(Cost * FMath::Max(1.0f - Saving, 0.0f));
	}
}
