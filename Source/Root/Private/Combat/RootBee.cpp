#include "Combat/RootBee.h"

#include "Combat/RootHealthComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Inventory/RootItemData.h"
#include "Materials/MaterialInterface.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	// SM_Bee에서 프로펠러의 축이 있는 자리
	const FVector RootBeeRotorOffset(-4.0, 0.0, 57.0);

	constexpr float RootBeeHoverHeight = 28.0f;
	constexpr float RootBeeRotorSpeed = 1300.0f;
}

ARootBee::ARootBee()
{
	PrimaryActorTick.bCanEverTick = true;

	static ConstructorHelpers::FObjectFinder<UStaticMesh> BodyMesh(TEXT("/Game/Root/Art/Enemies/Machine/SM_Bee.SM_Bee"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> RotorMesh(TEXT("/Game/Root/Art/Enemies/Machine/SM_BeeRotor.SM_BeeRotor"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> BodyMaterial(TEXT("/Game/Root/Art/Enemies/Machine/M_Machine.M_Machine"));
	static ConstructorHelpers::FObjectFinder<URootItemData> ScrapItem(TEXT("/Game/Root/Data/Items/DA_Item_Scrap.DA_Item_Scrap"));

	PlaceholderBody->SetStaticMesh(BodyMesh.Object);
	PlaceholderBody->SetMaterial(0, BodyMaterial.Object);
	PlaceholderBody->SetRelativeScale3D(FVector::OneVector);
	PlaceholderBody->SetRelativeLocation(FVector(0.0f, 0.0f, RootBeeHoverHeight));

	Rotor = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Rotor"));
	Rotor->SetupAttachment(PlaceholderBody);
	Rotor->SetStaticMesh(RotorMesh.Object);
	Rotor->SetMaterial(0, BodyMaterial.Object);
	Rotor->SetRelativeLocation(RootBeeRotorOffset);
	Rotor->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	GetCharacterMovement()->MaxWalkSpeed = 430.0f;
	Health->SetMaxHealth(40.0f);
	SightRadius = 1100.0f;
	AttackRange = 260.0f;
	AttackDamage = 8.0f;
	AttackInterval = 2.0f;
	AttackWindup = 0.6f;
	Experience = 12;

	FRootItemStack Scrap;
	Scrap.Item = ScrapItem.Object;
	Scrap.Count = 2;
	Loot.Add(Scrap);
}

void ARootBee::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	ElapsedTime += DeltaSeconds;
	Lunge = FMath::FInterpTo(Lunge, IsWindingUp() ? -1.0f : 0.0f, DeltaSeconds, IsWindingUp() ? 6.0f : 4.0f);

	// 날아가는 쪽으로 몸을 숙이고, 힘을 모을 때는 뒤로 젖힘
	const float SpeedRatio = GetVelocity().Size2D() / GetCharacterMovement()->MaxWalkSpeed;
	const float Pitch = -14.0f * FMath::Min(SpeedRatio, 1.0f) - 22.0f * Lunge;
	const float Height = RootBeeHoverHeight + 7.0f * FMath::Sin(ElapsedTime * 3.1f);
	PlaceholderBody->SetRelativeLocationAndRotation(FVector(Lunge * 32.0f, 0.0f, Height),
		FRotator(Pitch, 0.0f, 5.0f * FMath::Sin(ElapsedTime * 2.3f)));

	const float RotorSpeed = RootBeeRotorSpeed * (IsWindingUp() ? 1.8f : 1.0f);
	Rotor->AddLocalRotation(FRotator(0.0f, FMath::Fmod(RotorSpeed * DeltaSeconds, 360.0f), 0.0f));
}

void ARootBee::PerformAttack(APawn* Target)
{
	Lunge = 1.0f;
	LaunchCharacter(GetActorForwardVector() * LungeSpeed + FVector(0.0f, 0.0f, 120.0f), true, true);

	Super::PerformAttack(Target);
}
