#include "Shop/RootMerchant.h"

#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Core/RootGameState.h"
#include "Core/RootPlayerState.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "Inventory/RootInventoryComponent.h"
#include "Inventory/RootItemData.h"
#include "Player/RootPlayerController.h"
#include "UI/RootMenuWidget.h"
#include "UObject/ConstructorHelpers.h"
#include "Weather/RootWeatherData.h"

#define LOCTEXT_NAMESPACE "RootMerchant"

ARootMerchant::ARootMerchant()
{
	PrimaryActorTick.bCanEverTick = false;

	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	SetRootComponent(SceneRoot);

	// 상인 메시를 정하기 전까지 높이 180cm 원기둥으로 표시
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CylinderMesh(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	Mesh->SetupAttachment(SceneRoot);
	Mesh->SetStaticMesh(CylinderMesh.Object);
	Mesh->SetRelativeScale3D(FVector(0.6f, 0.6f, 1.8f));
	Mesh->SetRelativeLocation(FVector(0.0f, 0.0f, 90.0f));
	Mesh->SetCollisionProfileName(TEXT("BlockAllDynamic"));
}

void ARootMerchant::BeginPlay()
{
	Super::BeginPlay();

	if (ARootGameState* RootGameState = GetWorld()->GetGameState<ARootGameState>())
	{
		// 매일 아침과 저장을 불러온 직후에 호출됨
		RootGameState->OnWeatherChanged.AddDynamic(this, &ARootMerchant::HandleWeatherChanged);
	}
	UpdatePresence();
}

bool ARootMerchant::IsVisitDay(int32 Day) const
{
	return Day >= FirstVisitDay && (Day - FirstVisitDay) % FMath::Max(VisitInterval, 1) == 0;
}

void ARootMerchant::UpdatePresence()
{
	const ARootGameState* RootGameState = GetWorld()->GetGameState<ARootGameState>();
	bPresent = RootGameState && IsVisitDay(RootGameState->GetCurrentDay());
	SetActorHiddenInGame(!bPresent);
	SetActorEnableCollision(bPresent);
}

void ARootMerchant::HandleWeatherChanged(URootWeatherData* NewWeather)
{
	UpdatePresence();
}

bool ARootMerchant::CanInteract(const APawn* Interactor) const
{
	return bPresent;
}

void ARootMerchant::Interact(APawn* Interactor)
{
	ARootPlayerController* PlayerController =
		Interactor ? Cast<ARootPlayerController>(Interactor->GetController()) : nullptr;
	ARootPlayerState* Customer = Interactor ? Interactor->GetPlayerState<ARootPlayerState>() : nullptr;
	if (!PlayerController || !Customer)
	{
		return;
	}

	PlayerController->OpenMenu(LOCTEXT("ShopTitle", "떠돌이 비행선 상점"),
		[WeakThis = TWeakObjectPtr<ARootMerchant>(this), WeakCustomer = TWeakObjectPtr<ARootPlayerState>(Customer)](URootMenuWidget& Menu)
		{
			if (WeakThis.IsValid() && WeakCustomer.IsValid())
			{
				WeakThis->BuildMenu(Menu, WeakCustomer.Get());
			}
		});
}

void ARootMerchant::BuildMenu(URootMenuWidget& Menu, ARootPlayerState* Customer) const
{
	const TWeakObjectPtr<const ARootMerchant> WeakThis(this);
	const TWeakObjectPtr<ARootPlayerState> WeakCustomer(Customer);
	const URootInventoryComponent* Inventory = Customer->GetInventory();
	const FText DetailFormat = LOCTEXT("Detail", "{0} 코인 (보유 {1})");

	Menu.AddHeader(FText::Format(LOCTEXT("BuyHeader", "구매 (가진 코인 {0})"), FText::AsNumber(Customer->GetCoins())));
	for (URootItemData* Item : Stock)
	{
		if (!Item || Item->BuyPrice <= 0)
		{
			continue;
		}

		const bool bAvailable = Customer->GetCoins() >= Item->BuyPrice && Inventory->HasSpaceFor(Item, 1);
		Menu.AddEntry(Item->DisplayName,
			FText::Format(DetailFormat, FText::AsNumber(Item->BuyPrice), FText::AsNumber(Inventory->GetItemCount(Item))),
			bAvailable,
			[WeakThis, WeakCustomer, Item]()
			{
				if (WeakThis.IsValid())
				{
					WeakThis->Buy(WeakCustomer.Get(), Item);
				}
			});
	}

	Menu.AddHeader(LOCTEXT("SellHeader", "판매"));
	TArray<URootItemData*> SellableItems;
	for (const FRootItemStack& Stack : Inventory->GetSlots())
	{
		if (!Stack.IsEmpty() && Stack.Item->SellPrice > 0)
		{
			SellableItems.AddUnique(Stack.Item.Get());
		}
	}

	for (URootItemData* Item : SellableItems)
	{
		Menu.AddEntry(Item->DisplayName,
			FText::Format(DetailFormat, FText::AsNumber(Item->SellPrice), FText::AsNumber(Inventory->GetItemCount(Item))),
			true,
			[WeakThis, WeakCustomer, Item]()
			{
				if (WeakThis.IsValid())
				{
					WeakThis->Sell(WeakCustomer.Get(), Item);
				}
			});
	}
}

FText ARootMerchant::GetInteractionText(const APawn* Interactor) const
{
	return LOCTEXT("Trade", "상인과 거래하기");
}

void ARootMerchant::Buy(ARootPlayerState* Buyer, URootItemData* Item) const
{
	if (!Buyer)
	{
		return;
	}

	URootInventoryComponent* Inventory = Buyer->GetInventory();
	if (Inventory->HasSpaceFor(Item, 1) && Buyer->SpendCoins(Item->BuyPrice))
	{
		Inventory->AddItem(Item, 1);
	}
}

void ARootMerchant::Sell(ARootPlayerState* Seller, URootItemData* Item) const
{
	if (Seller && Seller->GetInventory()->RemoveItem(Item, 1))
	{
		Seller->AddCoins(Item->SellPrice);
	}
}

#undef LOCTEXT_NAMESPACE
