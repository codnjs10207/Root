#include "Combat/RootCombatComponent.h"

#include "Achievement/RootAchievements.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimMontage.h"
#include "Animation/AnimSequenceBase.h"
#include "Audio/RootAudioSubsystem.h"
#include "CollisionQueryParams.h"
#include "CollisionShape.h"
#include "Combat/RootArmoryComponent.h"
#include "Combat/RootChainBolt.h"
#include "Combat/RootEnemy.h"
#include "Combat/RootHealthComponent.h"
#include "Combat/RootHitReaction.h"
#include "Combat/RootRivetProjectile.h"
#include "Components/PrimitiveComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Core/RootPlayerState.h"
#include "DayCycle/RootBatteryComponent.h"
#include "Effect/RootCameraShake.h"
#include "Effect/RootEffect.h"
#include "Engine/HitResult.h"
#include "Engine/OverlapResult.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/RootMotionSource.h"
#include "Inventory/RootItemData.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/App.h"
#include "Player/RootCharacter.h"
#include "Player/RootPlayerController.h"
#include "Player/RootViewComponent.h"
#include "Skill/RootSkillComponent.h"
#include "Sound/SoundBase.h"
#include "TimerManager.h"
#include "UObject/ConstructorHelpers.h"

#define LOCTEXT_NAMESPACE "RootCombatComponent"

namespace
{
	constexpr float RootPoseBlendIn = 0.08f;
	constexpr float RootPoseBlendOut = 0.25f;

	// 맞는 순간의 게임 속도
	constexpr float RootHitStopSpeed = 0.02f;
	constexpr float RootChainFlashTime = 0.09f;

	// 맞은 것의 가장자리가 달아오르는 색
	const FLinearColor RootRimColor(1.0f, 0.5f, 0.2f);

	// 몸이 무거운 적이 밀리는 정도와, 적을 쓰러뜨릴 때 화면이 더 크게 밀리는 정도
	constexpr float RootHeavyReaction = 0.35f;
	constexpr float RootCriticalReaction = 1.35f;
	constexpr float RootFinishKick = 2.1f;

	// 겉으로 보이는 몸이 콜리전보다 커서 그만큼 앞에서 터짐. 높이는 휘두르는 손에 맞춤
	constexpr double RootHitSurfaceGap = 18.0;
	constexpr double RootHitHeight = 15.0;

	const FLinearColor RootCriticalColor(1.0f, 0.5f, 0.05f);

	// 총구가 캐릭터 중심에서 앞과 위로 떨어진 거리
	constexpr float RootMuzzleForward = 55.0f;
	constexpr float RootMuzzleHeight = 15.0f;

	// 정면에서 이 각도 안에 있는 적은 알아서 겨눔
	constexpr float RootAimAssistAngle = 16.0f;

	// 바닥에 거의 묻힌 광석도 리벳이 바닥보다 먼저 닿도록 겨누는 가장 낮은 높이
	constexpr float RootLowAimHeight = 14.0f;

	// 1인칭에서 휘두르는 높이. 캐릭터 중심에서 잼
	constexpr double RootViewSwingHeight = 20.0;

	// 1인칭에서 리벳이 나오는 자리와 총구의 불꽃. 눈에서 보는 쪽, 오른쪽, 위로 떨어진 거리
	// 벽에 붙어 서도 총알이 벽 너머에서 나오지 않도록 몸 안에서 쏨
	const FVector RootViewMuzzle(18.0, 12.0, -12.0);
	const FVector RootViewMuzzleFlash(110.0, 78.0, 8.0);
	constexpr float RootViewAimRadius = 12.0f;
	constexpr double RootViewMinAimDistance = 40.0;

	// ABP_Unarmed에서 온몸을 바꾸는 슬롯
	const FName RootFullBodySlot(TEXT("DefaultSlot"));
}

URootCombatComponent::URootCombatComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = false;

	static ConstructorHelpers::FObjectFinder<UAnimSequenceBase> AttackFinder(
		TEXT("/Game/Characters/Mannequins/Anims/Unarmed/Attack/MM_Attack_01.MM_Attack_01"));
	static ConstructorHelpers::FObjectFinder<UAnimSequenceBase> GuardFinder(
		TEXT("/Game/Characters/Mannequins/Anims/Unarmed/Attack/MM_Attack_02.MM_Attack_02"));
	static ConstructorHelpers::FObjectFinder<UAnimSequenceBase> DashFinder(
		TEXT("/Game/Characters/Mannequins/Anims/Unarmed/Jump/MM_Dash.MM_Dash"));
	AttackMotion.Animation = AttackFinder.Object;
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
	const FRootAttackMotion& Motion = GetMotion(Weapon);
	const float Interval = Weapon ? Weapon->AttackInterval : AttackInterval;
	NextAttackTime = Now + Interval;

	// 카메라가 보는 쪽을 공격
	ACharacter* Character = GetCharacter();
	Character->SetActorRotation(FRotator(0.0f, Character->GetControlRotation().Yaw, 0.0f));

	// 달리면서 휘두르면 발이 미끄러져 보이므로 잠깐 늦춤. 공중에서는 뛰던 속도를 유지
	Character->GetCharacterMovement()->bOrientRotationToMovement = false;
	ARootCharacter* RootCharacter = Cast<ARootCharacter>(Character);
	const bool bShoots = Weapon && Weapon->ShotRange > 0.0f;
	if (RootCharacter && !bShoots && !Character->GetCharacterMovement()->IsFalling())
	{
		RootCharacter->SetSpeedModifier(RootCharacter, AttackMoveScale);
		ARootEffect::Spawn(this, ERootEffect::Step, Character->GetCharacterMovement()->GetActorFeetLocation(), Character->GetActorRotation());
	}
	GetWorld()->GetTimerManager().SetTimer(SwingTimerHandle, this, &URootCombatComponent::EndSwing, Motion.SwingTime, false);

	PlayAttackAnimation(Weapon);
	OnAttackStarted.Broadcast(Motion);
	if (Weapon && Weapon->AttackSound)
	{
		GetWorld()->GetSubsystem<URootAudioSubsystem>()->PlaySoundAt(Weapon->AttackSound, Character->GetActorLocation());
	}
	else
	{
		URootAudioSubsystem::Play(this, ERootSound::Swing, 0.6f, 0.08f);
	}

	// 빠른 무기가 배터리를 더 빨리 닳게 하지 않도록 공격 간격에 맞춰 씀
	ConsumeBattery(AttackBatteryCost * Interval / AttackInterval);
	GetWorld()->GetTimerManager().SetTimer(
		AttackHitTimerHandle, this, &URootCombatComponent::ApplyAttackHit, Motion.HitDelay, false);
}

const FRootAttackMotion& URootCombatComponent::GetMotion(const URootWeaponData* Weapon) const
{
	return Weapon && Weapon->Motion.Animation ? Weapon->Motion : AttackMotion;
}

float URootCombatComponent::GetAttackDamage() const
{
	const FRootWeaponTier* Tier = GetWeaponTier();
	const ARootPlayerState* RootPlayerState = GetRootPlayerState();
	const float SkillBonus = RootPlayerState ? RootPlayerState->GetSkills()->GetBonus(ERootSkill::AttackPower) : 0.0f;
	return (Tier ? Tier->AttackDamage : AttackDamage) * (1.0f + SkillBonus);
}

void URootCombatComponent::PlayAttackAnimation(const URootWeaponData* Weapon) const
{
	ACharacter* Character = GetCharacter();
	const FRootWeaponTier* Tier = GetWeaponTier();
	if (UAnimMontage* Montage = Tier && Tier->AttackMontage ? Tier->AttackMontage.Get() : AttackMontage.Get())
	{
		Character->PlayAnimMontage(Montage);
		return;
	}

	// 쏘는 무기는 걸으면서 쓰므로 상체만 움직임
	const FRootAttackMotion& Motion = GetMotion(Weapon);
	const FName Slot = Weapon && Weapon->ShotRange > 0.0f ? GuardSlot : RootFullBodySlot;
	PlayAnimation(Motion.Animation, Slot, Motion.Start, Motion.Rate, Motion.SwingTime);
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
	Character->GetCharacterMovement()->bOrientRotationToMovement = !FindFirstPersonView();
	if (ARootCharacter* RootCharacter = Cast<ARootCharacter>(Character))
	{
		RootCharacter->ClearSpeedModifier(RootCharacter);
	}
}

bool URootCombatComponent::IsBusy() const
{
	return bGuarding || GetWorld()->GetTimerManager().IsTimerActive(SwingTimerHandle)
		|| GetWorld()->GetTimeSeconds() < DashEndTime;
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

bool URootCombatComponent::IsAttackTarget(const AActor* Actor)
{
	const APawn* Pawn = Cast<APawn>(Actor);
	const bool bIsPlayer = Pawn && Pawn->IsPlayerControlled();
	return Actor && !bIsPlayer && Actor->FindComponentByClass<URootHealthComponent>();
}

void URootCombatComponent::ApplyAttackHit()
{
	const URootWeaponData* Weapon = GetWeapon();
	if (Weapon && Weapon->ShotRange > 0.0f)
	{
		Shoot(*Weapon);
		return;
	}

	ACharacter* Character = GetCharacter();
	const URootViewComponent* View = FindFirstPersonView();

	// 1인칭에서는 올려다보거나 내려다보는 곳을 때림
	const FVector Forward = View ? View->GetEyeDirection() : Character->GetActorForwardVector();
	const FVector Start = Character->GetActorLocation() + FVector(0.0, 0.0, View ? RootViewSwingHeight : 0.0);
	const FVector Center = Start + Forward * (Weapon ? Weapon->AttackReach : AttackReach);

	FCollisionObjectQueryParams ObjectParams;
	ObjectParams.AddObjectTypesToQuery(ECC_Pawn);
	ObjectParams.AddObjectTypesToQuery(ECC_WorldDynamic);

	TArray<FOverlapResult> Overlaps;
	const FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(RootAttack), false, Character);
	GetWorld()->OverlapMultiByObjectType(Overlaps, Center, FQuat::Identity, ObjectParams,
		FCollisionShape::MakeSphere(Weapon ? Weapon->AttackRadius : AttackRadius), QueryParams);

	// 액터 하나에 콜리전이 여러 개여도 한 번만 맞게 함
	TArray<AActor*> Targets;
	for (const FOverlapResult& Overlap : Overlaps)
	{
		if (IsAttackTarget(Overlap.GetActor()))
		{
			Targets.AddUnique(Overlap.GetActor());
		}
	}
	HitTargets(Targets, Center, Weapon, GetAttackDamage());
}

void URootCombatComponent::Shoot(const URootWeaponData& Weapon)
{
	ACharacter* Character = GetCharacter();
	if (const URootViewComponent* View = FindFirstPersonView())
	{
		const FVector Muzzle = View->GetPointFromEye(RootViewMuzzle);
		const FVector Direction = FindViewShotDirection(*View, Muzzle, Weapon.ShotRange);
		ARootRivetProjectile::Launch(*this, Muzzle, Direction, Weapon, GetAttackDamage());
		ARootEffect::Spawn(this, ERootEffect::Muzzle, View->GetPointFromEye(RootViewMuzzleFlash), Direction.Rotation());
		return;
	}

	// 벽에 붙어 서도 총알이 벽 너머에서 나오지 않도록 몸 안에서 쏨
	const FVector Start = Character->GetActorLocation() + FVector(0.0f, 0.0f, RootMuzzleHeight);
	const FVector Direction = FindShotDirection(Start, Weapon.ShotRange);
	ARootRivetProjectile::Launch(*this, Start, Direction, Weapon, GetAttackDamage());
	ARootEffect::Spawn(this, ERootEffect::Muzzle, Start + Character->GetActorForwardVector() * RootMuzzleForward, Direction.Rotation());
}

FVector URootCombatComponent::FindShotDirection(const FVector& Start, float Range) const
{
	const ACharacter* Character = GetCharacter();
	const FVector Forward = Character->GetActorForwardVector();

	FCollisionObjectQueryParams ObjectParams;
	ObjectParams.AddObjectTypesToQuery(ECC_Pawn);
	ObjectParams.AddObjectTypesToQuery(ECC_WorldDynamic);
	TArray<FOverlapResult> Overlaps;
	const FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(RootAim), false, Character);
	GetWorld()->OverlapMultiByObjectType(Overlaps, Start, FQuat::Identity, ObjectParams, FCollisionShape::MakeSphere(Range), QueryParams);

	FVector Direction = Forward;
	const float MinAlignment = FMath::Cos(FMath::DegreesToRadians(RootAimAssistAngle));
	float BestAlignment = MinAlignment;
	bool bFoundEnemy = false;
	for (const FOverlapResult& Overlap : Overlaps)
	{
		const AActor* Target = Overlap.GetActor();
		if (!IsAttackTarget(Target))
		{
			continue;
		}

		// 높이가 달라도 겨누도록 좌우 각도만 비교
		FVector ToTarget = Target->GetActorLocation() - Start;
		const float Alignment = FVector::DotProduct(ToTarget.GetSafeNormal2D(), Forward);

		// 광석은 적이 없을 때만 겨누고, 원점의 높이가 저마다 다르므로 보이는 몸통의 가운데를 겨눔
		const bool bEnemy = Target->IsA<APawn>();
		if (!bEnemy)
		{
			const FBox Bounds = Target->GetComponentsBoundingBox();
			ToTarget.Z = Bounds.Min.Z + FMath::Max(Bounds.GetSize().Z * 0.5, RootLowAimHeight) - Start.Z;
		}

		const float NeededAlignment = bEnemy && !bFoundEnemy ? MinAlignment : BestAlignment;
		if (Alignment > NeededAlignment && (bEnemy || !bFoundEnemy))
		{
			bFoundEnemy = bEnemy;
			BestAlignment = Alignment;
			Direction = ToTarget.GetSafeNormal();
		}
	}
	return Direction;
}

const URootViewComponent* URootCombatComponent::FindFirstPersonView() const
{
	const ARootCharacter* RootCharacter = Cast<ARootCharacter>(GetOwner());
	return RootCharacter && RootCharacter->IsFirstPerson() ? RootCharacter->GetView() : nullptr;
}

FVector URootCombatComponent::FindViewShotDirection(const URootViewComponent& View, const FVector& Muzzle, float Range) const
{
	const FVector Eye = View.GetEyeLocation();
	const FVector Forward = View.GetEyeDirection();
	const FVector End = Eye + Forward * Range;
	const FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(RootViewAim), false, GetOwner());

	// 화면 가운데의 점이 닿는 벽이나 바닥. 줍는 아이템처럼 몸을 막지 않는 것은 지나감 (ARootRivetProjectile::Tick과 같음)
	FCollisionObjectQueryParams ObjectParams;
	ObjectParams.AddObjectTypesToQuery(ECC_WorldStatic);
	ObjectParams.AddObjectTypesToQuery(ECC_WorldDynamic);
	TArray<FHitResult> Hits;
	GetWorld()->LineTraceMultiByObjectType(Hits, Eye, End, ObjectParams, QueryParams);
	const FHitResult* Wall = Hits.FindByPredicate([](const FHitResult& Hit)
	{
		return Hit.GetComponent() && Hit.GetComponent()->GetCollisionResponseToChannel(ECC_Pawn) == ECR_Block;
	});
	FVector AimPoint = Wall ? FVector(Wall->ImpactPoint) : End;
	const double WallDistance = FVector::Dist(Eye, AimPoint);

	// 점에서 조금 벗어난 적도 맞게 함
	FCollisionObjectQueryParams TargetParams;
	TargetParams.AddObjectTypesToQuery(ECC_Pawn);
	TargetParams.AddObjectTypesToQuery(ECC_WorldDynamic);
	TArray<FHitResult> TargetHits;
	GetWorld()->SweepMultiByObjectType(TargetHits, Eye, End, FQuat::Identity, TargetParams,
		FCollisionShape::MakeSphere(RootViewAimRadius), QueryParams);
	const FHitResult* Target = TargetHits.FindByPredicate([WallDistance](const FHitResult& Hit)
	{
		return !Hit.bStartPenetrating && Hit.Distance <= WallDistance && IsAttackTarget(Hit.GetActor());
	});
	if (Target)
	{
		AimPoint = Target->ImpactPoint;
	}

	// 코앞을 보고 쏘면 총구가 옆을 향하므로 보는 쪽으로 그대로 쏨
	return FVector::DotProduct(AimPoint - Muzzle, Forward) > RootViewMinAimDistance ? (AimPoint - Muzzle).GetSafeNormal() : Forward;
}

void URootCombatComponent::HitTargets(const TArray<AActor*>& Targets, const FVector& HitOrigin, const URootWeaponData* Weapon,
	float Damage)
{
	if (Targets.IsEmpty())
	{
		return;
	}

	// 피해를 주면 사라지는 액터가 있으므로 번개를 먼저 옮김
	if (Weapon && Weapon->ChainCount > 0)
	{
		ChainLightning(*Targets[0], Targets, *Weapon, Damage * Weapon->ChainDamageScale);
	}
	const FVector HitDirection = Targets[0]->GetActorLocation() - GetOwner()->GetActorLocation();
	bool bFinished = false;
	for (AActor* Target : Targets)
	{
		if (IsValid(Target))
		{
			bFinished |= HitTarget(*Target, FindHitLocation(*Target, HitOrigin), Weapon, Damage);
		}
	}

	if (Weapon && Weapon->HitSound)
	{
		GetWorld()->GetSubsystem<URootAudioSubsystem>()->PlaySoundAt(Weapon->HitSound, HitOrigin);
	}
	const bool bStrong = Weapon && Weapon->Knockback > 0.0f;
	URootCameraShake::Shake(this, bFinished ? 0.55f : bStrong ? 0.4f : 0.2f);
	URootCameraShake::Kick(this, HitDirection, bFinished ? RootFinishKick : 1.0f);
	StartHitStop(bFinished ? FinishHitStopScale : 1.0f);
}

FVector URootCombatComponent::FindHitLocation(const AActor& Target, const FVector& HitOrigin) const
{
	// 몸속에서 터지면 섬광과 불티가 몸에 가려짐
	const FVector Start = GetOwner()->GetActorLocation() + FVector(0.0, 0.0, RootHitHeight);
	FVector Surface;
	const double Distance = Target.ActorGetDistanceToCollision(Start, ECC_Pawn, Surface);
	if (Distance <= 0.0)
	{
		return FMath::Lerp(Target.GetActorLocation(), HitOrigin, 0.5);
	}
	return Surface + (Start - Surface) / Distance * FMath::Min(RootHitSurfaceGap, Distance * 0.5);
}

bool URootCombatComponent::HitTarget(AActor& Target, const FVector& HitLocation, const URootWeaponData* Weapon, float Damage)
{
	ACharacter* Character = GetCharacter();
	const bool bCritical = Weapon && FMath::FRand() < Weapon->CriticalChance;

	URootAudioSubsystem::PlayAt(this, ERootSound::Hit, HitLocation, bCritical ? 1.2f : 0.9f, 0.08f);
	ARootEffect::Spawn(this, ERootEffect::Hit, HitLocation, Character->GetActorRotation());
	if (bCritical)
	{
		ARootEffect::Spawn(this, ERootEffect::Hit, HitLocation + FVector(0.0f, 0.0f, 25.0f), FRotator(60.0f, Character->GetActorRotation().Yaw, 0.0f));
	}

	// 느려진 동안 덮이는 색이 지워지지 않도록 달아오르는 빛을 먼저 보여 줌
	ARootEnemy* Enemy = Cast<ARootEnemy>(&Target);
	const float Reaction = (Enemy && Enemy->IsHeavy() ? RootHeavyReaction : 1.0f) * (bCritical ? RootCriticalReaction : 1.0f);
	URootHitReaction::Play(Target, Target.GetActorLocation() - Character->GetActorLocation(),
		bCritical ? RootCriticalColor : RootRimColor, Reaction);
	if (Weapon && Weapon->SlowTime > 0.0f)
	{
		ARootEffect::Spawn(this, ERootEffect::Frost, HitLocation, Character->GetActorRotation());
	}
	if (Enemy && Weapon)
	{
		if (Weapon->SlowTime > 0.0f)
		{
			Enemy->Slow(Weapon->SlowScale, Weapon->SlowTime, Weapon->EffectColor);
		}
		if (Weapon->Knockback > 0.0f)
		{
			Enemy->KnockBack((Enemy->GetActorLocation() - Character->GetActorLocation()).GetSafeNormal2D() * Weapon->Knockback);
		}
	}

	// 쓰러진 적은 바로 사라지므로 내구도를 먼저 찾아 둠
	const URootHealthComponent* Health = Target.FindComponentByClass<URootHealthComponent>();
	UGameplayStatics::ApplyDamage(&Target, bCritical ? Damage * Weapon->CriticalScale : Damage, Character->GetController(), Character, nullptr);
	return Enemy && Health && Health->IsDepleted();
}

void URootCombatComponent::ChainLightning(const AActor& Source, const TArray<AActor*>& AlreadyHit, const URootWeaponData& Weapon,
	float Damage)
{
	const FVector Origin = Source.GetActorLocation();
	FCollisionObjectQueryParams ObjectParams;
	ObjectParams.AddObjectTypesToQuery(ECC_Pawn);
	TArray<FOverlapResult> Overlaps;
	const FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(RootChain), false, GetOwner());
	GetWorld()->OverlapMultiByObjectType(Overlaps, Origin, FQuat::Identity, ObjectParams,
		FCollisionShape::MakeSphere(Weapon.ChainRadius), QueryParams);

	TArray<AActor*> Candidates;
	for (const FOverlapResult& Overlap : Overlaps)
	{
		AActor* Candidate = Overlap.GetActor();
		if (IsAttackTarget(Candidate) && !AlreadyHit.Contains(Candidate))
		{
			Candidates.AddUnique(Candidate);
		}
	}
	Candidates.Sort([&Origin](const AActor& A, const AActor& B)
	{
		return FVector::DistSquared(A.GetActorLocation(), Origin) < FVector::DistSquared(B.GetActorLocation(), Origin);
	});

	// 가까운 적부터 차례로 이어짐
	FVector From = Origin;
	for (int32 Index = 0; Index < FMath::Min(Candidates.Num(), Weapon.ChainCount); ++Index)
	{
		AActor& Target = *Candidates[Index];
		const FVector To = Target.GetActorLocation();
		ARootChainBolt::Spawn(this, From, To, Weapon.EffectColor);
		ARootEffect::Flash(Target, Weapon.EffectColor, 0.85f, RootChainFlashTime);
		UGameplayStatics::ApplyDamage(&Target, Damage, GetCharacter()->GetController(), GetOwner(), nullptr);
		From = To;
	}
}

void URootCombatComponent::StartHitStop(float Scale)
{
	if (HitStopTime <= 0.0f)
	{
		return;
	}
	HitStopElapsed = 0.0f;
	HitStopScale = Scale;
	UGameplayStatics::SetGlobalTimeDilation(this, RootHitStopSpeed);
	SetComponentTickEnabled(true);
}

void URootCombatComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	// 게임이 느려진 동안이므로 실제 시간으로 잼
	HitStopElapsed += FMath::Min(static_cast<float>(FApp::GetDeltaTime()), 0.05f);
	const float Release = FMath::Clamp((HitStopElapsed - HitStopTime * HitStopScale) / (HitStopRelease * HitStopScale), 0.0f, 1.0f);
	UGameplayStatics::SetGlobalTimeDilation(this, FMath::Lerp(RootHitStopSpeed, 1.0f, FMath::Square(Release)));
	if (Release >= 1.0f)
	{
		SetComponentTickEnabled(false);
	}
}

void URootCombatComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	// 멈춘 순간에 사라지면 게임이 느려진 채로 남음
	if (IsComponentTickEnabled())
	{
		UGameplayStatics::SetGlobalTimeDilation(this, 1.0f);
	}
	Super::EndPlay(EndPlayReason);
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
		URootAchievements::Report(*this, RootDeed::FailedDash);
		return;
	}
	URootAchievements::Report(*this, RootDeed::Dash);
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
	if (!FindFirstPersonView())
	{
		Character->SetActorRotation(Direction.Rotation());
	}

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
	ARootEffect::Spawn(this, ERootEffect::Dash, Movement->GetActorFeetLocation(), Direction.Rotation());
	ConsumeBattery(DashBatteryCost);
}

void URootCombatComponent::EndDash()
{
	GetCharacter()->GetCharacterMovement()->bOrientRotationToMovement = !FindFirstPersonView();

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
