#include "Combat/RootRivetProjectile.h"

#include "CollisionQueryParams.h"
#include "CollisionShape.h"
#include "Combat/RootCombatComponent.h"
#include "Combat/RootWeaponData.h"
#include "Components/StaticMeshComponent.h"
#include "Effect/RootEffect.h"
#include "Engine/HitResult.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	// 빛줄기의 길이와 굵기. 기본 원기둥은 높이와 지름이 100cm
	constexpr float RootTrailLength = 90.0f;
	constexpr float RootTrailWidth = 2.2f;
	constexpr float RootTrailGlow = 4.0f;
	constexpr float RootTrailOpacity = 0.55f;

	// 메시는 +Z가 앞이므로 날아가는 쪽(+X)으로 눕힘
	const FRotator RootRivetFacing(-90.0f, 0.0f, 0.0f);
}

ARootRivetProjectile::ARootRivetProjectile()
{
	PrimaryActorTick.bCanEverTick = true;

	static ConstructorHelpers::FObjectFinder<UStaticMesh> RivetMesh(TEXT("/Game/Root/Art/Props/SM_Rivet.SM_Rivet"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CylinderMesh(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> TrailFinder(
		TEXT("/Game/Root/Art/Weather/M_WeatherParticle.M_WeatherParticle"));
	TrailMaterial = TrailFinder.Object;

	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot")));
	const auto CreatePart = [this](const TCHAR* Name, UStaticMesh* PartMesh)
	{
		UStaticMeshComponent* Part = CreateDefaultSubobject<UStaticMeshComponent>(Name);
		Part->SetupAttachment(RootComponent);
		Part->SetStaticMesh(PartMesh);
		Part->SetRelativeRotation(RootRivetFacing);
		Part->SetCollisionProfileName(TEXT("NoCollision"));
		Part->SetCanEverAffectNavigation(false);
		Part->SetCastShadow(false);
		return Part;
	};
	Mesh = CreatePart(TEXT("Mesh"), RivetMesh.Object);
	Trail = CreatePart(TEXT("Trail"), CylinderMesh.Object);
	Trail->SetRelativeLocation(FVector(-RootTrailLength * 0.5f, 0.0f, 0.0f));
	Trail->SetRelativeScale3D(FVector(RootTrailWidth, RootTrailWidth, RootTrailLength) / 100.0f);
}

void ARootRivetProjectile::Launch(URootCombatComponent& Shooter, const FVector& Start, const FVector& Direction,
	const URootWeaponData& SourceWeapon, float ShotDamage)
{
	FActorSpawnParameters Parameters;
	Parameters.Owner = Shooter.GetOwner();
	Parameters.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	ARootRivetProjectile* Rivet = Shooter.GetWorld()->SpawnActor<ARootRivetProjectile>(Start, Direction.Rotation(), Parameters);
	if (!Rivet)
	{
		return;
	}

	Rivet->Combat = &Shooter;
	Rivet->Weapon = &SourceWeapon;
	Rivet->Damage = ShotDamage;
	Rivet->RemainingRange = SourceWeapon.ShotRange;
	if (UMaterialInstanceDynamic* Material = Rivet->Trail->CreateDynamicMaterialInstance(0, Rivet->TrailMaterial))
	{
		Material->SetVectorParameterValue(TEXT("Color"), SourceWeapon.EffectColor);
		Material->SetScalarParameterValue(TEXT("Glow"), RootTrailGlow);
		Material->SetScalarParameterValue(TEXT("Opacity"), RootTrailOpacity);
	}
}

void ARootRivetProjectile::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	const FVector Start = GetActorLocation();
	const FVector End = Start + GetActorForwardVector() * FMath::Min(Speed * DeltaSeconds, RemainingRange);

	FCollisionObjectQueryParams ObjectParams;
	ObjectParams.AddObjectTypesToQuery(ECC_Pawn);
	ObjectParams.AddObjectTypesToQuery(ECC_WorldDynamic);
	ObjectParams.AddObjectTypesToQuery(ECC_WorldStatic);
	FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(RootRivet), false, this);
	QueryParams.AddIgnoredActor(GetOwner());

	// 가까운 것부터 살펴, 줍는 아이템이나 감지 영역처럼 몸을 막지 않는 것은 지나감
	TArray<FHitResult> Hits;
	GetWorld()->SweepMultiByObjectType(Hits, Start, End, FQuat::Identity, ObjectParams, FCollisionShape::MakeSphere(HitRadius), QueryParams);
	for (const FHitResult& Hit : Hits)
	{
		const FVector HitLocation = Hit.bStartPenetrating ? Start : FVector(Hit.ImpactPoint);
		if (URootCombatComponent::IsAttackTarget(Hit.GetActor()))
		{
			if (Combat.IsValid())
			{
				Combat->HitTargets({ Hit.GetActor() }, HitLocation, Weapon, Damage);
			}
			Destroy();
			return;
		}

		const UPrimitiveComponent* Component = Hit.GetComponent();
		const APawn* HitPawn = Cast<APawn>(Hit.GetActor());
		if (Component && !HitPawn && Component->GetCollisionResponseToChannel(ECC_Pawn) == ECR_Block)
		{
			ARootEffect::Spawn(this, ERootEffect::Hit, HitLocation, (-GetActorForwardVector()).Rotation());
			Destroy();
			return;
		}
	}

	SetActorLocation(End);
	RemainingRange -= Speed * DeltaSeconds;
	if (RemainingRange <= 0.0f)
	{
		Destroy();
	}
}
