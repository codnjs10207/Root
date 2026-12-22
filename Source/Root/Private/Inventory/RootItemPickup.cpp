#include "Inventory/RootItemPickup.h"

#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Core/RootPlayerState.h"
#include "Engine/Engine.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/Pawn.h"
#include "Inventory/RootInventoryComponent.h"
#include "Inventory/RootItemData.h"
#include "UObject/ConstructorHelpers.h"

#define LOCTEXT_NAMESPACE "RootItemPickup"

ARootItemPickup::ARootItemPickup()
{
	PrimaryActorTick.bCanEverTick = false;

	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	SetRootComponent(SceneRoot);

	// 캐릭터와 카메라는 막지 않고 상호작용 검사에만 잡힘
	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	Mesh->SetupAttachment(SceneRoot);
	Mesh->SetCollisionProfileName(TEXT("OverlapAllDynamic"));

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

	URootInventoryComponent* Inventory = RootPlayerState->GetInventory();
	const int32 Added = Inventory->AddItem(Item, Count);

	// 인벤토리 UI를 만들기 전까지 쓰는 화면 표시
	if (GEngine)
	{
		const FString Message = Added > 0
			? FString::Printf(TEXT("+%d %s (total %d)"), Added, *Item->GetName(), Inventory->GetItemCount(Item))
			: FString(TEXT("Inventory full"));
		GEngine->AddOnScreenDebugMessage(INDEX_NONE, 3.0f, FColor::Green, Message);
	}

	Count -= Added;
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
