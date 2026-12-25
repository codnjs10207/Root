#include "Building/RootStorageBox.h"

#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Core/RootPlayerState.h"
#include "GameFramework/Pawn.h"
#include "Inventory/RootInventoryComponent.h"
#include "Inventory/RootItemPickup.h"
#include "Player/RootPlayerController.h"
#include "TimerManager.h"
#include "UI/RootChestWidget.h"

#define LOCTEXT_NAMESPACE "RootStorageBox"

namespace
{
	constexpr float RootStorageCollectInterval = 0.3f;
}

ARootStorageBox::ARootStorageBox()
{
	SetBuildingArt(TEXT("SM_StorageBox"), TEXT("M_Facility2"));

	Storage = CreateDefaultSubobject<URootInventoryComponent>(TEXT("Storage"));

	// 한 칸보다 조금 크게 잡아 벨트 끝에 도착한 아이템까지 닿게 함
	CollectArea = CreateDefaultSubobject<UBoxComponent>(TEXT("CollectArea"));
	CollectArea->SetupAttachment(SceneRoot);
	CollectArea->SetBoxExtent(FVector(GridSize * 0.6f, GridSize * 0.6f, 50.0f));
	CollectArea->SetRelativeLocation(FVector(0.0f, 0.0f, 50.0f));
	CollectArea->SetCollisionProfileName(TEXT("OverlapAllDynamic"));
	CollectArea->SetCollisionResponseToChannel(ECC_Visibility, ECR_Ignore);
	CollectArea->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
}

void ARootStorageBox::BeginPlay()
{
	Super::BeginPlay();

	GetWorldTimerManager().SetTimer(
		CollectTimerHandle, this, &ARootStorageBox::CollectItems, RootStorageCollectInterval, true);
}

void ARootStorageBox::CollectItems()
{
	TArray<AActor*> Items;
	CollectArea->GetOverlappingActors(Items, ARootItemPickup::StaticClass());

	for (AActor* Item : Items)
	{
		CastChecked<ARootItemPickup>(Item)->TransferTo(*Storage);
	}
}

void ARootStorageBox::Interact(APawn* Interactor)
{
	ARootPlayerController* PlayerController =
		Interactor ? Cast<ARootPlayerController>(Interactor->GetController()) : nullptr;
	const ARootPlayerState* User = Interactor ? Interactor->GetPlayerState<ARootPlayerState>() : nullptr;
	if (!PlayerController || !User || PlayerController->IsModalOpen())
	{
		return;
	}

	URootChestWidget* Window = CreateWidget<URootChestWidget>(PlayerController, URootChestWidget::StaticClass());
	Window->SetContents(LOCTEXT("Title", "보관함"), *Storage, *User->GetInventory());
	PlayerController->OpenModal(Window, PlayerController->GetInteractAction());
}

FText ARootStorageBox::GetInteractionText(const APawn* Interactor) const
{
	return LOCTEXT("Open", "보관함 열기");
}

TArray<FRootItemStack> ARootStorageBox::GetStoredItems() const
{
	return Storage->GetSlots();
}

void ARootStorageBox::RestoreStoredItems(const TArray<FRootItemStack>& Items)
{
	Storage->RestoreSlots(Items);
}

#undef LOCTEXT_NAMESPACE
