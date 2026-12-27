#include "Shop/RootMerchant.h"

#include "Animation/AnimSequenceBase.h"
#include "Building/RootBuildableData.h"
#include "Camera/CameraComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SceneComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Core/RootGameState.h"
#include "Core/RootPlayerState.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Pawn.h"
#include "Inventory/RootInventoryComponent.h"
#include "Inventory/RootItemData.h"
#include "Map/RootMapMarkerComponent.h"
#include "Misc/Crc.h"
#include "Pet/RootPet.h"
#include "Player/RootPlayerBody.h"
#include "Player/RootPlayerController.h"
#include "Player/RootViewComponent.h"
#include "Quest/RootQuestComponent.h"
#include "ReferenceSkeleton.h"
#include "Shop/RootAirship.h"
#include "TimerManager.h"
#include "UI/RootShopWidget.h"
#include "UObject/ConstructorHelpers.h"
#include "Weather/RootWeatherData.h"

#define LOCTEXT_NAMESPACE "RootMerchant"

namespace
{
	constexpr float RootShopViewBlendTime = 0.35f;
	constexpr float RootShopCameraDistance = 485.0f;
	const FName RootMerchantHeadBone(TEXT("head"));
}

ARootMerchant::ARootMerchant()
{
	PrimaryActorTick.bCanEverTick = false;
	ShopName = LOCTEXT("ShopTitle", "떠돌이 비행선 상점");
	KeeperName = LOCTEXT("Keeper", "비행선 상인");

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

	Hat = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Hat"));
	Hat->SetupAttachment(SceneRoot);
	Hat->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	ShopCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("ShopCamera"));
	ShopCamera->SetupAttachment(SceneRoot);
	ShopCamera->SetRelativeLocationAndRotation(FVector(RootShopCameraDistance, -113.0f, 88.0f), FRotator(0.0f, 180.0f, 0.0f));
	ShopCamera->SetFieldOfView(50.0f);

	// 상인에게 초점을 맞춰 뒤의 풍경만 살짝 흐리게 함
	FPostProcessSettings& Lens = ShopCamera->PostProcessSettings;
	Lens.bOverride_DepthOfFieldFocalDistance = true;
	Lens.DepthOfFieldFocalDistance = RootShopCameraDistance;
	Lens.bOverride_DepthOfFieldFstop = true;
	Lens.DepthOfFieldFstop = 1.2f;
	Lens.bOverride_DepthOfFieldMinFstop = true;
	Lens.DepthOfFieldMinFstop = 1.2f;
	Lens.bOverride_DepthOfFieldSensorWidth = true;
	Lens.DepthOfFieldSensorWidth = 36.0f;

	ShopLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("ShopLight"));
	ShopLight->SetupAttachment(SceneRoot);
	ShopLight->SetRelativeLocation(FVector(170.0f, 90.0f, 190.0f));
	ShopLight->SetLightColor(FLinearColor(1.0f, 0.82f, 0.6f));
	ShopLight->SetIntensity(2500.0f);
	ShopLight->SetAttenuationRadius(500.0f);
	ShopLight->SetCastShadows(false);
	ShopLight->SetVisibility(false);

	MapMarker = CreateDefaultSubobject<URootMapMarkerComponent>(TEXT("MapMarker"));
	MapMarker->SetMarker(LOCTEXT("MapLabel", "상인"), FLinearColor(1.0f, 0.8f, 0.2f));
}

void ARootMerchant::BeginPlay()
{
	Super::BeginPlay();

	Mesh->SetVisibility(Body->GetSkeletalMeshAsset() == nullptr);
	WearHat();
	PlayIdle();
	if (!bResident)
	{
		SpawnAirship();
	}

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

	// 광장 맵이 내려간 뒤 지워지기 전까지 신호를 받지 않게 함
	if (ARootGameState* RootGameState = GetWorld()->GetGameState<ARootGameState>())
	{
		RootGameState->OnWeatherChanged.RemoveDynamic(this, &ARootMerchant::HandleWeatherChanged);
	}

	Super::EndPlay(EndPlayReason);
}

TArray<TObjectPtr<URootBuildableData>> ARootMerchant::GetFurniture() const
{
	const ARootGameState* RootGameState = GetWorld()->GetGameState<ARootGameState>();
	const bool bCanReachPlaza = RootGameState && RootGameState->GetSkyshipStage() > 0;
	TArray<TObjectPtr<URootBuildableData>> Goods;
	if (bResident || !bCanReachPlaza)
	{
		Goods = Furniture;
	}
	if (HasRareFurniture())
	{
		Goods.Insert(RareFurniture, 0);
	}
	return Goods;
}

bool ARootMerchant::HasRareFurniture() const
{
	const ARootGameState* RootGameState = GetWorld()->GetGameState<ARootGameState>();
	if (!RareFurniture || !RootGameState)
	{
		return false;
	}

	// 희귀한 상품과 같은 날에 몰리지 않도록 가구의 이름을 섞음
	const uint32 Seed = HashCombine(GetTypeHash(RootGameState->GetWorldSeed()), GetTypeHash(RootGameState->GetCurrentDay()));
	return FRandomStream(HashCombine(Seed, FCrc::StrCrc32(*RareFurniture->GetName()))).FRand() < RareFurnitureChance;
}

void ARootMerchant::WearHat()
{
	const USkeletalMesh* BodyMesh = Body->GetSkeletalMeshAsset();
	const int32 HeadIndex = BodyMesh ? BodyMesh->GetRefSkeleton().FindBoneIndex(RootMerchantHeadBone) : INDEX_NONE;
	if (!Hat->GetStaticMesh() || HeadIndex == INDEX_NONE)
	{
		return;
	}

	// 맵에는 기본 자세의 머리에 맞춰 놓여 있으므로, 그 자리를 뼈를 기준으로 바꿔서 고개를 따라 움직이게 함
	const FTransform HeadTransform =
		RootPlayerBody::GetReferenceTransform(BodyMesh->GetRefSkeleton(), HeadIndex) * Body->GetComponentTransform();
	const FTransform HatTransform = Hat->GetComponentTransform().GetRelativeTransform(HeadTransform);
	Hat->AttachToComponent(Body, FAttachmentTransformRules::KeepRelativeTransform, RootMerchantHeadBone);
	Hat->SetRelativeTransform(HatTransform);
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
	return bResident || (Day >= FirstVisitDay && (Day - FirstVisitDay) % FMath::Max(VisitInterval, 1) == 0);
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

void ARootMerchant::PlayGesture(ERootMerchantGesture Gesture)
{
	const TObjectPtr<UAnimSequenceBase>* Animation = GestureAnimations.Find(Gesture);
	if (!Animation || !*Animation)
	{
		return;
	}

	Body->PlayAnimation(*Animation, false);
	GetWorldTimerManager().SetTimer(GestureTimerHandle, this, &ARootMerchant::PlayIdle, (*Animation)->GetPlayLength(), false);
}

URootItemData* ARootMerchant::GetRareItem() const
{
	const ARootGameState* RootGameState = GetWorld()->GetGameState<ARootGameState>();
	if (!RootGameState || RootGameState->GetRareBoughtDay() == RootGameState->GetCurrentDay())
	{
		return nullptr;
	}

	// 저장을 다시 불러와 다시 뽑을 수 없도록 날짜로 정함
	FRandomStream Random(HashCombine(GetTypeHash(RootGameState->GetWorldSeed()), GetTypeHash(RootGameState->GetCurrentDay())));
	for (const FRootRareGoods& Goods : RareStock)
	{
		if (Random.FRand() < Goods.VisitChance && Goods.Item)
		{
			return Goods.Item;
		}
	}
	return nullptr;
}

bool ARootMerchant::CanInteract(const APawn* Interactor) const
{
	return bPresent;
}

void ARootMerchant::Interact(APawn* Interactor)
{
	ARootPlayerController* PlayerController =
		Interactor ? Cast<ARootPlayerController>(Interactor->GetController()) : nullptr;
	if (!PlayerController || !Interactor->GetPlayerState<ARootPlayerState>() || PlayerController->IsModalOpen())
	{
		return;
	}

	URootShopWidget* Shop = CreateWidget<URootShopWidget>(PlayerController, URootShopWidget::StaticClass());
	Shop->SetMerchant(this);
	PlayerController->OpenModal(Shop, PlayerController->GetInteractAction());
}

void ARootMerchant::StartTalk(APlayerController* Customer)
{
	if (!Customer)
	{
		return;
	}

	// 상인 앞에 선 플레이어와 펫이 카메라를 가리지 않게 숨김
	Customer->HiddenActors.AddUnique(Customer->GetPawn());
	for (ARootPet* Pet : TActorRange<ARootPet>(GetWorld()))
	{
		Customer->HiddenActors.AddUnique(Pet);
	}

	ShopLight->SetVisibility(true);
	URootViewComponent::ChangeView(*Customer, *this, RootShopViewBlendTime);
}

void ARootMerchant::EndTalk(APlayerController* Customer)
{
	ShopLight->SetVisibility(false);
	if (!Customer)
	{
		return;
	}

	Customer->HiddenActors.Remove(Customer->GetPawn());
	for (ARootPet* Pet : TActorRange<ARootPet>(GetWorld()))
	{
		Customer->HiddenActors.Remove(Pet);
	}
	if (Customer->GetPawn())
	{
		URootViewComponent::ChangeView(*Customer, *Customer->GetPawn(), RootShopViewBlendTime);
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

bool ARootMerchant::Buy(ARootPlayerState* Buyer, URootItemData* Item) const
{
	const bool bRare = Item && Item == GetRareItem();
	if (!Buyer || !Item || !CanBuy(*Buyer, *Item) || !Buyer->SpendCoins(Item->BuyPrice))
	{
		return false;
	}

	if (bRare)
	{
		ARootGameState* RootGameState = GetWorld()->GetGameState<ARootGameState>();
		RootGameState->SetRareBoughtDay(RootGameState->GetCurrentDay());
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
	ReportPurchase();
	return true;
}

bool ARootMerchant::BuyFurniture(ARootPlayerState* Buyer, URootBuildableData* Item) const
{
	if (!Buyer || !Item || !Buyer->SpendCoins(Item->BuyPrice))
	{
		return false;
	}

	Buyer->AddFurniture(Item, 1);
	ReportPurchase();
	return true;
}

void ARootMerchant::ReportPurchase() const
{
	if (bResident)
	{
		URootQuestComponent::Report(this, ERootQuestGoal::BuyAtShop, nullptr, 1, GetFName());
	}
}

void ARootMerchant::Sell(ARootPlayerState* Seller, const TArray<FRootItemStack>& Items) const
{
	if (!Seller)
	{
		return;
	}

	int32 Price = 0;
	TArray<FRootItemStack> SoldItems;
	for (const FRootItemStack& Stack : Items)
	{
		if (!Stack.IsEmpty() && Seller->GetInventory()->RemoveItem(Stack.Item, Stack.Count))
		{
			Price += Stack.Item->SellPrice * Stack.Count;
			SoldItems.Add(Stack);
		}
	}

	Seller->AddCoins(Price);
	for (const FRootItemStack& Stack : SoldItems)
	{
		URootQuestComponent::Report(this, ERootQuestGoal::Sell, Stack.Item, Stack.Count);
	}
}

#undef LOCTEXT_NAMESPACE
