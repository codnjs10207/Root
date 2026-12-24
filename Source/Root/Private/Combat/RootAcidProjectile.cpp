#include "Combat/RootAcidProjectile.h"

#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/ProjectileMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "UObject/ConstructorHelpers.h"

ARootAcidProjectile::ARootAcidProjectile()
{
	PrimaryActorTick.bCanEverTick = false;
	InitialLifeSpan = 5.0f;

	// 벽에는 막히고, 캐릭터는 겹침으로만 감지
	Collision = CreateDefaultSubobject<USphereComponent>(TEXT("Collision"));
	SetRootComponent(Collision);
	Collision->InitSphereRadius(15.0f);
	Collision->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	Collision->SetCollisionObjectType(ECC_WorldDynamic);
	Collision->SetCollisionResponseToAllChannels(ECR_Ignore);
	Collision->SetCollisionResponseToChannel(ECC_WorldStatic, ECR_Block);
	Collision->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> GlobMesh(TEXT("/Game/Root/Art/Props/SM_AcidGlob.SM_AcidGlob"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> MaterialFinder(TEXT("/Game/Root/Art/Dungeon/M_DeviceGlow.M_DeviceGlow"));
	AcidMaterial = MaterialFinder.Object;
	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	Mesh->SetupAttachment(Collision);
	Mesh->SetStaticMesh(GlobMesh.Object);
	Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	Movement = CreateDefaultSubobject<UProjectileMovementComponent>(TEXT("Movement"));
	Movement->InitialSpeed = 900.0f;
	Movement->MaxSpeed = 900.0f;
	Movement->ProjectileGravityScale = 0.0f;

	// 꼬리가 날아온 쪽을 향하게 함
	Movement->bRotationFollowsVelocity = true;
}

void ARootAcidProjectile::BeginPlay()
{
	Super::BeginPlay();

	if (UMaterialInstanceDynamic* Material = Mesh->CreateDynamicMaterialInstance(0, AcidMaterial))
	{
		Material->SetVectorParameterValue(TEXT("Color"), AcidColor);
	}

	Collision->OnComponentBeginOverlap.AddDynamic(this, &ARootAcidProjectile::HandleOverlap);
	Movement->OnProjectileStop.AddDynamic(this, &ARootAcidProjectile::HandleStopped);
}

void ARootAcidProjectile::HandleOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
	UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	const APawn* HitPawn = Cast<APawn>(OtherActor);
	if (!HitPawn || !HitPawn->IsPlayerControlled())
	{
		return;
	}

	UGameplayStatics::ApplyDamage(OtherActor, Damage, GetInstigatorController(), this, nullptr);
	Destroy();
}

void ARootAcidProjectile::HandleStopped(const FHitResult& ImpactResult)
{
	Destroy();
}
