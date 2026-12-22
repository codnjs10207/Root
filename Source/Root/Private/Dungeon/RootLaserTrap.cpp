#include "Dungeon/RootLaserTrap.h"

#include "Components/BoxComponent.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/Pawn.h"
#include "Kismet/GameplayStatics.h"
#include "TimerManager.h"
#include "UObject/ConstructorHelpers.h"

ARootLaserTrap::ARootLaserTrap()
{
	PrimaryActorTick.bCanEverTick = false;

	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	SetRootComponent(SceneRoot);

	DamageArea = CreateDefaultSubobject<UBoxComponent>(TEXT("DamageArea"));
	DamageArea->SetupAttachment(SceneRoot);
	DamageArea->SetCollisionProfileName(TEXT("OverlapAllDynamic"));

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMesh(TEXT("/Engine/BasicShapes/Cube.Cube"));
	Beam = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Beam"));
	Beam->SetupAttachment(SceneRoot);
	Beam->SetStaticMesh(CubeMesh.Object);
	Beam->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Beam->SetCastShadow(false);
}

void ARootLaserTrap::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);

	const FVector Center(Length * 0.5f, 0.0f, 0.0f);
	DamageArea->SetRelativeLocation(Center);
	DamageArea->SetBoxExtent(FVector(Length * 0.5f, 8.0f, 8.0f));
	Beam->SetRelativeLocation(Center);
	Beam->SetRelativeScale3D(FVector(Length / 100.0f, 0.06f, 0.06f));
}

void ARootLaserTrap::BeginPlay()
{
	Super::BeginPlay();

	SetBeamActive(true);
}

void ARootLaserTrap::SetBeamActive(bool bNewActive)
{
	Beam->SetVisibility(bNewActive);

	FTimerManager& TimerManager = GetWorldTimerManager();
	if (bNewActive)
	{
		TimerManager.SetTimer(DamageTimerHandle, this, &ARootLaserTrap::DamagePlayers, DamageInterval, true, 0.0f);
	}
	else
	{
		TimerManager.ClearTimer(DamageTimerHandle);
	}

	if (OffDuration > 0.0f)
	{
		const FTimerDelegate Toggle =
			FTimerDelegate::CreateUObject(this, &ARootLaserTrap::SetBeamActive, !bNewActive);
		TimerManager.SetTimer(ToggleTimerHandle, Toggle, bNewActive ? OnDuration : OffDuration, false);
	}
}

void ARootLaserTrap::DamagePlayers()
{
	TArray<AActor*> OverlappingPawns;
	DamageArea->GetOverlappingActors(OverlappingPawns, APawn::StaticClass());

	for (AActor* Actor : OverlappingPawns)
	{
		if (CastChecked<APawn>(Actor)->IsPlayerControlled())
		{
			UGameplayStatics::ApplyDamage(Actor, Damage, nullptr, this, nullptr);
		}
	}
}
