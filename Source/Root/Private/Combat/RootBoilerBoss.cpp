#include "Combat/RootBoilerBoss.h"

#include "Achievement/RootAchievements.h"
#include "Combat/RootBee.h"
#include "Combat/RootFireball.h"
#include "Combat/RootHealthComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Effect/RootCameraShake.h"
#include "Effect/RootEffect.h"
#include "Effect/RootEmitterComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Inventory/RootItemData.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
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

	constexpr float RootWarningRingRadius = 50.0f;
	constexpr float RootBossFurnaceIntensity = 45.0f;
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
	static ConstructorHelpers::FObjectFinder<UStaticMesh> RingMesh(TEXT("/Game/Root/Art/Effect/SM_Fx_Ring.SM_Fx_Ring"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> SmokeMesh(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> BodyMaterial(TEXT("/Game/Root/Art/Enemies/Machine/M_Machine.M_Machine"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> RingFinder(TEXT("/Game/Root/Art/Weather/M_WeatherParticle.M_WeatherParticle"));
	static ConstructorHelpers::FObjectFinder<URootItemData> IngotItem(TEXT("/Game/Root/Data/Items/DA_Item_Ingot.DA_Item_Ingot"));
	static ConstructorHelpers::FObjectFinder<URootItemData> QuartzItem(TEXT("/Game/Root/Data/Items/DA_Item_Quartz.DA_Item_Quartz"));
	static ConstructorHelpers::FObjectFinder<URootItemData> CoalItem(TEXT("/Game/Root/Data/Items/DA_Item_Coal.DA_Item_Coal"));
	RingMaterial = RingFinder.Object;

	GetCapsuleComponent()->InitCapsuleSize(125.0f, RootBossHalfHeight);
	GetCharacterMovement()->MaxWalkSpeed = 260.0f;
	bHeavy = true;
	WeaponDropScale = 8.0f;
	GetCharacterMovement()->RotationRate = FRotator(0.0f, 160.0f, 0.0f);

	PlaceholderBody->SetStaticMesh(BodyMesh.Object);
	PlaceholderBody->SetMaterial(0, BodyMaterial.Object);
	PlaceholderBody->SetRelativeScale3D(FVector::OneVector);
	PlaceholderBody->SetRelativeLocation(FVector(0.0f, 0.0f, -RootBossHalfHeight));

	const auto CreatePart = [this](FName Name, UStaticMesh* PartMesh, USceneComponent* Parent, const FVector& Location)
	{
		UStaticMeshComponent* Part = CreateDefaultSubobject<UStaticMeshComponent>(Name);
		Part->SetupAttachment(Parent);
		Part->SetStaticMesh(PartMesh);
		Part->SetMaterial(0, BodyMaterial.Object);
		Part->SetRelativeLocation(Location);
		Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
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

	WarningRing = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("WarningRing"));
	WarningRing->SetupAttachment(RootComponent);
	WarningRing->SetStaticMesh(RingMesh.Object);
	WarningRing->SetRelativeLocation(FVector(0.0f, 0.0f, 6.0f - RootBossHalfHeight));
	WarningRing->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	WarningRing->SetCastShadow(false);
	WarningRing->SetVisibility(false);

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

	Health->SetMaxHealth(700.0f);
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

	if (UMaterialInstanceDynamic* Material = WarningRing->CreateDynamicMaterialInstance(0, RingMaterial))
	{
		Material->SetVectorParameterValue(TEXT("Color"), FLinearColor(1.0f, 0.02f, 0.01f));
		Material->SetScalarParameterValue(TEXT("Glow"), 1.0f);
		Material->SetScalarParameterValue(TEXT("Opacity"), 0.9f);
	}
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
	const bool bFireballReady = IsAttackReady() && GetWorld()->GetTimeSeconds() >= NextFireballTime;
	return bFireballReady ? FireballRange : AttackRange;
}

void ARootBoilerBoss::UpdateFight()
{
	const double Now = GetWorld()->GetTimeSeconds();
	if (FindTarget())
	{
		// 만나자마자 불덩이부터 뱉지 않게 함
		if (!bFighting)
		{
			NextFireballTime = Now + FireballInterval * 0.5f;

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
	const bool bClose = GetDistanceTo(Target) <= AttackRange;
	if (!bClose)
	{
		Pattern = EPattern::Fireball;
		AttackWindup = 0.9f;
	}
	else
	{
		// 드릴 두 번에 한 번꼴로 내리찍음
		Pattern = ++CloseAttackCount % 3 == 0 ? EPattern::Slam : EPattern::Drill;
		AttackWindup = Pattern == EPattern::Slam ? 1.25f : 0.85f;
	}
	if (bEnraged)
	{
		AttackWindup *= 0.8f;
	}
	AttackInterval = bEnraged ? 2.0f : 2.6f;

	WindupStartTime = GetWorld()->GetTimeSeconds();
	WarningRing->SetVisibility(Pattern == EPattern::Slam);
	Super::StartAttack(Target);
}

void ARootBoilerBoss::PerformAttack(APawn* Target)
{
	WarningRing->SetVisibility(false);

	switch (Pattern)
	{
	case EPattern::Drill:
	{
		// 옆이나 뒤로 돌아간 플레이어는 드릴에 맞지 않음
		Thrust = 1.0f;
		const FVector ToTarget = (Target->GetActorLocation() - GetActorLocation()).GetSafeNormal2D();
		if (GetDistanceTo(Target) <= AttackRange + 60.0f && FVector::DotProduct(ToTarget, GetActorForwardVector()) > 0.6f)
		{
			UGameplayStatics::ApplyDamage(Target, DrillDamage, GetController(), this, nullptr);
		}
		break;
	}
	case EPattern::Slam:
		Slam();
		break;
	case EPattern::Fireball:
		NextFireballTime = GetWorld()->GetTimeSeconds() + FireballInterval;
		SpitFireballs(*Target);
		break;
	}
}

void ARootBoilerBoss::Slam()
{
	const FVector Ground = GetActorLocation() - FVector(0.0f, 0.0f, RootBossHalfHeight - 4.0f);
	ARootEffect::Spawn(this, ERootEffect::Shockwave, Ground);
	URootCameraShake::Shake(this, 0.6f);

	for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
	{
		const APlayerController* PlayerController = It->Get();
		ACharacter* PlayerCharacter = PlayerController ? PlayerController->GetCharacter() : nullptr;
		if (PlayerCharacter && !PlayerCharacter->GetCharacterMovement()->IsFalling()
			&& FVector::Dist2D(PlayerCharacter->GetActorLocation(), Ground) <= SlamRadius)
		{
			UGameplayStatics::ApplyDamage(PlayerCharacter, SlamDamage, GetController(), this, nullptr);
		}
	}
}

void ARootBoilerBoss::SpitFireballs(const APawn& Target)
{
	const FVector Muzzle = PlaceholderBody->GetComponentTransform().TransformPosition(RootBossMouth);
	const FRotator Aim = (Target.GetActorLocation() - Muzzle).Rotation();

	FActorSpawnParameters SpawnParameters;
	SpawnParameters.Owner = this;
	SpawnParameters.Instigator = this;
	SpawnParameters.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	for (const float Yaw : { -11.0f, 0.0f, 11.0f })
	{
		if (ARootFireball* Fireball = GetWorld()->SpawnActor<ARootFireball>(FireballClass, Muzzle, Aim + FRotator(0.0f, Yaw, 0.0f), SpawnParameters))
		{
			Fireball->SetDamage(FireballDamage);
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

	UpdatePose(DeltaSeconds);
}

void ARootBoilerBoss::UpdatePose(float DeltaSeconds)
{
	const double Now = GetWorld()->GetTimeSeconds();
	const bool bWindingUp = IsWindingUp();
	const float Windup = bWindingUp ? FMath::Clamp(static_cast<float>((Now - WindupStartTime) / AttackWindup), 0.0f, 1.0f) : 0.0f;

	// 내리찍기 전에는 천천히 솟았다가 순식간에 떨어짐
	const bool bSlamming = bWindingUp && Pattern == EPattern::Slam;
	const bool bDrilling = bWindingUp && Pattern == EPattern::Drill;
	Lift = bSlamming ? FMath::InterpEaseOut(0.0f, 1.0f, Windup, 2.0f) : FMath::FInterpTo(Lift, 0.0f, DeltaSeconds, 22.0f);
	Thrust = FMath::FInterpTo(Thrust, bDrilling ? -0.8f : 0.0f, DeltaSeconds, bDrilling ? 5.0f : 4.0f);

	const float Speed = GetVelocity().Size2D();
	const float Stride = FMath::Min(Speed / GetCharacterMovement()->MaxWalkSpeed, 1.0f);
	WalkPhase += DeltaSeconds * Speed * 0.035f;

	// 발은 바닥에 둔 채 다리를 세워 몸을 들어 올림
	const float StandHeight = Lift * RootBossStandHeight;
	const float FootDistance = FMath::Sqrt(FMath::Square(RootBossFootReach) + FMath::Square(RootBossFootDrop));
	const float StandAngle = FMath::RadiansToDegrees(
		FMath::Asin((RootBossFootDrop + StandHeight) / FootDistance) - FMath::Asin(RootBossFootDrop / FootDistance));

	const float Breath = FMath::Sin(Now * 2.2f) * 3.0f;
	const float Rattle = bEnraged || bWindingUp ? FMath::Sin(Now * 70.0f) * 1.2f : 0.0f;
	PlaceholderBody->SetRelativeLocationAndRotation(
		FVector(Thrust * 30.0f, Rattle, StandHeight + Breath + FMath::Abs(FMath::Sin(WalkPhase)) * 8.0f * Stride - RootBossHalfHeight),
		FRotator(-Thrust * 6.0f, 0.0f, FMath::Sin(WalkPhase) * 2.5f * Stride));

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
	ClawArm->SetRelativeRotation(FRotator(Lift * 34.0f + FMath::Sin(Now * 1.7f + 1.2f) * 4.0f, FMath::Sin(Now * 0.9f) * 5.0f, 0.0f));

	const float SpinSpeed = bDrilling || Thrust > 0.05f ? 1400.0f : (bFighting ? 260.0f : 60.0f);
	DrillBit->AddLocalRotation(FRotator(0.0f, 0.0f, FMath::Fmod(SpinSpeed * DeltaSeconds, 360.0f)));

	const bool bHeating = bWindingUp && Pattern == EPattern::Fireball;
	const float Flicker = 1.0f + 0.15f * FMath::Sin(Now * 13.0f) + (bHeating ? Windup * 4.0f : 0.0f);
	FurnaceLight->SetIntensity(RootBossFurnaceIntensity * Flicker * (bEnraged ? 1.6f : 1.0f));

	if (bSlamming)
	{
		// 닿는 범위까지 고리가 커지면 내리찍음
		const float Scale = SlamRadius / RootWarningRingRadius * FMath::Lerp(0.35f, 1.0f, Windup);
		WarningRing->SetRelativeScale3D(FVector(Scale, Scale, 1.0f));
	}
}

#undef LOCTEXT_NAMESPACE
