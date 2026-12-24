#include "Shop/RootMerchant.h"

#include "Animation/AnimSequenceBase.h"
#include "Components/SceneComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Core/RootGameState.h"
#include "Core/RootPlayerState.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "Inventory/RootInventoryComponent.h"
#include "Inventory/RootItemData.h"
#include "Map/RootMapMarkerComponent.h"
#include "Player/RootPlayerController.h"
#include "Quest/RootQuestComponent.h"
#include "Shop/RootAirship.h"
#include "TimerManager.h"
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
	Mesh->SetRelativeScale3D(FVector(0.9f, 0.9f, 1.8f));
	Mesh->SetRelativeLocation(FVector(0.0f, 0.0f, 90.0f));
	Mesh->SetCollisionProfileName(TEXT("BlockAllDynamic"));

	Body = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("Body"));
	Body->SetupAttachment(SceneRoot);
	Body->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	MapMarker = CreateDefaultSubobject<URootMapMarkerComponent>(TEXT("MapMarker"));
	MapMarker->SetMarker(LOCTEXT("MapLabel", "상인"), FLinearColor(1.0f, 0.8f, 0.2f));
}

void ARootMerchant::BeginPlay()
{
	Super::BeginPlay();

	Mesh->SetVisibility(Body->GetSkeletalMeshAsset() == nullptr);
	PlayIdle();
	SpawnAirship();

	if (ARootGameState* RootGameState = GetWorld()->GetGameState<ARootGameState>())
	{
		// 매일 아침과 저장을 불러온 직후에 호출됨
		RootGameState->OnWeatherChanged.AddDynamic(this, &ARootMerchant::HandleWeatherChanged);
	}
	UpdatePresence();
}

void ARootMerchant::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (Airship)
	{
		Airship->Destroy();
	}

	Super::EndPlay(EndPlayReason);
}

void ARootMerchant::SpawnAirship()
{
	// 상인을 강조할 때 비행선까지 빛나지 않도록 따로 된 액터로 만듦
	FActorSpawnParameters SpawnParameters;
	SpawnParameters.Owner = this;
	SpawnParameters.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	Airship = GetWorld()->SpawnActor<ARootAirship>(
		GetActorLocation() + AirshipOffset, FRotator(0.0f, AirshipYaw, 0.0f), SpawnParameters);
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
	if (Airship)
	{
		Airship->SetPresent(bPresent);
	}
}

void ARootMerchant::HandleWeatherChanged(URootWeatherData* NewWeather)
{
	UpdatePresence();
}

void ARootMerchant::PlayIdle()
{
	if (IdleAnimation)
	{
		Body->PlayAnimation(IdleAnimation, true);
	}
}

void ARootMerchant::PlayGreeting()
{
	if (!GreetAnimation)
	{
		return;
	}

	Body->PlayAnimation(GreetAnimation, false);
	GetWorldTimerManager().SetTimer(GreetTimerHandle, this, &ARootMerchant::PlayIdle, GreetAnimation->GetPlayLength(), false);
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

	PlayGreeting();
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

		Menu.AddEntry(Item->DisplayName,
			FText::Format(DetailFormat, FText::AsNumber(Item->BuyPrice), FText::AsNumber(Inventory->GetItemCount(Item))),
			CanBuy(*Customer, *Item),
			[WeakThis, WeakCustomer, Item]()
			{
				if (WeakThis.IsValid())
				{
					WeakThis->Buy(WeakCustomer.Get(), Item);
				}
			},
			Item->Description, Item->Icon);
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
			},
			Item->Description, Item->Icon);
	}
}

FText ARootMerchant::GetInteractionText(const APawn* Interactor) const
{
	return LOCTEXT("Trade", "상인과 거래하기");
}

bool ARootMerchant::CanBuy(const ARootPlayerState& Buyer, const URootItemData& Item)
{
	const URootInventoryComponent* Inventory = Buyer.GetInventory();
	const bool bHasSpace = Item.ExtraSlots > 0 ? Inventory->CanAddSlots(Item.ExtraSlots) : Inventory->HasSpaceFor(&Item, 1);
	return bHasSpace && Buyer.GetCoins() >= Item.BuyPrice;
}

void ARootMerchant::Buy(ARootPlayerState* Buyer, URootItemData* Item) const
{
	if (!Buyer || !CanBuy(*Buyer, *Item) || !Buyer->SpendCoins(Item->BuyPrice))
	{
		return;
	}

	URootInventoryComponent* Inventory = Buyer->GetInventory();
	if (Item->ExtraSlots > 0)
	{
		Inventory->AddSlots(Item->ExtraSlots);
	}
	else
	{
		Inventory->AddItem(Item, 1);
	}
}

void ARootMerchant::Sell(ARootPlayerState* Seller, URootItemData* Item) const
{
	if (Seller && Seller->GetInventory()->RemoveItem(Item, 1))
	{
		Seller->AddCoins(Item->SellPrice);
		URootQuestComponent::Report(this, ERootQuestGoal::Sell, Item);
	}
}

#undef LOCTEXT_NAMESPACE
