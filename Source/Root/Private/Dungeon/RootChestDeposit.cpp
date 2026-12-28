#include "Dungeon/RootChestDeposit.h"

#include "Combat/RootHealthComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Effect/RootEffect.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/Controller.h"
#include "Inventory/RootInventoryComponent.h"
#include "Inventory/RootItemData.h"
#include "Inventory/RootItemPickup.h"
#include "Materials/MaterialInterface.h"
#include "Player/RootPlayerController.h"
#include "UObject/ConstructorHelpers.h"

#define LOCTEXT_NAMESPACE "RootChestDeposit"

ARootChestDeposit::ARootChestDeposit()
{
	PrimaryActorTick.bCanEverTick = false;

	static ConstructorHelpers::FObjectFinder<UStaticMesh> ChestMesh(TEXT("/Game/Root/Art/Props/SM_Chest.SM_Chest"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> LidMesh(TEXT("/Game/Root/Art/Props/SM_ChestLid.SM_ChestLid"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> ChestMaterial(TEXT("/Game/Root/Art/Props/M_Home4.M_Home4"));

	// 공격 판정에 잡히도록 WorldDynamic 사용
	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	SetRootComponent(Mesh);
	Mesh->SetStaticMesh(ChestMesh.Object);
	Mesh->SetMaterial(0, ChestMaterial.Object);
	Mesh->SetCollisionProfileName(TEXT("BlockAllDynamic"));

	Lid = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Lid"));
	Lid->SetupAttachment(Mesh);
	Lid->SetRelativeLocation(FVector(-28.0f, 0.0f, 39.0f));
	Lid->SetStaticMesh(LidMesh.Object);
	Lid->SetMaterial(0, ChestMaterial.Object);
	Lid->SetCollisionProfileName(TEXT("NoCollision"));

	Health = CreateDefaultSubobject<URootHealthComponent>(TEXT("Health"));
	Health->SetMaxHealth(120.0f);
}

void ARootChestDeposit::BeginPlay()
{
	Super::BeginPlay();

	Health->OnDepleted.AddUObject(this, &ARootChestDeposit::HandleDepleted);
}

void ARootChestDeposit::HandleDepleted(AController* Miner)
{
	ARootEffect::Spawn(this, ERootEffect::Harvest, GetActorLocation() + FVector(0.0f, 0.0f, 30.0f));

	FRootItemStack Stack;
	Stack.Item = Item;
	Stack.Count = 1;
	ARootItemPickup::SpawnDrop(this, Stack);
	ARootPlayerController::ShowMessageTo(Miner ? Miner->GetPawn() : nullptr,
		LOCTEXT("Mined", "낡은 보물 상자를 캤습니다. 가방에서 두 번 누르면 열쇠로 엽니다"));
	Destroy();
}

#undef LOCTEXT_NAMESPACE
