#include "Inventory/RootItemPickup.h"

#include "CollisionQueryParams.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Core/RootPlayerState.h"
#include "Engine/HitResult.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "Inventory/RootInventoryComponent.h"
#include "Inventory/RootItemData.h"
#include "Player/RootPlayerController.h"
#include "Save/RootSaveSubsystem.h"
#include "UObject/ConstructorHelpers.h"

#define LOCTEXT_NAMESPACE "RootItemPickup"

namespace
{
	constexpr float RootDropScatterRadius = 60.0f;
	constexpr float RootDropTraceDistance = 500.0f;
}

ARootItemPickup::ARootItemPickup()
{
	PrimaryActorTick.bCanEverTick = false;

	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	SetRootComponent(SceneRoot);

	// 캐릭터와 카메라는 막지 않고 상호작용 검사에만 잡힘
	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	Mesh->SetupAttachment(SceneRoot);
	Mesh->SetCollisionProfileName(TEXT("OverlapAllDynamic"));
	Mesh->SetGenerateOverlapEvents(true);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMesh(TEXT("/Engine/BasicShapes/Cube.Cube"));
	PlaceholderMesh = CubeMesh.Object;
	Mesh->SetStaticMesh(PlaceholderMesh);
}

void ARootItemPickup::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);

	if (Item && Item->WorldMesh)
	{
		Mesh->SetStaticMesh(Item->WorldMesh);
		Mesh->SetRelativeScale3D(FVector::OneVector);
		Mesh->SetRelativeLocation(FVector::ZeroVector);
	}
	else
	{
		// 100cm 큐브를 30cm로 줄이고 바닥 위로 올림
		Mesh->SetStaticMesh(PlaceholderMesh);
		Mesh->SetRelativeScale3D(FVector(0.3f));
		Mesh->SetRelativeLocation(FVector(0.0f, 0.0f, 15.0f));
	}
}

bool ARootItemPickup::CanInteract(const APawn* Interactor) const
{
	return Item != nullptr && Count > 0;
}

void ARootItemPickup::Interact(APawn* Interactor)
{
	const ARootPlayerState* RootPlayerState = Interactor ? Interactor->GetPlayerState<ARootPlayerState>() : nullptr;
	if (!RootPlayerState)
	{
		return;
	}

	// 다 옮기면 이 액터가 없어지므로 문구에 쓸 이름을 먼저 보관
	const FText ItemName = Item->DisplayName;
	const int32 Added = TransferTo(*RootPlayerState->GetInventory());

	ARootPlayerController::ShowMessageTo(Interactor, Added > 0
		? FText::Format(LOCTEXT("PickedUp", "+{0} {1}"), FText::AsNumber(Added), ItemName)
		: LOCTEXT("InventoryFull", "가방이 가득 찼습니다"));
}

FRootItemStack ARootItemPickup::GetStack() const
{
	FRootItemStack Stack;
	Stack.Item = Item;
	Stack.Count = Count;
	return Stack;
}

int32 ARootItemPickup::TransferTo(URootInventoryComponent& Inventory)
{
	const int32 Added = Inventory.AddItem(Item, Count);
	Count -= Added;

	if (!bDropped)
	{
		GetWorld()->GetSubsystem<URootSaveSubsystem>()->RecordRemaining(this, Count);
	}

	if (Count <= 0)
	{
		Destroy();
	}

	return Added;
}

void ARootItemPickup::SpawnDrop(const AActor* Source, const FRootItemStack& Stack)
{
	if (!Source || Stack.IsEmpty())
	{
		return;
	}

	// 여러 개가 겹치지 않도록 흩뿌린 뒤 바닥에 붙임
	UWorld* World = Source->GetWorld();
	const FVector2D Offset = FMath::RandPointInCircle(RootDropScatterRadius);
	FVector Location = Source->GetActorLocation() + FVector(Offset, 0.0f);

	FHitResult GroundHit;
	const FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(RootDrop), false, Source);
	if (World->LineTraceSingleByChannel(GroundHit, Location, Location - FVector(0.0f, 0.0f, RootDropTraceDistance),
		ECC_WorldStatic, QueryParams))
	{
		Location = GroundHit.ImpactPoint;
	}

	SpawnDropAt(World, Stack, Location);
}

void ARootItemPickup::SpawnDropAt(UWorld* World, const FRootItemStack& Stack, const FVector& Location)
{
	if (!World || Stack.IsEmpty())
	{
		return;
	}

	const FTransform Transform(Location);
	ARootItemPickup* Pickup = World->SpawnActorDeferred<ARootItemPickup>(StaticClass(), Transform, nullptr, nullptr,
		ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
	Pickup->Item = Stack.Item;
	Pickup->Count = Stack.Count;
	Pickup->bDropped = true;
	Pickup->FinishSpawning(Transform);
}

void ARootItemPickup::RestoreCount(int32 SavedCount)
{
	Count = SavedCount;
	if (Count <= 0)
	{
		Destroy();
	}
}

FText ARootItemPickup::GetInteractionText(const APawn* Interactor) const
{
	return Item
		? FText::Format(LOCTEXT("PickUp", "{0} 줍기"), Item->DisplayName)
		: FText::GetEmpty();
}

#undef LOCTEXT_NAMESPACE
