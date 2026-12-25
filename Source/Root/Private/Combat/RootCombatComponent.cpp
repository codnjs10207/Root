#include "Combat/RootCombatComponent.h"

#include "Animation/AnimInstance.h"
#include "Animation/AnimMontage.h"
#include "Animation/AnimSequenceBase.h"
#include "Audio/RootAudioSubsystem.h"
#include "CollisionQueryParams.h"
#include "CollisionShape.h"
#include "Combat/RootArmoryComponent.h"
#include "Combat/RootHealthComponent.h"
#include "Combat/RootWeaponData.h"
#include "Components/SkeletalMeshComponent.h"
#include "Core/RootPlayerState.h"
#include "DayCycle/RootBatteryComponent.h"
#include "Effect/RootCameraShake.h"
#include "Effect/RootEffect.h"
#include "Engine/OverlapResult.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/RootMotionSource.h"
#include "Inventory/RootItemData.h"
#include "Kismet/GameplayStatics.h"
#include "Player/RootCharacter.h"
#include "Player/RootPlayerController.h"
#include "Skill/RootSkillComponent.h"
#include "TimerManager.h"
#include "UObject/ConstructorHelpers.h"

#define LOCTEXT_NAMESPACE "RootCombatComponent"

namespace
{
	constexpr float RootPoseBlendIn = 0.08f;
	constexpr float RootPoseBlendOut = 0.25f;

	// 맞는 순간의 게임 속도
	constexpr float RootHitStopSpeed = 0.05f;
	constexpr float RootHitFlashTime = 0.09f;

	// ABP_Unarmed에서 온몸을 바꾸는 슬롯
	const FName RootFullBodySlot(TEXT("DefaultSlot"));
}

URootCombatComponent::URootCombatComponent()
{
	PrimaryComponentTick.bCanEverTick = false;

	static ConstructorHelpers::FObjectFinder<UAnimSequenceBase> AttackFinder(
		TEXT("/Game/Characters/Mannequins/Anims/Unarmed/Attack/MM_Attack_01.MM_Attack_01"));
	static ConstructorHelpers::FObjectFinder<UAnimSequenceBase> GuardFinder(
		TEXT("/Game/Characters/Mannequins/Anims/Unarmed/Attack/MM_Attack_02.MM_Attack_02"));
	static ConstructorHelpers::FObjectFinder<UAnimSequenceBase> DashFinder(
		TEXT("/Game/Characters/Mannequins/Anims/Unarmed/Jump/MM_Dash.MM_Dash"));
	AttackAnimation = AttackFinder.Object;
	GuardAnimation = GuardFinder.Object;
	DashAnimation = DashFinder.Object;
}

ACharacter* URootCombatComponent::GetCharacter() const
{
	return CastChecked<ACharacter>(GetOwner());
}

ARootPlayerState* URootCombatComponent::GetRootPlayerState() const
{
	return GetCharacter()->GetPlayerState<ARootPlayerState>();
}

const URootWeaponData* URootCombatComponent::GetWeapon() const
{
	const ARootPlayerState* RootPlayerState = GetRootPlayerState();
	const URootItemData* Weapon = RootPlayerState ? RootPlayerState->GetArmory()->GetActiveWeapon() : nullptr;
	return Weapon ? Weapon->WeaponData : nullptr;
}

const FRootWeaponTier* URootCombatComponent::GetWeaponTier() const
{
	const ARootPlayerState* RootPlayerState = GetRootPlayerState();
	return RootPlayerState ? RootPlayerState->GetArmory()->GetTier(RootPlayerState->GetArmory()->GetActiveWeapon()) : nullptr;
}

int32 URootCombatComponent::GetMiningBonus() const
{
	const FRootWeaponTier* Tier = GetWeaponTier();
	return Tier ? Tier->MiningBonus : 0;
}

void URootCombatComponent::TryAttack()
{
	const double Now = GetWorld()->GetTimeSeconds();
	if (bGuarding || Now < NextAttackTime || Now < DashEndTime)
	{
		return;
	}
	const URootWeaponData* Weapon = GetWeapon();
	NextAttackTime = Now + (Weapon ? Weapon->AttackInterval : AttackInterval);

	// 카메라가 보는 쪽을 공격
	ACharacter* Character = GetCharacter();
	Character->SetActorRotation(FRotator(0.0f, Character->GetControlRotation().Yaw, 0.0f));

	// 달리면서 휘두르면 발이 미끄러져 보이므로 잠깐 늦춤. 공중에서는 뛰던 속도를 유지
	Character->GetCharacterMovement()->bOrientRotationToMovement = false;
	ARootCharacter* RootCharacter = Cast<ARootCharacter>(Character);
	if (RootCharacter && !Character->GetCharacterMovement()->IsFalling())
	{
		RootCharacter->SetSpeedModifier(RootCharacter, AttackMoveScale);
	}
	GetWorld()->GetTimerManager().SetTimer(SwingTimerHandle, this, &URootCombatComponent::EndSwing, AttackSwingTime, false);

	PlayAttackAnimation();
	OnAttackStarted.Broadcast();
	URootAudioSubsystem::Play(this, ERootSound::Swing, 0.6f, 0.08f);
	ConsumeBattery(AttackBatteryCost);
	GetWorld()->GetTimerManager().SetTimer(
		AttackHitTimerHandle, this, &URootCombatComponent::ApplyAttackHit, AttackHitDelay, false);
}

void URootCombatComponent::PlayAttackAnimation() const
{
	ACharacter* Character = GetCharacter();
	const FRootWeaponTier* Tier = GetWeaponTier();
	if (UAnimMontage* Montage = Tier && Tier->AttackMontage ? Tier->AttackMontage.Get() : AttackMontage.Get())
	{
		Character->PlayAnimMontage(Montage);
		return;
	}

	PlayAnimation(AttackAnimation, RootFullBodySlot, AttackAnimationStart, AttackAnimationRate, AttackSwingTime);
}

void URootCombatComponent::PlayGuardPose() const
{
	// 거의 멈춘 속도로 재생해, 멈추라고 할 때까지 한 자세로 있게 함
	constexpr float PoseRate = 0.001f;
	constexpr float Forever = 1000.0f;
	PlayAnimation(GuardAnimation, GuardSlot, GuardPoseTime, PoseRate, Forever);
}

void URootCombatComponent::PlayAnimation(UAnimSequenceBase* Animation, FName Slot, float Start, float Rate,
	float Duration) const
{
	UAnimInstance* AnimInstance = GetCharacter()->GetMesh()->GetAnimInstance();
	if (!AnimInstance || !Animation)
	{
		return;
	}

	// 모션에 들어 있는 전진은 빼고 제자리에서 재생. 실제 이동은 코드가 정함
	AnimInstance->SetRootMotionMode(ERootMotionMode::IgnoreRootMotion);

	// 필요한 부분이 끝나면 나머지 동작은 기다리지 않음
	const float BlendOutTrigger = FMath::Max((Animation->GetPlayLength() - Start) / Rate - Duration, 0.0f);
	AnimInstance->PlaySlotAnimationAsDynamicMontage(Animation, Slot, RootPoseBlendIn, RootPoseBlendOut, Rate, 1,
		BlendOutTrigger, Start);
}

void URootCombatComponent::EndSwing()
{
	ACharacter* Character = GetCharacter();
	Character->GetCharacterMovement()->bOrientRotationToMovement = true;
	if (ARootCharacter* RootCharacter = Cast<ARootCharacter>(Character))
	{
		RootCharacter->ClearSpeedModifier(RootCharacter);
	}
}

void URootCombatComponent::SetGuarding(bool bNewGuarding)
{
	if (bGuarding == bNewGuarding)
	{
		return;
	}
	bGuarding = bNewGuarding;

	if (bGuarding)
	{
		PlayGuardPose();
	}
	else if (UAnimInstance* AnimInstance = GetCharacter()->GetMesh()->GetAnimInstance())
	{
		AnimInstance->StopSlotAnimation(RootPoseBlendOut, GuardSlot);
	}

	OnGuardChanged.Broadcast(bGuarding);
}

void URootCombatComponent::ApplyAttackHit()
{
	const URootWeaponData* Weapon = GetWeapon();
	ACharacter* Character = GetCharacter();
	const FVector Center = Character->GetActorLocation() + Character->GetActorForwardVector() * (Weapon ? Weapon->AttackReach : AttackReach);

	FCollisionObjectQueryParams ObjectParams;
	ObjectParams.AddObjectTypesToQuery(ECC_Pawn);
	ObjectParams.AddObjectTypesToQuery(ECC_WorldDynamic);

	TArray<FOverlapResult> Overlaps;
	const FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(RootAttack), false, Character);
	GetWorld()->OverlapMultiByObjectType(Overlaps, Center, FQuat::Identity, ObjectParams,
		FCollisionShape::MakeSphere(Weapon ? Weapon->AttackRadius : AttackRadius), QueryParams);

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

	const FRootWeaponTier* Tier = GetWeaponTier();
	const ARootPlayerState* RootPlayerState = GetRootPlayerState();
	const float SkillBonus = RootPlayerState ? RootPlayerState->GetSkills()->GetBonus(ERootSkill::AttackPower) : 0.0f;
	const float Damage = (Tier ? Tier->AttackDamage : AttackDamage) * (1.0f + SkillBonus);

	for (AActor* HitActor : HitActors)
	{
		const FVector HitLocation = FMath::Lerp(HitActor->GetActorLocation(), Center, 0.5f);
		URootAudioSubsystem::PlayAt(this, ERootSound::Hit, HitLocation, 0.9f, 0.08f);
		ARootEffect::Spawn(this, ERootEffect::Hit, HitLocation, Character->GetActorRotation());
		ARootEffect::Flash(*HitActor, FLinearColor::White, 0.85f, RootHitFlashTime);
		UGameplayStatics::ApplyDamage(HitActor, Damage, Character->GetController(), Character, nullptr);
	}

	if (!HitActors.IsEmpty())
	{
		URootCameraShake::Shake(this, 0.32f);
		StartHitStop();
	}
}

void URootCombatComponent::StartHitStop()
{
	if (HitStopTime <= 0.0f)
	{
		return;
	}

	// 타이머도 함께 느려지므로 느려진 만큼 짧게 맞춤
	UGameplayStatics::SetGlobalTimeDilation(this, RootHitStopSpeed);
	GetWorld()->GetTimerManager().SetTimer(HitStopTimerHandle, FTimerDelegate::CreateWeakLambda(this, [this]()
	{
		UGameplayStatics::SetGlobalTimeDilation(this, 1.0f);
	}), HitStopTime * RootHitStopSpeed, false);
}

void URootCombatComponent::TryDash()
{
	const double Now = GetWorld()->GetTimeSeconds();
	// 대시는 땅을 박차고 나가는 동작이므로 공중에서는 막음
	if (Now < NextDashTime || GetCharacter()->GetCharacterMovement()->IsFalling())
	{
		return;
	}

	const ARootPlayerState* RootPlayerState = GetRootPlayerState();
	if (RootPlayerState && !RootPlayerState->GetBattery()->HasCharge(GetBatteryCost(DashBatteryCost)))
	{
		ARootPlayerController::ShowMessageTo(GetCharacter(), LOCTEXT("NoCharge", "배터리가 부족해 대시할 수 없습니다"));
		return;
	}
	NextDashTime = Now + DashInterval;
	DashEndTime = Now + DashDuration;
	InvulnerableUntil = Now + DashInvulnerableTime;

	// 이동 입력이 없으면 바라보는 쪽으로 대시
	ACharacter* Character = GetCharacter();
	FVector Direction = Character->GetLastMovementInputVector().GetSafeNormal2D();
	if (Direction.IsNearlyZero())
	{
		Direction = Character->GetActorForwardVector();
	}

	// 휘두르던 중이면 멈추고, 대시가 끝날 때까지 가는 쪽을 바라봄
	GetWorld()->GetTimerManager().ClearTimer(SwingTimerHandle);
	GetWorld()->GetTimerManager().ClearTimer(AttackHitTimerHandle);
	EndSwing();
	UCharacterMovementComponent* Movement = Character->GetCharacterMovement();
	Movement->bOrientRotationToMovement = false;
	Character->SetActorRotation(Direction.Rotation());

	// 바닥의 마찰과 관계없이 정한 시간 동안 정한 거리를 감. 낭떠러지에서는 평소처럼 떨어짐
	const TSharedPtr<FRootMotionSource_ConstantForce> DashMotion = MakeShared<FRootMotionSource_ConstantForce>();
	DashMotion->InstanceName = TEXT("Dash");
	DashMotion->AccumulateMode = ERootMotionAccumulateMode::Override;
	DashMotion->Priority = 5;
	DashMotion->Force = Direction * (DashDistance / DashDuration);
	DashMotion->Duration = DashDuration;
	DashMotion->Settings.SetFlag(ERootMotionSourceSettingsFlags::IgnoreZAccumulate);
	DashMotion->FinishVelocityParams.Mode = ERootMotionFinishVelocityMode::ClampVelocity;
	DashMotion->FinishVelocityParams.ClampVelocity = Movement->MaxWalkSpeed;
	Movement->ApplyRootMotionSource(DashMotion);

	PlayAnimation(DashAnimation, RootFullBodySlot, DashAnimationStart, DashAnimationRate, DashPoseTime);
	GetWorld()->GetTimerManager().SetTimer(DashTimerHandle, this, &URootCombatComponent::EndDash, DashDuration, false);
	URootAudioSubsystem::Play(this, ERootSound::Dash, 0.7f, 0.05f);
	ConsumeBattery(DashBatteryCost);
}

void URootCombatComponent::EndDash()
{
	GetCharacter()->GetCharacterMovement()->bOrientRotationToMovement = true;

	// 대시가 방패 자세를 밀어내므로, 아직 방어 중이면 다시 들게 함
	if (bGuarding)
	{
		PlayGuardPose();
	}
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

float URootCombatComponent::GetBatteryCost(float Cost) const
{
	const ARootPlayerState* RootPlayerState = GetRootPlayerState();
	const float Saving = RootPlayerState ? RootPlayerState->GetSkills()->GetBonus(ERootSkill::BatteryEfficiency) : 0.0f;
	return Cost * FMath::Max(1.0f - Saving, 0.0f);
}

void URootCombatComponent::ConsumeBattery(float Cost) const
{
	if (const ARootPlayerState* RootPlayerState = GetRootPlayerState())
	{
		RootPlayerState->GetBattery()->Consume(GetBatteryCost(Cost));
	}
}

#undef LOCTEXT_NAMESPACE
