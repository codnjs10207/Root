#include "Building/RootStorageBox.h"

#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Core/RootPlayerState.h"
#include "GameFramework/Pawn.h"
#include "Inventory/RootItemData.h"
#include "Inventory/RootItemPickup.h"
#include "Player/RootPlayerController.h"
#include "TimerManager.h"
#include "UI/RootMenuWidget.h"

#define LOCTEXT_NAMESPACE "RootStorageBox"

namespace
{
	constexpr float RootStorageCollectInterval = 0.3f;

	TArray<URootItemData*> GetUniqueItems(const URootInventoryComponent& Inventory)
	{
		TArray<URootItemData*> Items;
		for (const FRootItemStack& Stack : Inventory.GetSlots())
		{
			if (!Stack.IsEmpty())
			{
				Items.AddUnique(Stack.Item.Get());
			}
		}

		return Items;
	}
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
	ARootPlayerState* User = Interactor ? Interactor->GetPlayerState<ARootPlayerState>() : nullptr;
	if (!PlayerController || !User)
	{
		return;
	}

	PlayerController->OpenMenu(LOCTEXT("Title", "보관함"),
		[WeakThis = TWeakObjectPtr<ARootStorageBox>(this), WeakUser = TWeakObjectPtr<ARootPlayerState>(User)](URootMenuWidget& Menu)
		{
			if (WeakThis.IsValid() && WeakUser.IsValid())
			{
				WeakThis->BuildMenu(Menu, WeakUser.Get());
			}
		});
}

FText ARootStorageBox::GetInteractionText(const APawn* Interactor) const
{
	return LOCTEXT("Open", "보관함 열기");
}

void ARootStorageBox::BuildMenu(URootMenuWidget& Menu, ARootPlayerState* User)
{
	const TWeakObjectPtr<URootInventoryComponent> WeakStorage(Storage);
	const TWeakObjectPtr<URootInventoryComponent> WeakBag(User->GetInventory());

	const auto AddMoveEntries = [&Menu](TWeakObjectPtr<URootInventoryComponent> From, TWeakObjectPtr<URootInventoryComponent> To)
	{
		for (URootItemData* Item : GetUniqueItems(*From))
		{
			Menu.AddEntry(Item->DisplayName, FText::AsNumber(From->GetItemCount(Item)), To->HasSpaceFor(Item, 1),
				[From, To, Item]()
				{
					if (From.IsValid() && To.IsValid())
					{
						MoveItem(*From, *To, Item);
					}
				},
				FText::GetEmpty(), Item->Icon);
		}
	};

	Menu.AddHeader(LOCTEXT("TakeHeader", "꺼내기"));
	AddMoveEntries(WeakStorage, WeakBag);

	Menu.AddHeader(LOCTEXT("StoreHeader", "넣기"));
	AddMoveEntries(WeakBag, WeakStorage);
}

void ARootStorageBox::MoveItem(URootInventoryComponent& From, URootInventoryComponent& To, URootItemData* Item)
{
	const int32 Moved = To.AddItem(Item, From.GetItemCount(Item));
	From.RemoveItem(Item, Moved);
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
