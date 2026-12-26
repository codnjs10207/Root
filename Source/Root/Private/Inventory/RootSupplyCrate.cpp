#include "Inventory/RootSupplyCrate.h"

#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Core/RootPlayerState.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "Inventory/RootItemData.h"
#include "Inventory/RootItemFly.h"
#include "Map/RootMapMarkerComponent.h"
#include "Player/RootPlayerController.h"
#include "Quest/RootQuestComponent.h"
#include "Save/RootSaveSubsystem.h"
#include "UObject/ConstructorHelpers.h"

#define LOCTEXT_NAMESPACE "RootSupplyCrate"

namespace
{
	// 담긴 물건이 튀어나오는 높이
	const FVector RootCrateOpening(0.0, 0.0, 45.0);
}

ARootSupplyCrate::ARootSupplyCrate()
{
	PrimaryActorTick.bCanEverTick = false;

	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	SetRootComponent(SceneRoot);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CrateMesh(TEXT("/Game/Root/Art/Props/SM_SupplyCrate.SM_SupplyCrate"));
	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	Mesh->SetupAttachment(SceneRoot);
	Mesh->SetStaticMesh(CrateMesh.Object);
	Mesh->SetCollisionProfileName(TEXT("BlockAllDynamic"));

	MapMarker = CreateDefaultSubobject<URootMapMarkerComponent>(TEXT("MapMarker"));
	MapMarker->SetMarker(LOCTEXT("MapLabel", "보급 상자"), FLinearColor(0.9f, 0.6f, 0.3f));
}

void ARootSupplyCrate::Interact(APawn* Interactor)
{
	const ARootPlayerState* RootPlayerState = Interactor ? Interactor->GetPlayerState<ARootPlayerState>() : nullptr;
	if (!RootPlayerState)
	{
		return;
	}

	// 가방이 가득 차면 못 넣은 만큼 상자에 남겨 둠
	URootInventoryComponent* Inventory = RootPlayerState->GetInventory();
	for (FRootItemStack& Stack : Contents)
	{
		if (!Stack.IsEmpty())
		{
			const int32 Added = Inventory->AddItem(Stack.Item, Stack.Count);
			ARootItemFly::Launch(*Interactor, Stack.Item, Added, GetActorLocation() + RootCrateOpening);
			Stack.Count -= Added;
		}
	}
	Contents.RemoveAll([](const FRootItemStack& Stack) { return Stack.IsEmpty(); });

	if (!Contents.IsEmpty())
	{
		ARootPlayerController::ShowMessageTo(Interactor, LOCTEXT("InventoryFull", "가방이 가득 찼습니다"));
		return;
	}

	ARootPlayerController::ShowMessageTo(Interactor, LOCTEXT("Opened", "보급품을 챙겼습니다"));
	GetWorld()->GetSubsystem<URootSaveSubsystem>()->RecordRemaining(this, 0);
	URootQuestComponent::Report(this, ERootQuestGoal::OpenCrate);
	Destroy();
}

FText ARootSupplyCrate::GetInteractionText(const APawn* Interactor) const
{
	return LOCTEXT("Open", "보급 상자 열기");
}

#undef LOCTEXT_NAMESPACE
