#include "Combat/RootEnemy.h"

#include "Achievement/RootAchievements.h"
#include "AIController.h"
#include "Animation/AnimMontage.h"
#include "Combat/RootArmoryComponent.h"
#include "Combat/RootHealthComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Core/RootGameMode.h"
#include "Core/RootPlayerState.h"
#include "Effect/RootEffect.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Inventory/RootItemData.h"
#include "Inventory/RootItemPickup.h"
#include "Kismet/GameplayStatics.h"
#include "Navigation/PathFollowingComponent.h"
#include "Quest/RootQuestComponent.h"
#include "Skill/RootSkillComponent.h"
#include "TimerManager.h"
#include "UObject/ConstructorHelpers.h"

DEFINE_LOG_CATEGORY_STATIC(LogRootEnemy, Log, All);

namespace
{
	constexpr float RootEnemyThinkInterval = 0.2f;
	constexpr float RootEnemyHomeTolerance = 100.0f;

	// 밀려날 때 바닥의 마찰을 벗어나도록 살짝 띄우는 속도
	constexpr float RootKnockbackLift = 160.0f;
	constexpr float RootSlowTintOpacity = 0.06f;
}

ARootEnemy::ARootEnemy()
{
	PrimaryActorTick.bCanEverTick = false;
	AutoPossessAI = EAutoPossessAI::PlacedInWorldOrSpawned;
	AIControllerClass = AAIController::StaticClass();

	GetCapsuleComponent()->InitCapsuleSize(45.0f, 50.0f);
	GetCharacterMovement()->MaxWalkSpeed = 320.0f;
	GetCharacterMovement()->bOrientRotationToMovement = true;
	bUseControllerRotationYaw = false;

	Health = CreateDefaultSubobject<URootHealthComponent>(TEXT("Health"));
	Health->SetMaxHealth(60.0f);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> SphereMesh(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	PlaceholderBody = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("PlaceholderBody"));
	PlaceholderBody->SetupAttachment(RootComponent);
	PlaceholderBody->SetStaticMesh(SphereMesh.Object);
	PlaceholderBody->SetRelativeScale3D(FVector(0.9f));
	PlaceholderBody->SetCollisionEnabled(ECollisionEnabled::NoCollision);
}

void ARootEnemy::BeginPlay()
{
	Super::BeginPlay();

	HomeLocation = GetActorLocation();
	PlaceholderBody->SetVisibility(GetMesh()->GetSkeletalMeshAsset() == nullptr);
	Health->OnDepleted.AddUObject(this, &ARootEnemy::HandleDepleted);
	GetWorldTimerManager().SetTimer(ThinkTimerHandle, this, &ARootEnemy::Think, RootEnemyThinkInterval, true);
}

void ARootEnemy::Think()
{
	// 준비 동작 중에는 제자리에 멈춤
	if (IsWindingUp())
	{
		return;
	}

	APawn* Target = FindTarget();
	if (!Target)
	{
		ReturnHome();
		return;
	}

	if (GetDistanceTo(Target) > GetAttackReach())
	{
		MoveTowards(Target);
	}
	else if (IsAttackReady())
	{
		StartAttack(Target);
	}
}

bool ARootEnemy::IsWindingUp() const
{
	return GetWorldTimerManager().IsTimerActive(WindupTimerHandle);
}

bool ARootEnemy::IsAttackReady() const
{
	return GetWorld()->GetTimeSeconds() >= NextAttackTime;
}

APawn* ARootEnemy::FindTarget() const
{
	const AAIController* AIController = Cast<AAIController>(GetController());
	APawn* NearestPawn = nullptr;
	float NearestDistance = SightRadius;

	for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
	{
		const APlayerController* PlayerController = It->Get();
		APawn* PlayerPawn = PlayerController ? PlayerController->GetPawn() : nullptr;
		if (!PlayerPawn || !AIController || FVector::Dist(PlayerPawn->GetActorLocation(), HomeLocation) > LeashRadius)
		{
			continue;
		}

		const float Distance = GetDistanceTo(PlayerPawn);
		if (Distance <= NearestDistance && AIController->LineOfSightTo(PlayerPawn))
		{
			NearestDistance = Distance;
			NearestPawn = PlayerPawn;
		}
	}

	return NearestPawn;
}

void ARootEnemy::MoveTowards(AActor* Target)
{
	AAIController* AIController = Cast<AAIController>(GetController());
	if (!AIController || GetCharacterMovement()->MaxWalkSpeed <= 0.0f)
	{
		return;
	}

	// 이미 쫓는 중이면 경로가 대상을 따라 알아서 갱신됨
	if (bChasing && AIController->GetMoveStatus() == EPathFollowingStatus::Moving)
	{
		return;
	}

	bChasing = true;
	const EPathFollowingRequestResult::Type Result = AIController->MoveToActor(Target, AttackRange * 0.5f);
	if (Result == EPathFollowingRequestResult::Failed && !bPathWarningLogged)
	{
		bPathWarningLogged = true;
		UE_LOG(LogRootEnemy, Warning, TEXT("%s cannot find a path. Is there a NavMeshBoundsVolume here?"), *GetName());
	}
}

void ARootEnemy::ReturnHome()
{
	AAIController* AIController = Cast<AAIController>(GetController());
	if (bChasing && AIController)
	{
		bChasing = false;
		AIController->MoveToLocation(HomeLocation, RootEnemyHomeTolerance);
	}
}

void ARootEnemy::StartAttack(APawn* Target)
{
	NextAttackTime = GetWorld()->GetTimeSeconds() + AttackInterval / SlowRate;
	AttackTarget = Target;

	if (AAIController* AIController = Cast<AAIController>(GetController()))
	{
		AIController->StopMovement();
	}

	const FVector ToTarget = Target->GetActorLocation() - GetActorLocation();
	SetActorRotation(FRotator(0.0f, ToTarget.Rotation().Yaw, 0.0f));

	if (AttackMontage)
	{
		PlayAnimMontage(AttackMontage);
	}

	GetWorldTimerManager().SetTimer(WindupTimerHandle, this, &ARootEnemy::FinishWindup, AttackWindup, false);
}

void ARootEnemy::FinishWindup()
{
	if (APawn* Target = AttackTarget.Get())
	{
		PerformAttack(Target);
	}
}

void ARootEnemy::PerformAttack(APawn* Target)
{
	// 준비 동작을 보고 물러난 플레이어는 맞지 않음
	if (GetDistanceTo(Target) <= AttackRange)
	{
		UGameplayStatics::ApplyDamage(Target, AttackDamage, GetController(), this, nullptr);
	}
}

void ARootEnemy::Slow(float SpeedScale, float Duration, const FLinearColor& Color)
{
	// 이미 느려진 적은 시간만 다시 셈
	EndSlow();
	SlowRate = FMath::Clamp(SpeedScale, 0.1f, 1.0f);
	GetCharacterMovement()->MaxWalkSpeed *= SlowRate;
	GetWorldTimerManager().SetTimer(SlowTimerHandle, this, &ARootEnemy::EndSlow, Duration, false);
	ARootEffect::Flash(*this, Color, RootSlowTintOpacity, Duration);
}

void ARootEnemy::EndSlow()
{
	GetCharacterMovement()->MaxWalkSpeed /= SlowRate;
	SlowRate = 1.0f;
}

void ARootEnemy::KnockBack(const FVector& Velocity)
{
	if (!bHeavy && GetCharacterMovement()->MaxWalkSpeed > 0.0f)
	{
		LaunchCharacter(Velocity + FVector(0.0f, 0.0f, RootKnockbackLift), true, true);
	}
}

void ARootEnemy::HandleDepleted(AController* Killer)
{
	URootQuestComponent::Report(this, ERootQuestGoal::DefeatEnemy, nullptr, 1, GetRecordName());
	ARootEffect::Spawn(this, ERootEffect::Break, GetActorLocation());

	const ARootPlayerState* RootPlayerState = Killer ? Killer->GetPlayerState<ARootPlayerState>() : nullptr;
	if (RootPlayerState)
	{
		RootPlayerState->GetSkills()->AddExperience(Experience);
		if (const URootItemData* Weapon = RootPlayerState->GetArmory()->GetActiveWeapon())
		{
			URootAchievements::Report(*this, RootDeed::WeaponDefeat, 1, Weapon->GetFName());
		}
	}

	for (const FRootItemStack& Stack : Loot)
	{
		ARootItemPickup::SpawnDrop(this, Stack);
	}
	if (const ARootGameMode* RootGameMode = GetWorld()->GetAuthGameMode<ARootGameMode>())
	{
		RootGameMode->DropRareItems(*this, RootPlayerState, WeaponDropScale);
	}

	Destroy();
}
