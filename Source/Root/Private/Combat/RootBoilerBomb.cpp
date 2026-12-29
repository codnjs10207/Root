#include "Combat/RootBoilerBomb.h"

#include "Combat/RootAttackArea.h"
#include "Combat/RootAttackWarning.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Effect/RootCameraShake.h"
#include "Effect/RootEffect.h"
#include "Effect/RootEmitterComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "TimerManager.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	// 가장 높이 올랐을 때 곧은 선에서 벗어나는 높이. 방의 천장보다 낮아야 함
	constexpr float RootBombArcHeight = 620.0f;
	constexpr float RootBombLightIntensity = 26.0f;
	const FLinearColor RootBombColor(0.36f, 0.05f, 0.004f);
}

ARootBoilerBomb::ARootBoilerBomb()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false;

	static ConstructorHelpers::FObjectFinder<UStaticMesh> SphereMesh(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> MaterialFinder(TEXT("/Game/Root/Art/Dungeon/M_DeviceGlow.M_DeviceGlow"));
	BallMaterial = MaterialFinder.Object;

	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	SetRootComponent(Mesh);
	Mesh->SetStaticMesh(SphereMesh.Object);
	Mesh->SetWorldScale3D(FVector(0.42f));
	Mesh->SetCollisionProfileName(TEXT("NoCollision"));
	Mesh->SetCanEverAffectNavigation(false);
	Mesh->SetCastShadow(false);
	Mesh->SetVisibility(false);

	// 지나온 쪽으로 불길이 남음
	Flame = CreateDefaultSubobject<URootEmitterComponent>(TEXT("Flame"));
	Flame->SetupAttachment(RootComponent);
	Flame->SetUsingAbsoluteScale(true);
	Flame->SetStaticMesh(SphereMesh.Object);
	Flame->Settings.Count = 36;
	Flame->Settings.MinSpeed = 40.0f;
	Flame->Settings.MaxSpeed = 140.0f;
	Flame->Settings.YawSpread = 180.0f;
	Flame->Settings.PitchSpread = 60.0f;
	Flame->Settings.Gravity = -160.0f;
	Flame->Settings.Life = 0.4f;
	Flame->Settings.StartScale = FVector(0.40f);
	Flame->Settings.EndScale = FVector(0.04f);
	Flame->Settings.Color = FLinearColor(1.0f, 0.06f, 0.004f);
	Flame->Settings.Glow = 0.8f;
	Flame->Settings.Opacity = 0.4f;

	Light = CreateDefaultSubobject<UPointLightComponent>(TEXT("Light"));
	Light->SetupAttachment(RootComponent);
	Light->SetIntensityUnits(ELightUnits::Candelas);
	Light->SetIntensity(RootBombLightIntensity);
	Light->SetLightColor(FLinearColor(1.0f, 0.34f, 0.08f));
	Light->SetAttenuationRadius(550.0f);
	Light->SetCastShadows(false);
	Light->SetVisibility(false);

	Warning = CreateDefaultSubobject<URootAttackWarning>(TEXT("Warning"));
	Warning->SetupAttachment(RootComponent);
}

void ARootBoilerBomb::Launch(const FVector& Muzzle, const FVector& Ground, float Delay, float FallTime, float NewRadius, float NewDamage)
{
	StartLocation = Muzzle;
	TargetLocation = Ground;
	Duration = FallTime;
	Radius = NewRadius;
	Damage = NewDamage;

	if (Delay > 0.0f)
	{
		GetWorldTimerManager().SetTimer(FireTimerHandle, this, &ARootBoilerBomb::Fire, Delay, false);
	}
	else
	{
		Fire();
	}
}

void ARootBoilerBomb::Fire()
{
	// 쏘기 전에 보스가 쓰러졌으면 나가지 않음
	if (!IsValid(GetOwner()))
	{
		Destroy();
		return;
	}

	if (UMaterialInstanceDynamic* Material = Mesh->CreateDynamicMaterialInstance(0, BallMaterial))
	{
		Material->SetVectorParameterValue(TEXT("Color"), RootBombColor);
	}
	Mesh->SetVisibility(true);
	Light->SetVisibility(true);
	Flame->SetEmitting(true);
	Warning->Show(FRootAttackArea::MakeCircle(TargetLocation, Radius), Duration);
	ARootEffect::Spawn(this, ERootEffect::Muzzle, StartLocation, FRotator(90.0f, 0.0f, 0.0f));
	SetActorTickEnabled(true);
}

void ARootBoilerBomb::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	ElapsedTime += DeltaSeconds;
	const float Progress = FMath::Min(ElapsedTime / Duration, 1.0f);
	const FVector Arc(0.0, 0.0, 4.0 * RootBombArcHeight * Progress * (1.0 - Progress));
	SetActorLocation(FMath::Lerp(StartLocation, TargetLocation, static_cast<double>(Progress)) + Arc);

	if (Progress >= 1.0f)
	{
		Explode();
	}
}

void ARootBoilerBomb::Explode()
{
	ARootEffect::Spawn(this, ERootEffect::Break, TargetLocation + FVector(0.0, 0.0, 40.0));
	URootCameraShake::Shake(this, 0.2f);

	// 보스를 쓰러뜨린 뒤 떨어지는 것에는 맞지 않음
	const APawn* Boss = IsValid(GetOwner()) ? Cast<APawn>(GetOwner()) : nullptr;
	const FRootAttackArea Area = FRootAttackArea::MakeCircle(TargetLocation, Radius);
	for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); Boss && It; ++It)
	{
		APawn* Player = It->IsValid() ? It->Get()->GetPawn() : nullptr;
		if (Player && Area.Contains(Player->GetActorLocation()))
		{
			UGameplayStatics::ApplyDamage(Player, Damage, Boss->GetController(), GetOwner(), nullptr);
		}
	}
	Destroy();
}
