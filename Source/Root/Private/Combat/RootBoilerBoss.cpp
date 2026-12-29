#include "Combat/RootBoilerBoss.h"

#include "AIController.h"
#include "Achievement/RootAchievements.h"
#include "Combat/RootAttackWarning.h"
#include "Combat/RootBee.h"
#include "Combat/RootBoilerBomb.h"
#include "Combat/RootFireball.h"
#include "Combat/RootHealthComponent.h"
#include "Combat/RootRepairPart.h"
#include "CollisionQueryParams.h"
#include "CollisionShape.h"
#include "Components/CapsuleComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Effect/RootCameraShake.h"
#include "Effect/RootEffect.h"
#include "Effect/RootEmitterComponent.h"
#include "Engine/HitResult.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/RootMotionSource.h"
#include "Inventory/RootItemData.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInterface.h"
#include "NavigationSystem.h"
#include "TimerManager.h"
#include "UObject/ConstructorHelpers.h"

#define LOCTEXT_NAMESPACE "RootBoilerBoss"

namespace
{
	constexpr float RootBossHalfHeight = 150.0f;

	// 메시를 만들 때 정한 관절의 자리. 원점은 두 발 사이의 바닥
	constexpr float RootBossHipRadius = 100.0f;
	constexpr float RootBossHipHeight = 107.0f;

	// 몸에 붙는 자리에서 발까지의 가로 거리와 내려온 높이
	constexpr float RootBossFootReach = 132.0f;
	constexpr float RootBossFootDrop = 99.0f;

	// 내리찍기 전에 다리를 세워 일어서는 높이
	constexpr float RootBossStandHeight = 40.0f;
	constexpr float RootBossLegYaws[] = { -133.0f, -90.0f, -47.0f, 47.0f, 90.0f, 133.0f };
	const FVector RootBossRightShoulder(74.0, 118.0, 183.0);
	const FVector RootBossLeftShoulder(74.0, -118.0, 183.0);
	const FVector RootBossMouth(150.0, 0.0, 151.0);
	const FVector RootBossChimney(-52.0, 24.0, 375.0);

	// 드릴 팔의 원점(어깨)에서 본 드릴 날의 자리와 방향
	const FVector RootDrillOffset(162.0, 2.0, -22.0);
	const FVector RootDrillDirection(0.7202, -0.5931, -0.3601);

	constexpr float RootFightCheckInterval = 0.25f;

	// 플레이어를 놓치고 이만큼 지나면 싸움이 끝난 것으로 보고 내구도를 되돌림(초)
	constexpr float RootFightForgetTime = 8.0f;

	constexpr int32 RootWarningCount = 3;

	// 격분하면 준비 동작이 이만큼 짧아짐
	constexpr float RootEnragedWindupScale = 0.85f;

	// 불덩이 세 갈래의 각도, 길의 반폭(불덩이와 플레이어의 반지름을 더한 정도), 벽을 찾는 거리
	constexpr float RootFireballYaws[] = { -11.0f, 0.0f, 11.0f };
	constexpr float RootFireballHalfWidth = 50.0f;
	constexpr float RootFireballRadius = 15.0f;

	// 비스듬히 날아 바닥에 닿은 불덩이가 멈춘 자리에서 더 닿는 거리
	constexpr float RootFireballFloorReach = 42.0f;
	constexpr double RootFireballTraceDistance = 3500.0;

	// 불덩이가 길의 끝까지 날아가는 동안 표시를 남겨 두는 가장 긴 시간
	constexpr float RootFireballSpeed = 1000.0f;
	constexpr float RootFireballMaxLinger = 1.4f;

	// 돌진 길의 반폭, 몸의 중심에서 드릴 끝까지, 이보다 짧으면 돌진하지 않는 거리, 도랑 앞에 남기는 거리
	constexpr float RootChargeHalfWidth = 140.0f;
	constexpr float RootChargeNose = 190.0f;
	constexpr float RootChargeMinDistance = 450.0f;
	constexpr float RootChargeEdgeMargin = 60.0f;
	constexpr double RootChargeDustInterval = 0.07;
	constexpr float RootChargeRestTime = 0.6f;
	const FName RootChargeMotionName(TEXT("Charge"));

	// 돌진에 부딪힌 플레이어가 길 옆으로 튕겨 나가는 속도
	constexpr double RootChargePushSpeed = 650.0;
	constexpr double RootChargePushLift = 280.0;

	// 굴뚝에서 한 발씩 나가는 간격, 다 쏘고 쉬는 시간, 플레이어 둘레로 흩어지는 거리, 플레이어가 갈 자리를 내다보는 시간
	constexpr float RootBombInterval = 0.2f;
	constexpr float RootBombRestTime = 0.6f;
	constexpr float RootBombMinSpread = 230.0f;
	constexpr float RootBombMaxSpread = 480.0f;
	constexpr float RootBombLeadTime = 0.7f;
	constexpr double RootBossFloorTolerance = 60.0;

	constexpr int32 RootSteamJetCount = 30;
	constexpr float RootSteamJetRows[] = { 0.12f, 0.5f, 0.88f };
	constexpr float RootBossFurnaceIntensity = 45.0f;

	// 내구도가 이 아래로 처음 내려갈 때마다 한 번씩 스스로 수리함
	constexpr float RootRepairHealthRatios[] = { 0.7f, 0.35f };

	// 몸을 낮추는 준비 시간, 회복하는 시간, 최대 내구도에서 회복하는 비율
	constexpr float RootRepairWindup = 1.0f;
	constexpr float RootRepairTime = 6.0f;
	constexpr float RootRepairHealRatio = 0.1f;
	constexpr float RootRepairRadius = 300.0f;

	// 준비를 시작한 뒤 이만큼 맞으면 수리가 끊기고, 이 시간 동안 기절함
	constexpr float RootRepairBreakDamage = 150.0f;
	constexpr float RootRepairStunTime = 3.0f;

	// 수리가 끊길 때와 돌진하다 벽에 박힐 때 떨어뜨리는 수리 부품의 개수, 몸의 중심에서 떨어지는 거리
	constexpr int32 RootRepairBreakParts = 2;
	constexpr int32 RootChargeStunParts = 1;
	constexpr double RootPartDropDistance = 240.0;
	constexpr int32 RootPartDropDirections = 12;

	// 떨어질 자리에서 이만큼 안에 걸을 수 있는 곳이 있어야 함
	const FVector RootPartNavExtent(20.0, 20.0, 60.0);
}

ARootBoilerBoss::ARootBoilerBoss()
{
	PrimaryActorTick.bCanEverTick = true;
	FireballClass = ARootFireball::StaticClass();
	MinionClass = ARootBee::StaticClass();

	static ConstructorHelpers::FObjectFinder<UStaticMesh> BodyMesh(TEXT("/Game/Root/Art/Enemies/Machine/SM_BossBody.SM_BossBody"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> LegMesh(TEXT("/Game/Root/Art/Enemies/Machine/SM_BossLeg.SM_BossLeg"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> DrillArmMesh(TEXT("/Game/Root/Art/Enemies/Machine/SM_BossDrillArm.SM_BossDrillArm"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> DrillBitMesh(TEXT("/Game/Root/Art/Enemies/Machine/SM_BossDrillBit.SM_BossDrillBit"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> ClawArmMesh(TEXT("/Game/Root/Art/Enemies/Machine/SM_BossClawArm.SM_BossClawArm"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> SmokeMesh(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> BodyMaterial(TEXT("/Game/Root/Art/Enemies/Machine/M_Machine.M_Machine"));
	static ConstructorHelpers::FObjectFinder<URootItemData> IngotItem(TEXT("/Game/Root/Data/Items/DA_Item_Ingot.DA_Item_Ingot"));
	static ConstructorHelpers::FObjectFinder<URootItemData> QuartzItem(TEXT("/Game/Root/Data/Items/DA_Item_Quartz.DA_Item_Quartz"));
	static ConstructorHelpers::FObjectFinder<URootItemData> CoalItem(TEXT("/Game/Root/Data/Items/DA_Item_Coal.DA_Item_Coal"));

	GetCapsuleComponent()->InitCapsuleSize(125.0f, RootBossHalfHeight);
	GetCharacterMovement()->MaxWalkSpeed = 260.0f;
	bHeavy = true;
	WeaponDropScale = 8.0f;
	GetCharacterMovement()->RotationRate = FRotator(0.0f, 160.0f, 0.0f);

	PlaceholderBody->SetStaticMesh(BodyMesh.Object);
	PlaceholderBody->SetMaterial(0, BodyMaterial.Object);
	PlaceholderBody->SetRelativeScale3D(FVector::OneVector);

	// 바닥의 예고 표시가 몸에 비치지 않게 함
	PlaceholderBody->SetReceivesDecals(false);
	PlaceholderBody->SetRelativeLocation(FVector(0.0f, 0.0f, -RootBossHalfHeight));

	const auto CreatePart = [this](FName Name, UStaticMesh* PartMesh, USceneComponent* Parent, const FVector& Location)
	{
		UStaticMeshComponent* Part = CreateDefaultSubobject<UStaticMeshComponent>(Name);
		Part->SetupAttachment(Parent);
		Part->SetStaticMesh(PartMesh);
		Part->SetMaterial(0, BodyMaterial.Object);
		Part->SetRelativeLocation(Location);
		Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Part->SetReceivesDecals(false);
		return Part;
	};
	for (int32 Index = 0; Index < UE_ARRAY_COUNT(RootBossLegYaws); ++Index)
	{
		const FVector Hip = FRotator(0.0f, RootBossLegYaws[Index], 0.0f).RotateVector(FVector(RootBossHipRadius, 0.0f, RootBossHipHeight));

		// 몸이 들썩여도 발은 바닥에 남도록 몸이 아니라 캡슐에 붙임
		Legs.Add(CreatePart(*FString::Printf(TEXT("Leg%d"), Index), LegMesh.Object, RootComponent, Hip - FVector(0.0f, 0.0f, RootBossHalfHeight)));
	}
	DrillArm = CreatePart(TEXT("DrillArm"), DrillArmMesh.Object, PlaceholderBody, RootBossRightShoulder);
	DrillBit = CreatePart(TEXT("DrillBit"), DrillBitMesh.Object, DrillArm, RootDrillOffset);
	DrillBit->SetRelativeRotation(RootDrillDirection.Rotation());
	ClawArm = CreatePart(TEXT("ClawArm"), ClawArmMesh.Object, PlaceholderBody, RootBossLeftShoulder);

	for (int32 Index = 0; Index < RootWarningCount; ++Index)
	{
		URootAttackWarning* Warning = CreateDefaultSubobject<URootAttackWarning>(*FString::Printf(TEXT("Warning%d"), Index));
		Warning->SetupAttachment(RootComponent);
		Warnings.Add(Warning);
	}
	RepairWarning = CreateDefaultSubobject<URootAttackWarning>(TEXT("RepairWarning"));
	RepairWarning->SetupAttachment(RootComponent);

	FurnaceLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("FurnaceLight"));
	FurnaceLight->SetupAttachment(PlaceholderBody);
	FurnaceLight->SetRelativeLocation(RootBossMouth + FVector(40.0f, 0.0f, 0.0f));
	FurnaceLight->SetIntensityUnits(ELightUnits::Candelas);
	FurnaceLight->SetIntensity(RootBossFurnaceIntensity);
	FurnaceLight->SetLightColor(FLinearColor(1.0f, 0.34f, 0.08f));
	FurnaceLight->SetAttenuationRadius(700.0f);
	FurnaceLight->SetCastShadows(false);

	Smoke = CreateDefaultSubobject<URootEmitterComponent>(TEXT("Smoke"));
	Smoke->SetupAttachment(PlaceholderBody);
	Smoke->SetRelativeLocationAndRotation(RootBossChimney, FRotator(90.0f, 0.0f, 0.0f));
	Smoke->SetStaticMesh(SmokeMesh.Object);
	Smoke->Settings.Count = 26;
	Smoke->Settings.MinSpeed = 90.0f;
	Smoke->Settings.MaxSpeed = 150.0f;
	Smoke->Settings.Gravity = -40.0f;
	Smoke->Settings.Life = 1.8f;
	Smoke->Settings.StartScale = FVector(0.22f);
	Smoke->Settings.EndScale = FVector(0.85f);
	Smoke->Settings.Color = FLinearColor(0.09f, 0.08f, 0.075f);
	Smoke->Settings.Opacity = 0.16f;

	Health->SetMaxHealth(3000.0f);
	SightRadius = 2600.0f;
	LeashRadius = 4200.0f;
	AttackRange = 330.0f;
	AttackDamage = DrillDamage;
	AttackInterval = 2.6f;
	AttackWindup = 1.0f;
	Experience = 150;

	const auto AddLoot = [this](URootItemData* Item, int32 Count)
	{
		FRootItemStack Stack;
		Stack.Item = Item;
		Stack.Count = Count;
		Loot.Add(Stack);
	};
	AddLoot(IngotItem.Object, 5);
	AddLoot(QuartzItem.Object, 5);
	AddLoot(CoalItem.Object, 6);
}

void ARootBoilerBoss::BeginPlay()
{
	Super::BeginPlay();

	GetWorldTimerManager().SetTimer(FightTimerHandle, this, &ARootBoilerBoss::UpdateFight, RootFightCheckInterval, true);
}

float ARootBoilerBoss::GetHealthRatio() const
{
	return Health->GetHealthRatio();
}

FText ARootBoilerBoss::GetBossName() const
{
	return LOCTEXT("Name", "폭주한 보일러");
}

float ARootBoilerBoss::GetAttackReach() const
{
	const bool bRangedReady = IsAttackReady() && GetWorld()->GetTimeSeconds() >= NextRangedTime;
	return bRangedReady ? RangedReach : AttackRange;
}

bool ARootBoilerBoss::IsBusy() const
{
	return Super::IsBusy() || bCharging || bRepairing || GetWorld()->GetTimeSeconds() < RecoverUntil;
}

FVector ARootBoilerBoss::GetFeetLocation() const
{
	return GetActorLocation() - FVector(0.0, 0.0, GetCapsuleComponent()->GetScaledCapsuleHalfHeight());
}

void ARootBoilerBoss::UpdateFight()
{
	const double Now = GetWorld()->GetTimeSeconds();
	if (FindTarget())
	{
		// 만나자마자 멀리서 쓰는 공격부터 하지 않게 함
		if (!bFighting)
		{
			NextRangedTime = Now + RangedInterval * 0.5f;

			const URootAchievements& Achievements = URootAchievements::Get(*this);
			HitsBeforeFight = Achievements.GetDeedCount(RootDeed::TakeHit);
			DashesBeforeFight = Achievements.GetDeedCount(RootDeed::Dash);
		}
		bFighting = true;
		LastSeenTime = Now;
	}
	else if (bFighting && Now - LastSeenTime > RootFightForgetTime)
	{
		bFighting = false;
		bEnraged = false;
		CloseAttackCount = 0;
		EnragedHeavyCount = 0;
		RangedAttackCount = 0;
		RepairCount = 0;
		if (bRepairing)
		{
			EndRepair();
		}
		Smoke->SetEmitting(false);
		Health->RestoreFull();
	}

	if (bFighting && !bEnraged && Health->GetHealthRatio() <= 0.5f)
	{
		Enrage();
	}
}

void ARootBoilerBoss::Enrage()
{
	bEnraged = true;
	Smoke->SetEmitting(true);
	ARootEffect::Spawn(this, ERootEffect::Break, GetActorLocation() + FVector(0.0f, 0.0f, 120.0f));
	URootCameraShake::Shake(this, 0.4f);
	SpawnMinions();
}

void ARootBoilerBoss::SpawnMinions()
{
	FActorSpawnParameters SpawnParameters;
	SpawnParameters.Owner = this;
	SpawnParameters.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;
	for (int32 Index = 0; Index < MinionCount; ++Index)
	{
		// 몸의 양옆으로 번갈아 내보냄
		const FVector Offset = GetActorRightVector() * (Index % 2 == 0 ? 260.0f : -260.0f) - FVector(0.0f, 0.0f, 80.0f);
		GetWorld()->SpawnActor<ARootBee>(MinionClass, GetActorLocation() + Offset, GetActorRotation(), SpawnParameters);
	}
}

void ARootBoilerBoss::StartAttack(APawn* Target)
{
	bStunned = false;
	Pattern = ChoosePattern(*Target);
	WindupStartTime = GetWorld()->GetTimeSeconds();
	AttackWindup = GetWindupTime(Pattern) * (bEnraged ? RootEnragedWindupScale : 1.0f);
	AttackInterval = AttackWindup + (bEnraged ? 1.1f : 1.6f);

	// 자리를 정하려면 먼저 대상을 바라보아야 함
	Super::StartAttack(Target);
	AimAttack(*Target);
	ShowWarnings();
}

float ARootBoilerBoss::GetWindupTime(EPattern InPattern)
{
	switch (InPattern)
	{
	case EPattern::Drill:
		return 0.85f;
	case EPattern::Slam:
		return 1.25f;
	case EPattern::Fireball:
		return 0.9f;
	case EPattern::Charge:
		return 1.2f;
	case EPattern::Steam:
		return 1.45f;
	case EPattern::Bomb:
		return 0.7f;
	}
	return 1.0f;
}

ARootBoilerBoss::EPattern ARootBoilerBoss::ChoosePattern(const APawn& Target)
{
	if (GetDistanceTo(&Target) <= AttackRange)
	{
		// 드릴 두 번 뒤에 큰 공격 한 번. 격분하면 붙어야 하는 증기, 움직여야 하는 포격, 멀어져야 하는 내리찍기를 차례로 씀
		if (CloseAttackCount++ % 3 != 2)
		{
			return EPattern::Drill;
		}
		constexpr EPattern EnragedHeavies[] = { EPattern::Steam, EPattern::Bomb, EPattern::Slam };
		return bEnraged ? EnragedHeavies[EnragedHeavyCount++ % UE_ARRAY_COUNT(EnragedHeavies)] : EPattern::Slam;
	}

	NextRangedTime = GetWorld()->GetTimeSeconds() + RangedInterval * (bEnraged ? 0.75f : 1.0f);
	const int32 Turn = RangedAttackCount++;
	const EPattern Shot = bEnraged && Turn % 4 == 0 ? EPattern::Bomb : EPattern::Fireball;
	if (Turn % 2 == 0)
	{
		return Shot;
	}

	// 앞에 도랑이나 벽이 가까우면 돌진 대신 불덩이를 뱉음
	bool bHitsWall = false;
	const FVector Direction = (Target.GetActorLocation() - GetActorLocation()).GetSafeNormal2D();
	return FindChargeDistance(Direction, bHitsWall) >= RootChargeMinDistance ? EPattern::Charge : Shot;
}

void ARootBoilerBoss::AimAttack(const APawn& Target)
{
	const FVector Ground = GetFeetLocation();
	const FVector Forward = GetActorForwardVector();
	Areas.Reset();
	switch (Pattern)
	{
	case EPattern::Drill:
		Areas.Add(FRootAttackArea::MakeFan(Ground, Forward, DrillRadius, DrillHalfAngle));
		break;
	case EPattern::Slam:
		Areas.Add(FRootAttackArea::MakeCircle(Ground, SlamRadius));
		break;
	case EPattern::Steam:
		Areas.Add(FRootAttackArea::MakeRing(Ground, SteamInnerRadius, SteamRadius));
		break;
	case EPattern::Fireball:
		AimFireballs(Target);
		break;
	case EPattern::Charge:
		ChargeLength = FindChargeDistance(Forward, bChargeHitsWall);
		Areas.Add(FRootAttackArea::MakeLane(Ground, Forward, ChargeLength + RootChargeNose, RootChargeHalfWidth));
		break;
	case EPattern::Bomb:
		// 떨어질 자리는 불덩이마다 따로 보여 줌
		break;
	}
}

void ARootBoilerBoss::AimFireballs(const APawn& Target)
{
	const FVector Muzzle = PlaceholderBody->GetComponentTransform().TransformPosition(RootBossMouth);
	FireballMuzzle = Muzzle;
	const FRotator Aim = (Target.GetActorLocation() - Muzzle).Rotation();
	const FVector Ground(Muzzle.X, Muzzle.Y, GetFeetLocation().Z);
	const FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(RootFireballAim), false, this);

	FireballAims.Reset();
	for (const float Yaw : RootFireballYaws)
	{
		// 벽이나 바닥에 부딪혀 사라지는 자리까지만 길로 보여 줌
		const FRotator Direction = Aim + FRotator(0.0f, Yaw, 0.0f);
		const FVector End = Muzzle + Direction.Vector() * RootFireballTraceDistance;
		FHitResult Hit;
		const bool bHit = GetWorld()->SweepSingleByObjectType(Hit, Muzzle, End, FQuat::Identity, FCollisionObjectQueryParams(ECC_WorldStatic),
			FCollisionShape::MakeSphere(RootFireballRadius), QueryParams);
		const bool bHitsFloor = bHit && Hit.ImpactNormal.Z > 0.5;
		const double Length = FVector::Dist2D(Muzzle, bHit ? Hit.Location : End) + (bHitsFloor ? RootFireballFloorReach : RootFireballRadius);
		FireballAims.Add(Direction);
		Areas.Add(FRootAttackArea::MakeLane(Ground, Direction.Vector(), Length, RootFireballHalfWidth));
	}
}

void ARootBoilerBoss::ShowWarnings()
{
	for (int32 Index = 0; Index < FMath::Min(Areas.Num(), Warnings.Num()); ++Index)
	{
		// 날아가거나 달려가는 공격은 길의 끝에 닿을 때까지 남겨 둠
		float Linger = 0.0f;
		if (Pattern == EPattern::Charge)
		{
			Linger = ChargeLength / ChargeSpeed;
		}
		else if (Pattern == EPattern::Fireball)
		{
			Linger = FMath::Min(Areas[Index].Length / RootFireballSpeed, RootFireballMaxLinger);
		}
		Warnings[Index]->Show(Areas[Index], AttackWindup, Linger);
	}
}

void ARootBoilerBoss::PerformAttack(APawn* Target)
{
	switch (Pattern)
	{
	case EPattern::Drill:
		Thrust = 1.0f;
		HitPlayers(Areas[0], DrillDamage, false);
		break;
	case EPattern::Slam:
		Slam();
		break;
	case EPattern::Fireball:
		SpitFireballs();
		break;
	case EPattern::Charge:
		StartCharge();
		break;
	case EPattern::Steam:
		BlowSteam();
		break;
	case EPattern::Bomb:
		LaunchBombs(*Target);
		break;
	}
}

void ARootBoilerBoss::HitPlayers(const FRootAttackArea& Area, float Damage, bool bGroundOnly)
{
	for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
	{
		const APlayerController* PlayerController = It->Get();
		ACharacter* PlayerCharacter = PlayerController ? PlayerController->GetCharacter() : nullptr;
		if (PlayerCharacter && Area.Contains(PlayerCharacter->GetActorLocation())
			&& !(bGroundOnly && PlayerCharacter->GetCharacterMovement()->IsFalling()))
		{
			UGameplayStatics::ApplyDamage(PlayerCharacter, Damage, GetController(), this, nullptr);
		}
	}
}

void ARootBoilerBoss::Slam()
{
	ARootEffect::Spawn(this, ERootEffect::Shockwave, Areas[0].Ground + FVector(0.0, 0.0, 4.0));
	URootCameraShake::Shake(this, 0.6f);
	HitPlayers(Areas[0], SlamDamage, true);
}

void ARootBoilerBoss::BlowSteam()
{
	const FRootAttackArea& Area = Areas[0];
	for (int32 Index = 0; Index < RootSteamJetCount; ++Index)
	{
		// 안쪽부터 바깥쪽까지 세 줄로 고리 전체를 채움
		const float Along = RootSteamJetRows[Index % UE_ARRAY_COUNT(RootSteamJetRows)];
		const FRotator Side(0.0f, 360.0f * Index / RootSteamJetCount, 0.0f);
		const FVector Offset = Side.RotateVector(FVector(FMath::Lerp(Area.InnerRadius, Area.Length, Along), 0.0, 0.0));
		ARootEffect::Spawn(this, ERootEffect::Steam, Area.Ground + Offset);
	}
	URootCameraShake::Shake(this, 0.5f);
	HitPlayers(Area, SteamDamage, false);
}

void ARootBoilerBoss::SpitFireballs()
{
	FActorSpawnParameters SpawnParameters;
	SpawnParameters.Owner = this;
	SpawnParameters.Instigator = this;
	SpawnParameters.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	for (const FRotator& Aim : FireballAims)
	{
		if (ARootFireball* Fireball = GetWorld()->SpawnActor<ARootFireball>(FireballClass, FireballMuzzle, Aim, SpawnParameters))
		{
			Fireball->SetDamage(FireballDamage);
		}
	}
}

void ARootBoilerBoss::LaunchBombs(const APawn& Target)
{
	const FVector Muzzle = PlaceholderBody->GetComponentTransform().TransformPosition(RootBossChimney);
	const FVector Center = Target.GetActorLocation();
	FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(RootBombAim), false, this);
	QueryParams.AddIgnoredActor(&Target);

	FActorSpawnParameters SpawnParameters;
	SpawnParameters.Owner = this;
	SpawnParameters.Instigator = this;
	SpawnParameters.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	const float StartAngle = FMath::FRandRange(0.0f, 360.0f);
	int32 LaunchedCount = 0;
	for (int32 Index = 0; Index < BombCount; ++Index)
	{
		// 첫 발은 서 있는 자리, 둘째는 가고 있는 자리, 나머지는 둘레에 고르게 흩어짐
		FVector Spot = Center;
		if (Index == 1 && Target.GetVelocity().SizeSquared2D() > FMath::Square(50.0))
		{
			Spot += Target.GetVelocity() * RootBombLeadTime;
		}
		else if (Index > 0)
		{
			const FRotator Side(0.0f, StartAngle + 360.0f * Index / FMath::Max(BombCount - 1, 1), 0.0f);
			Spot += Side.RotateVector(FVector(FMath::FRandRange(RootBombMinSpread, RootBombMaxSpread), 0.0, 0.0));
		}

		// 쇳물이나 벽 속으로 떨어지는 것은 쏘지 않음
		FVector Ground;
		if (!FindFloor(Spot, QueryParams, Ground))
		{
			continue;
		}

		if (ARootBoilerBomb* Bomb = GetWorld()->SpawnActor<ARootBoilerBomb>(Muzzle, FRotator::ZeroRotator, SpawnParameters))
		{
			Bomb->Launch(Muzzle, Ground, RootBombInterval * LaunchedCount, BombFallTime, BombRadius, BombDamage);
			++LaunchedCount;
		}
	}

	// 다 쏘고 나서 잠깐 숨을 고름
	RecoverUntil = GetWorld()->GetTimeSeconds() + RootBombInterval * LaunchedCount + RootBombRestTime;
}

bool ARootBoilerBoss::FindFloor(const FVector& Spot, const FCollisionQueryParams& QueryParams, FVector& OutGround) const
{
	const double FloorHeight = GetFeetLocation().Z;
	const FVector Top(Spot.X, Spot.Y, FloorHeight + 200.0);
	FHitResult Hit;
	if (!GetWorld()->LineTraceSingleByObjectType(Hit, Top, Top - FVector(0.0, 0.0, 400.0), FCollisionObjectQueryParams(ECC_WorldStatic), QueryParams)
		|| Hit.bStartPenetrating || FMath::Abs(Hit.ImpactPoint.Z - FloorHeight) > RootBossFloorTolerance)
	{
		return false;
	}
	OutGround = Hit.ImpactPoint;
	return true;
}

float ARootBoilerBoss::FindChargeDistance(const FVector& Direction, bool& bOutHitsWall) const
{
	bOutHitsWall = false;
	float Distance = ChargeDistance;

	// 길이 끊긴 도랑 앞에서 멈춤
	const FVector Feet = GetFeetLocation();
	FVector PathEnd;
	if (UNavigationSystemV1::NavigationRaycast(GetWorld(), Feet, Feet + Direction * Distance, PathEnd, nullptr, GetController()))
	{
		Distance = FMath::Max(static_cast<float>(FVector::Dist2D(Feet, PathEnd)) - RootChargeEdgeMargin, 0.0f);
	}

	// 바닥에 걸리지 않도록 몸보다 조금 낮은 캡슐로 벽을 찾음
	const UCapsuleComponent* Capsule = GetCapsuleComponent();
	const FCollisionShape Shape = FCollisionShape::MakeCapsule(Capsule->GetScaledCapsuleRadius(), Capsule->GetScaledCapsuleHalfHeight() - 15.0f);
	const FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(RootChargeWall), false, this);
	FHitResult Hit;
	if (GetWorld()->SweepSingleByObjectType(Hit, GetActorLocation(), GetActorLocation() + Direction * (Distance + RootChargeEdgeMargin * 2.0f),
		FQuat::Identity, FCollisionObjectQueryParams(ECC_WorldStatic), Shape, QueryParams))
	{
		// 드릴 끝이 닿지 않는 곳에 멈추면 박히지 않음
		bOutHitsWall = Hit.Distance <= Distance + RootChargeNose - Capsule->GetScaledCapsuleRadius();
		Distance = FMath::Min(Distance, Hit.Distance);
	}
	return Distance;
}

void ARootBoilerBoss::StartCharge()
{
	const double Now = GetWorld()->GetTimeSeconds();
	const float Duration = FMath::Max(ChargeLength / ChargeSpeed, 0.05f);
	bCharging = true;
	ChargeEndTime = Now + Duration;
	NextChargeDustTime = Now;
	ChargedPlayers.Reset();

	// 플레이어에게 막히지 않고 밀고 지나감
	GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Pawn, ECR_Ignore);

	// 프레임이 낮아도 예고한 거리에서 정확히 멈추도록 속도가 아니라 도착할 자리로 정함
	const TSharedPtr<FRootMotionSource_MoveToForce> Motion = MakeShared<FRootMotionSource_MoveToForce>();
	Motion->InstanceName = RootChargeMotionName;
	Motion->AccumulateMode = ERootMotionAccumulateMode::Override;
	Motion->Priority = 5;
	Motion->StartLocation = GetActorLocation();
	Motion->TargetLocation = GetActorLocation() + Areas[0].Direction * ChargeLength;
	Motion->bRestrictSpeedToExpected = true;
	Motion->Duration = Duration;
	Motion->Settings.SetFlag(ERootMotionSourceSettingsFlags::IgnoreZAccumulate);
	Motion->FinishVelocityParams.Mode = ERootMotionFinishVelocityMode::SetVelocity;
	Motion->FinishVelocityParams.SetVelocity = FVector::ZeroVector;
	GetCharacterMovement()->ApplyRootMotionSource(Motion);
	URootCameraShake::Shake(this, 0.35f);
}

void ARootBoilerBoss::UpdateCharge(float DeltaSeconds)
{
	const FRootAttackArea& Lane = Areas[0];
	const double Now = GetWorld()->GetTimeSeconds();
	const double Front = FVector::DotProduct(GetActorLocation() - Lane.Ground, Lane.Direction);

	for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
	{
		const APlayerController* PlayerController = It->Get();
		ACharacter* PlayerCharacter = PlayerController ? PlayerController->GetCharacter() : nullptr;
		if (!PlayerCharacter || ChargedPlayers.Contains(PlayerCharacter) || !Lane.Contains(PlayerCharacter->GetActorLocation()))
		{
			continue;
		}

		// 드릴 끝부터 몸통 뒤까지가 지나는 순간에만 부딪힘. 한 프레임에 건너뛰지 않도록 움직인 만큼 뒤로 늘림
		const FVector Offset = PlayerCharacter->GetActorLocation() - Lane.Ground;
		const double Ahead = FVector::DotProduct(Offset, Lane.Direction) - Front;
		const double Behind = GetCapsuleComponent()->GetScaledCapsuleRadius() + ChargeSpeed * DeltaSeconds;
		if (Ahead > RootChargeNose || Ahead < -Behind)
		{
			continue;
		}

		ChargedPlayers.Add(PlayerCharacter);
		if (UGameplayStatics::ApplyDamage(PlayerCharacter, ChargeDamage, GetController(), this, nullptr) > 0.0f)
		{
			// 가까운 쪽 옆으로 튕겨 나감. 그쪽 벽과 보스 사이가 좁으면 끼지 않게 반대쪽으로 보냄
			const FVector Right(-Lane.Direction.Y, Lane.Direction.X, 0.0);
			const double Across = FVector::DotProduct(Offset, Right);
			double Side = Across >= 0.0 ? 1.0 : -1.0;
			const FVector Axis = PlayerCharacter->GetActorLocation() - Right * Across;
			const double Room = GetCapsuleComponent()->GetScaledCapsuleRadius() + PlayerCharacter->GetCapsuleComponent()->GetScaledCapsuleRadius() * 2.0f;
			if (GetWorld()->LineTraceTestByObjectType(Axis, Axis + Right * (Side * Room), FCollisionObjectQueryParams(ECC_WorldStatic)))
			{
				Side = -Side;
			}
			PlayerCharacter->LaunchCharacter(Right * (Side * RootChargePushSpeed) + FVector(0.0, 0.0, RootChargePushLift), true, true);
		}
	}

	if (Now >= NextChargeDustTime)
	{
		NextChargeDustTime = Now + RootChargeDustInterval;
		ARootEffect::Spawn(this, ERootEffect::Dash, GetFeetLocation(), Lane.Direction.Rotation());
	}
	if (Now >= ChargeEndTime)
	{
		EndCharge();
	}
}

void ARootBoilerBoss::EndCharge()
{
	bCharging = false;
	bStunned = bChargeHitsWall;
	RecoverUntil = GetWorld()->GetTimeSeconds() + (bStunned ? StunTime : RootChargeRestTime);
	GetCharacterMovement()->RemoveRootMotionSource(RootChargeMotionName);
	GetCharacterMovement()->StopMovementImmediately();
	GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Pawn, ECR_Block);

	if (bStunned)
	{
		// 드릴이 벽에 박힘
		const FVector Direction = Areas[0].Direction;
		ARootEffect::Spawn(this, ERootEffect::Hit, GetActorLocation() + Direction * RootChargeNose, (-Direction).Rotation());
		ARootEffect::Spawn(this, ERootEffect::Landing, GetFeetLocation());
		URootCameraShake::Shake(this, 0.7f);
		DropRepairParts(RootChargeStunParts);
	}
}

bool ARootBoilerBoss::ShouldRepair() const
{
	return bFighting && RepairCount < UE_ARRAY_COUNT(RootRepairHealthRatios) && !IsBusy()
		&& Health->GetHealthRatio() <= RootRepairHealthRatios[RepairCount];
}

void ARootBoilerBoss::StartRepair()
{
	++RepairCount;
	bRepairing = true;
	bStunned = false;
	RepairStartTime = GetWorld()->GetTimeSeconds();
	RepairedHealth = 0.0f;
	RepairDamage = 0.0f;

	// 쫓아가던 중이면 제자리에 멈춤
	if (AAIController* AIController = Cast<AAIController>(GetController()))
	{
		AIController->StopMovement();
	}
	GetCharacterMovement()->StopMovementImmediately();

	// 안쪽이 테두리까지 차오르면 수리가 끝남
	RepairWarning->Show(FRootAttackArea::MakeCircle(GetFeetLocation(), RootRepairRadius), RootRepairWindup + RootRepairTime, 0.0f, ERootWarningColor::Repair);
}

void ARootBoilerBoss::UpdateRepair()
{
	// 프레임마다 더한 오차가 쌓이지 않도록, 지금까지 회복했어야 할 양과의 차이만 채움
	const float Elapsed = static_cast<float>(GetWorld()->GetTimeSeconds() - RepairStartTime) - RootRepairWindup;
	const float Progress = FMath::Clamp(Elapsed / RootRepairTime, 0.0f, 1.0f);
	const float Goal = Health->GetMaxHealth() * RootRepairHealRatio * Progress;
	Health->Heal(Goal - RepairedHealth);
	RepairedHealth = Goal;

	if (Progress >= 1.0f)
	{
		EndRepair();
	}
}

void ARootBoilerBoss::EndRepair()
{
	bRepairing = false;
	RepairWarning->Hide();
}

void ARootBoilerBoss::BreakRepair()
{
	EndRepair();
	bStunned = true;
	RecoverUntil = GetWorld()->GetTimeSeconds() + RootRepairStunTime;
	ARootEffect::Spawn(this, ERootEffect::Break, GetActorLocation());
	URootCameraShake::Shake(this, 0.6f);
	DropRepairParts(RootRepairBreakParts);
}

float ARootBoilerBoss::TakeDamage(float DamageAmount, const FDamageEvent& DamageEvent, AController* EventInstigator, AActor* DamageCauser)
{
	const float Damage = Super::TakeDamage(DamageAmount, DamageEvent, EventInstigator, DamageCauser);

	// 이번 피해로 쓰러졌으면 끊을 수리도 없음
	if (bRepairing && !IsActorBeingDestroyed())
	{
		RepairDamage += Damage;
		if (RepairDamage >= RootRepairBreakDamage)
		{
			BreakRepair();
		}
	}
	return Damage;
}

void ARootBoilerBoss::DropRepairParts(int32 Count)
{
	const FVector Feet = GetFeetLocation();
	const UNavigationSystemV1* Navigation = UNavigationSystemV1::GetCurrent(GetWorld());
	const FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(RootPartDrop), false, this);
	const float StartAngle = FMath::FRandRange(0.0f, 360.0f);

	// 여러 개가 한쪽에 몰리지 않도록, 둘레를 크게 건너뛰며 떨어질 자리를 찾음
	constexpr int32 DirectionStep = 5;
	int32 DroppedCount = 0;
	for (int32 Index = 0; Index < RootPartDropDirections && DroppedCount < Count; ++Index)
	{
		const FRotator Side(0.0f, StartAngle + 360.0f * Index * DirectionStep / RootPartDropDirections, 0.0f);
		const FVector Spot = Feet + Side.RotateVector(FVector(RootPartDropDistance, 0.0, 0.0));

		// 벽 속이나 쇳물 위가 아니라 걸을 수 있는 바닥에만 떨어뜨림. 도랑이 떨어지는 거리보다 넓어 건너편에는 닿지 않음
		FNavLocation NavLocation;
		FVector Ground;
		if (Navigation && Navigation->ProjectPointToNavigation(Spot, NavLocation, RootPartNavExtent) && FindFloor(Spot, QueryParams, Ground))
		{
			GetWorld()->SpawnActor<ARootRepairPart>(Ground, FRotator::ZeroRotator);
			++DroppedCount;
		}
	}
}

void ARootBoilerBoss::HandleDepleted(AController* Killer)
{
	for (const FVector& Offset : { FVector(0.0f, 0.0f, 100.0f), FVector(90.0f, 80.0f, 20.0f), FVector(-90.0f, -60.0f, 60.0f) })
	{
		ARootEffect::Spawn(this, ERootEffect::Break, GetActorTransform().TransformPosition(Offset));
	}
	URootCameraShake::Shake(this, 0.8f);

	if (bFighting)
	{
		const URootAchievements& Achievements = URootAchievements::Get(*this);
		if (Achievements.GetDeedCount(RootDeed::TakeHit) == HitsBeforeFight)
		{
			URootAchievements::Report(*this, RootDeed::FlawlessBoss);
		}
		if (Achievements.GetDeedCount(RootDeed::Dash) == DashesBeforeFight)
		{
			URootAchievements::Report(*this, RootDeed::DashlessBoss);
		}
	}

	Super::HandleDepleted(Killer);
}

void ARootBoilerBoss::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (bCharging)
	{
		UpdateCharge(DeltaSeconds);
	}
	if (bRepairing)
	{
		UpdateRepair();
	}
	else if (ShouldRepair())
	{
		StartRepair();
	}
	UpdatePose(DeltaSeconds);
}

void ARootBoilerBoss::UpdatePose(float DeltaSeconds)
{
	const double Now = GetWorld()->GetTimeSeconds();
	const bool bWindingUp = IsWindingUp();
	const float Windup = bWindingUp ? FMath::Clamp(static_cast<float>((Now - WindupStartTime) / AttackWindup), 0.0f, 1.0f) : 0.0f;

	// 내리찍기 전에는 천천히 솟았다가 순식간에 떨어지고, 증기를 뿜기 전과 수리하는 동안에는 움츠림
	const bool bSlamming = bWindingUp && Pattern == EPattern::Slam;
	const bool bSteaming = bWindingUp && Pattern == EPattern::Steam;
	const bool bDrilling = bWindingUp && (Pattern == EPattern::Drill || Pattern == EPattern::Charge);
	if (bSlamming)
	{
		Lift = FMath::InterpEaseOut(0.0f, 1.0f, Windup, 2.0f);
	}
	else
	{
		const bool bCrouching = bSteaming || bRepairing;
		Lift = FMath::FInterpTo(Lift, bCrouching ? -0.4f : 0.0f, DeltaSeconds, bCrouching ? 3.0f : 22.0f);
	}

	// 돌진하는 동안에는 드릴을 내민 채로, 벽에 박히면 그대로 늘어짐
	const bool bStuck = bStunned && Now < RecoverUntil;
	const float ThrustGoal = bCharging || bStuck ? 1.0f : (bDrilling ? -0.8f : 0.0f);
	Thrust = FMath::FInterpTo(Thrust, ThrustGoal, DeltaSeconds, bCharging ? 14.0f : (bDrilling ? 5.0f : 4.0f));
	Slump = FMath::FInterpTo(Slump, bStuck ? 1.0f : 0.0f, DeltaSeconds, bStuck ? 9.0f : 4.0f);

	const float Speed = GetVelocity().Size2D();
	const float Stride = FMath::Min(Speed / GetCharacterMovement()->MaxWalkSpeed, 1.0f);
	WalkPhase += DeltaSeconds * FMath::Min(Speed, 650.0f) * 0.035f;

	// 발은 바닥에 둔 채 다리를 세워 몸을 들어 올림
	const float StandHeight = Lift * RootBossStandHeight;
	const float FootDistance = FMath::Sqrt(FMath::Square(RootBossFootReach) + FMath::Square(RootBossFootDrop));
	const float StandAngle = FMath::RadiansToDegrees(
		FMath::Asin((RootBossFootDrop + StandHeight) / FootDistance) - FMath::Asin(RootBossFootDrop / FootDistance));

	const float Breath = FMath::Sin(Now * 2.2f) * 3.0f;
	const float RattleSize = bSteaming ? 1.2f + 2.4f * Windup : (bEnraged || bWindingUp || bCharging ? 1.2f : 0.0f);
	const float Rattle = FMath::Sin(Now * 70.0f) * RattleSize * (1.0f - Slump);
	PlaceholderBody->SetRelativeLocationAndRotation(
		FVector(Thrust * 30.0f, Rattle, StandHeight + Breath + FMath::Abs(FMath::Sin(WalkPhase)) * 8.0f * Stride - RootBossHalfHeight),
		FRotator(-Thrust * 6.0f, 0.0f, FMath::Sin(WalkPhase) * 2.5f * Stride + Slump * (5.0f + FMath::Sin(Now * 9.0f) * 1.5f)));

	for (int32 Index = 0; Index < Legs.Num(); ++Index)
	{
		// 세 다리씩 번갈아 디딤. 다리 메시는 -Y로 뻗어 있음
		const float Phase = WalkPhase + (Index % 2 == 0 ? 0.0f : UE_PI);
		const float Side = RootBossLegYaws[Index] > 0.0f ? 1.0f : -1.0f;
		const float Swing = FMath::Cos(Phase) * 11.0f * Stride * Side;
		const float Raise = FMath::Max(FMath::Sin(Phase), 0.0f) * 13.0f * Stride;
		const FQuat Turn(FVector::UpVector, FMath::DegreesToRadians(RootBossLegYaws[Index] + 90.0f + Swing));
		const FQuat Tilt(FVector::ForwardVector, FMath::DegreesToRadians(StandAngle - Raise));
		FVector Hip = Legs[Index]->GetRelativeLocation();
		Hip.Z = RootBossHipHeight + StandHeight - RootBossHalfHeight;
		Legs[Index]->SetRelativeLocationAndRotation(Hip, Turn * Tilt);
	}

	DrillArm->SetRelativeLocationAndRotation(RootBossRightShoulder + FVector(Thrust * 55.0f, 0.0f, 0.0f),
		FRotator(Lift * 28.0f + FMath::Sin(Now * 1.7f) * 3.0f, Thrust * -10.0f, 0.0f));
	ClawArm->SetRelativeRotation(FRotator(Lift * 34.0f - Slump * 26.0f + FMath::Sin(Now * 1.7f + 1.2f) * 4.0f, FMath::Sin(Now * 0.9f) * 5.0f, 0.0f));

	const float SpinSpeed = bStuck ? 25.0f : bDrilling || Thrust > 0.05f ? 1400.0f : (bFighting ? 260.0f : 60.0f);
	DrillBit->AddLocalRotation(FRotator(0.0f, 0.0f, FMath::Fmod(SpinSpeed * DeltaSeconds, 360.0f)));

	// 증기는 발밑의 예고 표시가 불빛에 묻히지 않도록 덜 달아오름
	const bool bHeating = bWindingUp && (Pattern == EPattern::Fireball || Pattern == EPattern::Bomb || bSteaming);
	const float Flicker = 1.0f + 0.15f * FMath::Sin(Now * 13.0f) + (bHeating ? Windup * (bSteaming ? 1.2f : 4.0f) : 0.0f);
	FurnaceLight->SetIntensity(RootBossFurnaceIntensity * Flicker * (bEnraged ? 1.6f : 1.0f) * (1.0f - Slump * 0.75f));
}

#undef LOCTEXT_NAMESPACE
