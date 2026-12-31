#include "Pet/RootPet.h"

#include "Achievement/RootAchievements.h"
#include "AIController.h"
#include "Animation/AnimSequenceBase.h"
#include "Audio/RootAudioSubsystem.h"
#include "Building/RootHeater.h"
#include "Collection/RootCollectionComponent.h"
#include "Combat/RootEnemy.h"
#include "Combat/RootLaserDamageType.h"
#include "Components/CapsuleComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Core/RootGameMode.h"
#include "Core/RootGameState.h"
#include "Core/RootPlayerState.h"
#include "Dungeon/RootChestDeposit.h"
#include "Dungeon/RootMineral.h"
#include "Effect/RootEffect.h"
#include "Effect/RootEmitterComponent.h"
#include "Effect/RootRibbonComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Farming/RootFarmTile.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Inventory/RootInventoryComponent.h"
#include "Inventory/RootItemData.h"
#include "Inventory/RootItemPickup.h"
#include "Kismet/GameplayStatics.h"
#include "Map/RootMapMarkerComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Navigation/PathFollowingComponent.h"
#include "Pet/RootPetElementData.h"
#include "Player/RootPlayerController.h"
#include "Quest/RootQuestComponent.h"
#include "Resident/RootResidentAnimInstance.h"
#include "TimerManager.h"
#include "UI/RootMenuWidget.h"
#include "UObject/ConstructorHelpers.h"
#include "Weather/RootWeatherData.h"

#define LOCTEXT_NAMESPACE "RootPet"

namespace
{
	// 태어난 모습을 먼저 보고 나서 이름을 묻도록 기다리는 시간(초)
	constexpr float RootPetNameDelay = 1.2f;

	constexpr float RootPetFollowInterval = 0.3f;
	constexpr float RootPetFollowDistance = 220.0f;

	// 이보다 멀어지면 걸어오지 않고 곁에 나타남. 던전 출입구를 지날 때도 따라오게 함
	constexpr float RootPetTeleportDistance = 2500.0f;
	constexpr float RootPetLaserVisibleTime = 0.25f;

	// 어림한 겉은 코나 팔, 안테나만큼 넓으므로 몸통에 닿게 안쪽으로 당기는 비율
	constexpr double RootBeamSink = 0.14;

	// 함께 다니는 펫이 한 마리 늘 때마다 줄어드는 공격력의 비율
	constexpr float RootCompanionPenalty = 0.15f;

	// 속성별 메시는 텍스처에 색이 들어 있어, 머티리얼이 색을 바꾸지 않는 회색을 넣음
	const FLinearColor RootPetTextureColor(0.4f, 0.4f, 0.4f);

	// 속성별 메시를 염색할 때 섞는 비율. 놋쇠나 수정 같은 원래 색이 남도록 옅게 입힘
	constexpr float RootPetElementDyeAmount = 0.35f;

	// 물줄기는 45도로 날아가고, 거리에 맞춰 세기를 바꿈
	constexpr float RootSprayTime = 1.1f;
	constexpr float RootSprayGravity = 980.0f;

	// 이보다 높이 차이가 나면 다른 공간에 있는 것으로 봄(cm)
	constexpr float RootCompassMaxHeight = 1200.0f;
	constexpr float RootNeedleHeight = 78.0f;

	// 가까이 온 것은 눈에 보이므로 가리키지 않음(cm)
	constexpr float RootCompassArriveDistance = 180.0f;

	bool IsTreasure(const AActor& Actor)
	{
		if (Actor.IsA<ARootChestDeposit>())
		{
			return true;
		}

		const ARootItemPickup* Pickup = Cast<ARootItemPickup>(&Actor);
		const FRootItemStack Stack = Pickup ? Pickup->GetStack() : FRootItemStack();
		return !Stack.IsEmpty() && (Stack.Item->ItemType == ERootItemType::Egg || Stack.Item->ItemType == ERootItemType::Chest);
	}

	// Inside에서 Outside로 나갈 때 겉에 닿는 자리. 충돌이 없는 메시는 크기에 맞춘 타원체로 어림함
	FVector FindSurface(UMeshComponent& Mesh, const FVector& Inside, const FVector& Outside)
	{
		FHitResult Hit;
		if (Mesh.LineTraceComponent(Hit, Outside, Inside, FCollisionQueryParams(SCENE_QUERY_STAT(RootPetBeam), true)) && !Hit.bStartPenetrating)
		{
			return Hit.ImpactPoint;
		}

		const FTransform& Transform = Mesh.GetComponentTransform();
		const FBoxSphereBounds Bounds = Mesh.CalcBounds(FTransform::Identity);
		const FVector Radius = Bounds.BoxExtent.ComponentMax(FVector(1.0));
		const FVector From = (Transform.InverseTransformPosition(Inside) - Bounds.Origin) / Radius;
		const FVector Step = Transform.InverseTransformVector(Outside - Inside) / Radius;
		const double A = Step.SizeSquared();
		const double B = FVector::DotProduct(From, Step);
		const double Root = B * B - A * (From.SizeSquared() - 1.0);
		const double Alpha = A > UE_SMALL_NUMBER && Root > 0.0 ? FMath::Clamp((FMath::Sqrt(Root) - B) / A, 0.0, 1.0) : 0.0;
		return FMath::Lerp(Inside, Outside, Alpha * (1.0 - RootBeamSink));
	}

	// 액터의 몸으로 보이는 메시. 뼈대가 있으면 그것을 먼저 씀
	UMeshComponent* FindBody(const AActor& Actor)
	{
		USkeletalMeshComponent* Skeletal = Actor.FindComponentByClass<USkeletalMeshComponent>();
		if (Skeletal && Skeletal->GetSkeletalMeshAsset())
		{
			return Skeletal;
		}
		return Actor.FindComponentByClass<UStaticMeshComponent>();
	}
}

ARootPet::ARootPet()
{
	// 뼈대가 다른 펫과 나침반을 가진 펫만 틱을 돌림
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false;
	AutoPossessAI = EAutoPossessAI::PlacedInWorldOrSpawned;
	AIControllerClass = AAIController::StaticClass();
	PetName = LOCTEXT("DefaultName", "깡통 로봇");

	// 플레이어의 길과 카메라를 막지 않으면서 상호작용 검사에는 잡힘
	GetCapsuleComponent()->InitCapsuleSize(30.0f, 35.0f);
	GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Pawn, ECR_Ignore);
	GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
	GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Visibility, ECR_Overlap);

	bUseControllerRotationYaw = false;
	GetCharacterMovement()->bOrientRotationToMovement = true;

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMesh(TEXT("/Engine/BasicShapes/Cube.Cube"));
	Body = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Body"));
	Body->SetupAttachment(RootComponent);
	Body->SetStaticMesh(CubeMesh.Object);
	Body->SetRelativeScale3D(FVector(0.55f, 0.45f, 0.5f));
	Body->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	// 충돌은 캡슐이 맡음
	GetMesh()->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	Laser = CreateDefaultSubobject<URootRibbonComponent>(TEXT("Laser"));
	Laser->SetupAttachment(RootComponent);

	static ConstructorHelpers::FObjectFinder<UTexture2D> PlainIconFinder(TEXT("/Game/Root/Art/Icons/T_Icon_Pet_Robot"));
	PlainIcon = PlainIconFinder.Object;

	static ConstructorHelpers::FObjectFinder<UStaticMesh> PuffMesh(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	Smoke = CreateDefaultSubobject<URootEmitterComponent>(TEXT("Smoke"));
	Smoke->SetupAttachment(RootComponent);
	Smoke->SetRelativeLocation(FVector(2.0f, 0.0f, 19.0f));
	Smoke->SetRelativeRotation(FRotator(90.0f, 0.0f, 0.0f));
	Smoke->SetStaticMesh(PuffMesh.Object);
	Smoke->Settings.Count = 14;
	Smoke->Settings.MinSpeed = 18.0f;
	Smoke->Settings.MaxSpeed = 30.0f;
	Smoke->Settings.Gravity = -10.0f;
	Smoke->Settings.Life = 1.8f;
	Smoke->Settings.StartScale = FVector(0.03f);
	Smoke->Settings.EndScale = FVector(0.13f);
	Smoke->Settings.Color = FLinearColor(0.32f, 0.29f, 0.27f);
	Smoke->Settings.Glow = 0.6f;
	Smoke->Settings.Opacity = 0.22f;

	static ConstructorHelpers::FObjectFinder<UStaticMesh> DropMesh(TEXT("/Game/Root/Art/Weather/SM_Weather_Meteor.SM_Weather_Meteor"));
	Spray = CreateDefaultSubobject<URootEmitterComponent>(TEXT("Spray"));
	Spray->SetupAttachment(RootComponent);
	Spray->SetRelativeLocation(FVector(46.0f, 0.0f, 20.0f));
	Spray->SetRelativeRotation(FRotator(45.0f, 0.0f, 0.0f));
	Spray->SetStaticMesh(DropMesh.Object);
	Spray->Settings.Count = 90;
	Spray->Settings.YawSpread = 7.0f;
	Spray->Settings.PitchSpread = 4.0f;
	Spray->Settings.Gravity = RootSprayGravity;
	Spray->Settings.Life = 1.3f;
	Spray->Settings.StartScale = FVector(0.12f, 0.6f, 0.6f);
	Spray->Settings.EndScale = FVector(0.2f, 0.9f, 0.9f);
	Spray->Settings.AlignAxis = FVector::ForwardVector;
	Spray->Settings.bStopAtFloor = true;
	Spray->Settings.FloorOffset = -30.0f;
	Spray->Settings.Color = FLinearColor(1.0f, 0.52f, 0.10f);
	Spray->Settings.Opacity = 0.8f;

	static ConstructorHelpers::FObjectFinder<UStaticMesh> NeedleMesh(TEXT("/Game/Root/Art/Props/SM_CompassNeedle.SM_CompassNeedle"));
	Needle = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Needle"));
	Needle->SetupAttachment(RootComponent);
	Needle->SetRelativeLocation(FVector(0.0f, 0.0f, RootNeedleHeight));
	Needle->SetUsingAbsoluteRotation(true);
	Needle->SetStaticMesh(NeedleMesh.Object);
	Needle->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Needle->SetCastShadow(false);
	Needle->SetVisibility(false);

	Lamp = CreateDefaultSubobject<UPointLightComponent>(TEXT("Lamp"));
	Lamp->SetupAttachment(RootComponent);
	Lamp->SetMobility(EComponentMobility::Movable);
	Lamp->SetRelativeLocation(FVector(0.0f, 0.0f, 80.0f));
	Lamp->SetAttenuationRadius(800.0f);
	Lamp->SetVisibility(false);

	MapMarker = CreateDefaultSubobject<URootMapMarkerComponent>(TEXT("MapMarker"));
	MapMarker->SetMarker(LOCTEXT("MapLabel", "펫"), FLinearColor(1.0f, 0.5f, 0.7f));
}

ARootPet* ARootPet::SpawnHatched(UWorld* World, URootPetElementData* HatchElement, const FTransform& Transform)
{
	const ARootGameMode* GameMode = World ? World->GetAuthGameMode<ARootGameMode>() : nullptr;
	if (!GameMode)
	{
		return nullptr;
	}

	FActorSpawnParameters SpawnParameters;
	SpawnParameters.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;
	ARootPet* Pet = World->SpawnActor<ARootPet>(GameMode->GetPetClass(), Transform, SpawnParameters);
	if (Pet)
	{
		Pet->Element = HatchElement;
		if (HatchElement)
		{
			Pet->PetName = HatchElement->HatchedName.IsEmpty()
				? FText::Format(LOCTEXT("HatchedName", "{0} 로봇"), HatchElement->DisplayName)
				: HatchElement->HatchedName;
			URootQuestComponent::FindSecret(Pet, HatchElement->Secret);
		}
		Pet->ApplyElement();
	}
	return Pet;
}

void ARootPet::GiveName(const FString& NewName)
{
	if (NewName.IsEmpty() || NewName == PetName.ToString())
	{
		return;
	}

	PetName = FText::FromString(NewName);
	URootAudioSubsystem::PlayAt(this, ERootSound::Pet, GetActorLocation());
	ARootPlayerController::ShowMessageTo(GetPlayerPawn(), FText::Format(LOCTEXT("Named", "새 이름: {0}"), PetName));
}

void ARootPet::AskNameSoon()
{
	GetWorldTimerManager().SetTimer(NameTimerHandle, FTimerDelegate::CreateWeakLambda(this, [this]()
	{
		// 안내 창을 읽거나 자는 동안에는 끝날 때까지 기다림
		const APawn* PlayerPawn = GetPlayerPawn();
		ARootPlayerController* PlayerController = PlayerPawn ? Cast<ARootPlayerController>(PlayerPawn->GetController()) : nullptr;
		if (PlayerController && PlayerPawn->InputEnabled() && !PlayerController->IsModalOpen())
		{
			// 타이머를 지우면 이 함수가 담고 있던 것도 사라지므로 맨 끝에 지움
			PlayerController->OpenPetName(*this);
			GetWorldTimerManager().ClearTimer(NameTimerHandle);
		}
	}), RootPetNameDelay, true);
}

UTexture2D* ARootPet::GetIcon() const
{
	return Element && Element->Icon ? Element->Icon : PlainIcon;
}

TArray<ARootPet*> ARootPet::GetFollowing(const UWorld* World)
{
	TArray<ARootPet*> Pets;
	for (ARootPet* Pet : TActorRange<ARootPet>(World))
	{
		if (Pet->bFollowing)
		{
			Pets.Add(Pet);
		}
	}
	return Pets;
}

int32 ARootPet::RollExtraOre(const UWorld* World)
{
	int32 ExtraCount = 0;
	for (const ARootPet* Pet : GetFollowing(World))
	{
		const URootPetElementData* PetElement = Pet->Element;
		if (PetElement && PetElement->Ability == ERootPetAbility::Prospector && FMath::FRand() < PetElement->ExtraOreChance)
		{
			++ExtraCount;
		}
	}
	return ExtraCount;
}

bool ARootPet::TryFollow()
{
	SetFollowing(bFollowing || GetFollowing(GetWorld()).Num() < MaxFollowing);
	return bFollowing;
}

float ARootPet::GetCompanionDamageScale(int32 FollowingCount)
{
	return FMath::Max(1.0f - RootCompanionPenalty * FMath::Max(FollowingCount - 1, 0), 0.0f);
}

void ARootPet::SetFollowing(bool bNewFollowing)
{
	bFollowing = bNewFollowing;
	const int32 FollowingCount = GetFollowing(GetWorld()).Num();
	ARootPlayerController* PlayerController = Cast<ARootPlayerController>(GetWorld()->GetFirstPlayerController());
	ARootPlayerState* RootPlayerState = PlayerController ? PlayerController->GetPlayerState<ARootPlayerState>() : nullptr;
	if (!bFollowing || FollowingCount < 2 || !RootPlayerState || RootPlayerState->HasSeenCompanionNotice())
	{
		return;
	}

	RootPlayerState->SetSeenCompanionNotice(true);
	PlayerController->ShowNotice(LOCTEXT("CompanionTitle", "펫이 함께 싸웁니다"),
		FText::Format(LOCTEXT("CompanionNotice",
			"따라다니는 펫은 모두 가까운 적을 공격합니다. 여러 마리를 데리고 다니면 한 마리의 공격력은 낮아집니다.\n\n"
			"한 마리 100%, 두 마리 {0}%씩, 세 마리 {1}%씩"),
			FText::AsNumber(FMath::RoundToInt32(GetCompanionDamageScale(2) * 100.0f)),
			FText::AsNumber(FMath::RoundToInt32(GetCompanionDamageScale(3) * 100.0f))));
}

void ARootPet::BeginPlay()
{
	Super::BeginPlay();

	if (ARootGameState* RootGameState = GetWorld()->GetGameState<ARootGameState>())
	{
		RootGameState->OnWeatherChanged.AddDynamic(this, &ARootPet::HandleWeatherChanged);
	}

	GetWorldTimerManager().SetTimer(FollowTimerHandle, this, &ARootPet::UpdateFollow, RootPetFollowInterval, true);
	GetWorldTimerManager().SetTimer(AttackTimerHandle, this, &ARootPet::Attack, AttackInterval, true);
	ApplyElement();
}

void ARootPet::Interact(APawn* Interactor)
{
	ARootPlayerController* PlayerController =
		Interactor ? Cast<ARootPlayerController>(Interactor->GetController()) : nullptr;
	if (!PlayerController)
	{
		return;
	}

	PlayerController->OpenMenu(PetName,
		[WeakThis = TWeakObjectPtr<ARootPet>(this), WeakInteractor = TWeakObjectPtr<APawn>(Interactor)](URootMenuWidget& Menu)
		{
			if (WeakThis.IsValid() && WeakInteractor.IsValid())
			{
				WeakThis->BuildMenu(Menu, WeakInteractor.Get());
			}
		});
}

FText ARootPet::GetInteractionText(const APawn* Interactor) const
{
	return FText::Format(LOCTEXT("Care", "{0} 돌보기"), PetName);
}

void ARootPet::BuildMenu(URootMenuWidget& Menu, const APawn* Interactor)
{
	Menu.AddHeader(FText::Format(LOCTEXT("Element", "속성: {0}"),
		Element ? Element->DisplayName : LOCTEXT("Neutral", "없음")));

	if (Element && !Element->AbilityText.IsEmpty())
	{
		Menu.AddText(Element->AbilityText);
	}

	if (bFrozen)
	{
		Menu.AddText(LOCTEXT("Frozen", "추위에 관절이 얼어 느려졌습니다. 난방기나 화염 펫 곁에 두세요"));
	}

	Menu.AddEntry(
		bFollowing ? LOCTEXT("Stay", "여기서 기다려") : LOCTEXT("Follow", "따라와"),
		bFollowing ? LOCTEXT("NowFollowing", "따라오는 중") : LOCTEXT("NowStaying", "머무는 중"),
		true,
		[WeakThis = TWeakObjectPtr<ARootPet>(this), WeakOwner = TWeakObjectPtr<const APawn>(Interactor)]()
		{
			if (!WeakThis.IsValid())
			{
				return;
			}

			if (WeakThis->bFollowing)
			{
				WeakThis->Stay();
			}
			else if (!WeakThis->TryFollow() && WeakOwner.IsValid())
			{
				ARootPlayerController::ShowMessageTo(WeakOwner.Get(), FText::Format(
					LOCTEXT("TooMany", "펫은 {0}마리까지 데리고 다닐 수 있습니다"), FText::AsNumber(MaxFollowing)));
			}
		});

	Menu.AddEntry(LOCTEXT("GiveName", "이름 짓기"), PetName, true,
		[WeakThis = TWeakObjectPtr<ARootPet>(this), WeakOwner = TWeakObjectPtr<const APawn>(Interactor)]()
		{
			ARootPlayerController* PlayerController =
				WeakOwner.IsValid() ? Cast<ARootPlayerController>(WeakOwner->GetController()) : nullptr;
			if (WeakThis.IsValid() && PlayerController)
			{
				PlayerController->OpenPetName(*WeakThis);
			}
		});

	const int32 FollowingCount = GetFollowing(GetWorld()).Num();
	if (bFollowing && FollowingCount > 1)
	{
		Menu.AddText(FText::Format(LOCTEXT("CompanionDamage", "{0}마리가 함께 다녀 한 마리의 공격력이 {1}%입니다"),
			FText::AsNumber(FollowingCount),
			FText::AsNumber(FMath::RoundToInt32(GetCompanionDamageScale(FollowingCount) * 100.0f))));
	}

	if (Element && Element->Ability == ERootPetAbility::Furnace && !Element->SmeltInput.IsEmpty())
	{
		Menu.AddEntry(
			bSmelting ? LOCTEXT("StopSmelting", "고철 녹이지 마") : LOCTEXT("StartSmelting", "고철을 주괴로 녹여 줘"),
			bSmelting ? LOCTEXT("NowSmelting", "가방의 고철을 녹이는 중") : LOCTEXT("NowKeeping", "고철을 모으는 중"),
			true,
			[WeakThis = TWeakObjectPtr<ARootPet>(this)]()
			{
				if (WeakThis.IsValid())
				{
					WeakThis->bSmelting = !WeakThis->bSmelting;
				}
			});
	}

	const ARootPlayerState* RootPlayerState = Interactor->GetPlayerState<ARootPlayerState>();
	if (!RootPlayerState)
	{
		return;
	}

	AddDyeEntries(Menu, Interactor);

	if (Element && Element->bKeepsElement)
	{
		Menu.AddText(LOCTEXT("KeepsElement", "하나뿐인 몸이라 먹이로 속성이 바뀌지 않습니다"));
		return;
	}

	Menu.AddHeader(LOCTEXT("FoodHeader", "먹이 주기"));

	TArray<URootItemData*> ListedFoods;
	for (const FRootItemStack& Stack : RootPlayerState->GetInventory()->GetSlots())
	{
		URootItemData* Food = Stack.IsEmpty() ? nullptr : Stack.Item.Get();
		const URootPetElementData* FoodElement = FindElementForFood(Food);
		if (!FoodElement || ListedFoods.Contains(Food))
		{
			continue;
		}
		ListedFoods.Add(Food);

		const bool bSameElement = FoodElement == Element;
		const int32 Progress = FoodElement == FeedingElement ? FeedCount : 0;
		const FText Detail = bSameElement
			? LOCTEXT("SameElement", "이미 이 속성입니다")
			: FText::Format(LOCTEXT("Progress", "{0} {1}/{2}"), FoodElement->DisplayName,
				FText::AsNumber(Progress), FText::AsNumber(FeedCountToEvolve));

		Menu.AddEntry(Food->DisplayName, Detail, !bSameElement,
			[WeakThis = TWeakObjectPtr<ARootPet>(this), WeakFeeder = TWeakObjectPtr<const APawn>(Interactor), Food]()
			{
				if (WeakThis.IsValid() && WeakFeeder.IsValid())
				{
					WeakThis->Feed(Food, WeakFeeder.Get());
				}
			},
			FText::GetEmpty(), Food->Icon);
	}
}

void ARootPet::AddDyeEntries(URootMenuWidget& Menu, const APawn* Interactor)
{
	const TWeakObjectPtr<ARootPet> WeakThis(this);
	TArray<const URootItemData*> DyeItems;
	for (const FRootItemStack& Stack : Interactor->GetPlayerState<ARootPlayerState>()->GetInventory()->GetSlots())
	{
		if (!Stack.IsEmpty() && Stack.Item->bIsDye)
		{
			DyeItems.AddUnique(Stack.Item.Get());
		}
	}
	if (DyeItems.IsEmpty() && !bDyed)
	{
		return;
	}

	Menu.AddHeader(LOCTEXT("DyeHeader", "도색"));
	for (const URootItemData* DyeItem : DyeItems)
	{
		Menu.AddEntry(DyeItem->DisplayName, LOCTEXT("DyeDetail", "이 색으로 칠하기"), true,
			[WeakThis, WeakPainter = TWeakObjectPtr<const APawn>(Interactor), DyeItem]()
			{
				if (WeakThis.IsValid() && WeakPainter.IsValid())
				{
					WeakThis->Dye(DyeItem, WeakPainter.Get());
				}
			},
			FText::GetEmpty(), DyeItem->Icon);
	}
	if (bDyed)
	{
		Menu.AddEntry(LOCTEXT("RemoveDye", "도색 지우기"), LOCTEXT("RemoveDyeDetail", "속성의 원래 색으로 돌아감"), true,
			[WeakThis]()
			{
				if (WeakThis.IsValid())
				{
					WeakThis->bDyed = false;
					WeakThis->ApplyElement();
				}
			});
	}
}

void ARootPet::Dye(const URootItemData* DyeItem, const APawn* Painter)
{
	const ARootPlayerState* RootPlayerState = Painter->GetPlayerState<ARootPlayerState>();
	if (RootPlayerState && RootPlayerState->GetInventory()->RemoveItem(DyeItem, 1))
	{
		bDyed = true;
		DyeColor = DyeItem->DyeColor;
		ApplyElement();
		URootAchievements::Report(*this, RootDeed::DyePet);
	}
}

URootPetElementData* ARootPet::FindElementForFood(const URootItemData* Food) const
{
	if (!Food)
	{
		return nullptr;
	}

	for (URootPetElementData* Candidate : Elements)
	{
		if (Candidate && Candidate->Foods.Contains(Food))
		{
			return Candidate;
		}
	}

	return nullptr;
}

void ARootPet::Feed(URootItemData* Food, const APawn* Feeder)
{
	const ARootPlayerState* RootPlayerState = Feeder->GetPlayerState<ARootPlayerState>();
	URootPetElementData* FoodElement = FindElementForFood(Food);
	if (!RootPlayerState || !FoodElement || !RootPlayerState->GetInventory()->RemoveItem(Food, 1))
	{
		return;
	}

	// 다른 속성의 먹이를 주면 처음부터 다시 셈
	if (FeedingElement != FoodElement)
	{
		FeedingElement = FoodElement;
		FeedCount = 0;
	}

	URootAudioSubsystem::PlayAt(this, ERootSound::Pet, GetActorLocation(), 0.8f, 0.05f);
	++FeedCount;
	if (FeedCount < FeedCountToEvolve)
	{
		return;
	}

	// 진화하기 전의 모습도 도감에 남김
	RootPlayerState->GetCollection()->Add(Element);
	Element = FoodElement;
	FeedingElement = nullptr;
	FeedCount = 0;

	// 온몸이 빛에 싸인 동안 새 모습으로 바뀜
	ARootEffect::Spawn(this, ERootEffect::Evolve, GetActorLocation() - FVector(0.0f, 0.0f, GetCapsuleComponent()->GetScaledCapsuleHalfHeight()));
	ARootEffect::Envelop(*this);
	GetWorldTimerManager().SetTimer(EvolveTimerHandle, this, &ARootPet::ApplyElement, ARootEffect::EvolveChangeTime, false);
	URootQuestComponent::Report(this, ERootQuestGoal::EvolvePet, Element);
	ARootPlayerController::ShowMessageTo(Feeder,
		FText::Format(LOCTEXT("Evolved", "{0}: {1} 속성으로 진화했습니다"), PetName, Element->DisplayName));
}

void ARootPet::ApplyElementMesh()
{
	// 속성 메시가 없으면 블루프린트에 지정한 기본 모습으로 되돌림
	const USkeletalMeshComponent* DefaultMesh = GetClass()->GetDefaultObject<ARootPet>()->GetMesh();
	const bool bHasElementMesh = Element && Element->SkeletalMesh;
	USkeletalMesh* NewMesh = bHasElementMesh ? Element->SkeletalMesh.Get() : DefaultMesh->GetSkeletalMeshAsset();
	if (GetMesh()->GetSkeletalMeshAsset() == NewMesh)
	{
		return;
	}

	GetMesh()->EmptyOverrideMaterials();
	GetMesh()->SetSkeletalMeshAsset(NewMesh);
	WorkAnimationTime = 0.0f;
	if (bHasElementMesh && Element->IdleAnimation)
	{
		GetMesh()->SetAnimInstanceClass(URootResidentAnimInstance::StaticClass());
	}
	else
	{
		GetMesh()->SetAnimInstanceClass(DefaultMesh->AnimClass);
	}
	if (!bHasElementMesh)
	{
		GetMesh()->SetMaterial(0, DefaultMesh->GetMaterial(0));
	}
}

void ARootPet::ApplyElement()
{
	// 진화하는 사이에 추위나 염색으로 불리면 빛에 가려지기 전에 모습이 바뀌므로, 정해진 순간에 함께 적용함
	if (GetWorldTimerManager().GetTimerRemaining(EvolveTimerHandle) > 0.0f)
	{
		return;
	}

	ApplyElementMesh();

	const FLinearColor ElementColor = Element ? Element->BodyColor : NeutralColor;
	const bool bHasElementMesh = Element && Element->SkeletalMesh;
	const FLinearColor BaseColor = bHasElementMesh ? RootPetTextureColor : ElementColor;
	const FLinearColor VisibleColor = bDyed
		? FMath::Lerp(BaseColor, DyeColor, bHasElementMesh ? RootPetElementDyeAmount : 1.0f)
		: BaseColor;
	if (UMaterialInstanceDynamic* Material = Body->CreateDynamicMaterialInstance(0))
	{
		Material->SetVectorParameterValue(TEXT("Color"), VisibleColor);
	}

	// 움직이는 메시를 지정한 펫은 그 메시에도 같은 색을 입힘
	if (GetMesh()->GetSkeletalMeshAsset())
	{
		if (UMaterialInstanceDynamic* Material = GetMesh()->CreateDynamicMaterialInstance(0))
		{
			Material->SetVectorParameterValue(TEXT("Color"), VisibleColor);
		}
	}

	Smoke->SetEmitting(Element && Element->Ability == ERootPetAbility::Furnace);
	Spray->SetEmitting(false);
	Needle->SetVisibility(false);
	if (UMaterialInstanceDynamic* NeedleMaterial = Needle->CreateDynamicMaterialInstance(0))
	{
		NeedleMaterial->SetVectorParameterValue(TEXT("Color"), ElementColor);
	}
	Treasure = nullptr;
	SetActorTickEnabled(Element && (Element->IdleAnimation || Element->Ability == ERootPetAbility::Compass));
	Lamp->SetVisibility(Element && Element->Ability == ERootPetAbility::Battery);
	Lamp->SetLightColor(ElementColor);
	GetCharacterMovement()->MaxWalkSpeed = WalkSpeed * GetSpeedScale();

	if (Element && Element->Ability != ERootPetAbility::None)
	{
		GetWorldTimerManager().SetTimer(
			WorkTimerHandle, this, &ARootPet::Work, Element->WorkInterval / GetSpeedScale(), true);
	}
	else
	{
		GetWorldTimerManager().ClearTimer(WorkTimerHandle);
	}
}

float ARootPet::GetBoost() const
{
	const ARootGameState* RootGameState = GetWorld()->GetGameState<ARootGameState>();
	const bool bBoosted = Element && Element->BoostWeather && RootGameState
		&& RootGameState->GetCurrentWeather() == Element->BoostWeather;
	return bBoosted ? Element->BoostScale : 1.0f;
}

float ARootPet::GetSpeedScale() const
{
	const ARootGameState* RootGameState = GetWorld()->GetGameState<ARootGameState>();
	const URootWeatherData* Weather = RootGameState ? RootGameState->GetCurrentWeather() : nullptr;
	return bFrozen && Weather ? GetBoost() * Weather->PetSpeedScale : GetBoost();
}

bool ARootPet::IsWarming(const AActor& Target) const
{
	return Element && Element->Ability == ERootPetAbility::Furnace && GetDistanceTo(&Target) <= WorkRadius;
}

bool ARootPet::IsCooled(const AActor& Target)
{
	for (const ARootPet* Pet : GetFollowing(Target.GetWorld()))
	{
		if (Pet->Element && Pet->Element->Ability == ERootPetAbility::Cooler && Pet->GetDistanceTo(&Target) <= Pet->WorkRadius)
		{
			return true;
		}
	}
	return false;
}

bool ARootPet::IsFreezing() const
{
	const ARootGameState* RootGameState = GetWorld()->GetGameState<ARootGameState>();
	const URootWeatherData* Weather = RootGameState ? RootGameState->GetCurrentWeather() : nullptr;
	if (!Weather || Weather->PetSpeedScale >= 1.0f || (Element && Element->Ability == ERootPetAbility::Cooler))
	{
		return false;
	}

	// 화염 펫은 자기 자신도 따뜻하게 함
	for (const ARootPet* Pet : TActorRange<ARootPet>(GetWorld()))
	{
		if (Pet->IsWarming(*this))
		{
			return false;
		}
	}
	for (const ARootHeater* Heater : TActorRange<ARootHeater>(GetWorld()))
	{
		if (Heater->IsWarming(*this))
		{
			return false;
		}
	}
	return true;
}

void ARootPet::UpdateFreezing()
{
	const bool bNewFrozen = IsFreezing();
	if (bFrozen != bNewFrozen)
	{
		bFrozen = bNewFrozen;
		ApplyElement();
	}
}

float ARootPet::GetPowerOutput() const
{
	const bool bSupplying = Element && Element->Ability == ERootPetAbility::Battery && !bFollowing;
	return bSupplying ? Element->PowerOutput * GetBoost() : 0.0f;
}

void ARootPet::HandleWeatherChanged(URootWeatherData* NewWeather)
{
	bFrozen = IsFreezing();
	ApplyElement();
}

APawn* ARootPet::GetPlayerPawn() const
{
	const APlayerController* PlayerController = GetWorld()->GetFirstPlayerController();
	return PlayerController ? PlayerController->GetPawn() : nullptr;
}

void ARootPet::CallTo(const APawn* Caller)
{
	SetFollowing(true);
	URootAudioSubsystem::Play(this, ERootSound::Pet, 0.6f, 0.05f);
	AppearNear(*Caller);
}

void ARootPet::AppearNear(const APawn& Target)
{
	const FVector Start = Target.GetActorLocation();
	const FRotator Facing(0.0f, Target.GetActorRotation().Yaw, 0.0f);
	FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(RootPetAppear), false, this);
	QueryParams.AddIgnoredActor(&Target);
	for (const float Yaw : { 180.0f, 90.0f, -90.0f, 0.0f })
	{
		// 거울 앞처럼 벽을 등지고 있으면 벽 너머로 나가지 않도록 다른 쪽을 찾음
		const FVector Location = Start + (Facing + FRotator(0.0f, Yaw, 0.0f)).Vector() * RootPetFollowDistance * 0.6f;
		if (!GetWorld()->LineTraceTestByChannel(Start, Location, ECC_Visibility, QueryParams) && TeleportTo(Location, Facing))
		{
			return;
		}
	}
}

void ARootPet::UpdateFollow()
{
	UpdateFreezing();

	AAIController* AIController = Cast<AAIController>(GetController());
	APawn* PlayerPawn = GetPlayerPawn();
	if (!AIController || !PlayerPawn)
	{
		return;
	}

	const bool bMoving = AIController->GetMoveStatus() == EPathFollowingStatus::Moving;
	if (!bFollowing)
	{
		if (bMoving)
		{
			AIController->StopMovement();
		}
		return;
	}

	const float Distance = GetDistanceTo(PlayerPawn);
	if (Distance > RootPetTeleportDistance)
	{
		AppearNear(*PlayerPawn);
	}
	else if (Distance > RootPetFollowDistance && !bMoving)
	{
		AIController->MoveToActor(PlayerPawn, RootPetFollowDistance * 0.5f);
	}
}

void ARootPet::Work()
{
	switch (Element->Ability)
	{
	case ERootPetAbility::Furnace:
		Smelt();
		break;
	case ERootPetAbility::Laser:
		FireLaser();
		break;
	case ERootPetAbility::Battery:
		// 전력은 시설이 GetPowerOutput으로 직접 확인
		ShockEnemy();
		break;
	case ERootPetAbility::Waterer:
		WaterTile();
		break;
	case ERootPetAbility::Cooler:
		ShieldCrops();
		break;
	case ERootPetAbility::Compass:
		FindTreasure();
		break;
	case ERootPetAbility::Gifter:
		BringGift();
		break;
	case ERootPetAbility::Prospector:
		// 광석을 캘 때 RollExtraOre로 확인
	case ERootPetAbility::None:
		break;
	}
}

void ARootPet::BringGift()
{
	const APawn* PlayerPawn = GetPlayerPawn();
	const ARootGameState* RootGameState = GetWorld()->GetGameState<ARootGameState>();
	if (!bFollowing || !PlayerPawn || !RootGameState || Element->Gifts.IsEmpty()
		|| LastGiftDay == RootGameState->GetCurrentDay() || GetDistanceTo(PlayerPawn) > WorkRadius)
	{
		return;
	}

	const FRootItemStack& Gift = Element->Gifts[FMath::RandHelper(Element->Gifts.Num())];
	if (Gift.IsEmpty())
	{
		return;
	}
	LastGiftDay = RootGameState->GetCurrentDay();
	PlayWorkAnimation();
	ARootItemPickup::SpawnDrop(this, Gift);
	ARootPlayerController::ShowMessageTo(PlayerPawn, FText::Format(LOCTEXT("Gift", "{0}: 어디선가 {1} {2}개를 물어 왔습니다"),
		PetName, Gift.Item->DisplayName, FText::AsNumber(Gift.Count)));
}

void ARootPet::Smelt() const
{
	const APawn* PlayerPawn = GetPlayerPawn();
	const ARootPlayerState* RootPlayerState = PlayerPawn ? PlayerPawn->GetPlayerState<ARootPlayerState>() : nullptr;
	const FRootItemStack& Input = Element->SmeltInput;
	const FRootItemStack& Output = Element->SmeltOutput;
	if (!bSmelting || !RootPlayerState || Input.IsEmpty() || Output.IsEmpty() || GetDistanceTo(PlayerPawn) > WorkRadius)
	{
		return;
	}

	URootInventoryComponent* Inventory = RootPlayerState->GetInventory();
	if (!Inventory->HasSpaceFor(Output.Item, Output.Count) || !Inventory->RemoveItem(Input.Item, Input.Count))
	{
		return;
	}

	Inventory->AddItem(Output.Item, Output.Count);
	ARootPlayerController::ShowMessageTo(PlayerPawn,
		FText::Format(LOCTEXT("Smelted", "{0}: +{1} {2}"), PetName, FText::AsNumber(Output.Count), Output.Item->DisplayName));
}

void ARootPet::FireLaser()
{
	ARootMineral* Target = nullptr;
	float NearestDistance = WorkRadius;
	for (ARootMineral* Mineral : TActorRange<ARootMineral>(GetWorld()))
	{
		const float Distance = GetDistanceTo(Mineral);
		if (!Mineral->IsMined() && Distance <= NearestDistance)
		{
			NearestDistance = Distance;
			Target = Mineral;
		}
	}

	if (!Target)
	{
		return;
	}

	ShowBeamTo(*Target);
	UGameplayStatics::ApplyDamage(Target, Element->LaserDamage, GetController(), this, URootLaserDamageType::StaticClass());
}

void ARootPet::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (Element && Element->IdleAnimation)
	{
		UpdateAnimation(DeltaSeconds);
	}
	UpdateNeedle(DeltaSeconds);
}

void ARootPet::UpdateAnimation(float DeltaSeconds)
{
	URootResidentAnimInstance* Animation = Cast<URootResidentAnimInstance>(GetMesh()->GetAnimInstance());
	if (!Animation)
	{
		return;
	}

	WorkAnimationTime = FMath::Max(WorkAnimationTime - DeltaSeconds, 0.0f);
	const float Speed = GetVelocity().Size2D();
	if (Speed > 10.0f && Element->RunAnimation)
	{
		WorkAnimationTime = 0.0f;
		Animation->Play(Element->RunAnimation, true, FMath::Clamp(Speed / Element->RunAnimationSpeed, 0.5f, 2.0f));
	}
	else if (WorkAnimationTime <= 0.0f)
	{
		Animation->Play(Element->IdleAnimation, true);
	}
}

void ARootPet::PlayWorkAnimation()
{
	URootResidentAnimInstance* Animation = Cast<URootResidentAnimInstance>(GetMesh()->GetAnimInstance());
	if (Animation && Element->WorkAnimation && GetVelocity().Size2D() < 10.0f)
	{
		Animation->Play(Element->WorkAnimation, false);
		WorkAnimationTime = Element->WorkAnimation->GetPlayLength();
	}
}

void ARootPet::TurnTo(const FVector& Location)
{
	if (GetVelocity().Size2D() < 10.0f)
	{
		SetActorRotation(FRotator(0.0f, (Location - GetActorLocation()).Rotation().Yaw, 0.0f));
	}
}

void ARootPet::WaterTile()
{
	ARootFarmTile* Target = nullptr;
	float NearestDistance = WorkRadius;
	for (ARootFarmTile* Tile : TActorRange<ARootFarmTile>(GetWorld()))
	{
		const float Distance = GetDistanceTo(Tile);
		if (Distance <= NearestDistance && Tile->NeedsWater())
		{
			NearestDistance = Distance;
			Target = Tile;
		}
	}
	if (!Target)
	{
		return;
	}

	const FVector Location = Target->GetActorLocation();
	TurnTo(Location);
	PlayWorkAnimation();
	Target->WaterIfNeeded();
	ARootEffect::Spawn(this, ERootEffect::Water, Location + FVector(0.0f, 0.0f, 8.0f));
	URootAudioSubsystem::PlayAt(this, ERootSound::Water, Location, 0.45f, 0.1f);

	// 걷는 중에는 엉뚱한 곳으로 뿜지 않도록 물줄기를 생략
	if (GetVelocity().Size2D() < 10.0f)
	{
		const float Reach = FMath::Max(NearestDistance - Spray->GetRelativeLocation().X, 60.0f);
		const float Speed = FMath::Sqrt(RootSprayGravity * Reach);
		Spray->Settings.MinSpeed = Speed * 0.9f;
		Spray->Settings.MaxSpeed = Speed * 1.04f;
		Spray->SetEmitting(true);
		GetWorldTimerManager().SetTimer(SprayTimerHandle, this, &ARootPet::StopSpray, RootSprayTime, false);
	}
}

void ARootPet::StopSpray()
{
	Spray->SetEmitting(false);
}

void ARootPet::ShieldCrops()
{
	const ARootGameState* RootGameState = GetWorld()->GetGameState<ARootGameState>();
	if (!RootGameState || !Element->ShieldWeather || RootGameState->GetCurrentWeather() != Element->ShieldWeather)
	{
		return;
	}

	int32 ShieldedCount = 0;
	for (ARootFarmTile* Tile : TActorRange<ARootFarmTile>(GetWorld()))
	{
		if (GetDistanceTo(Tile) <= WorkRadius && Tile->NeedsProtection())
		{
			Tile->ProtectToday();
			ARootEffect::Flash(*Tile, FLinearColor(0.35f, 0.75f, 1.0f), 0.5f, 0.6f);
			++ShieldedCount;
		}
	}
	if (ShieldedCount > 0)
	{
		PlayWorkAnimation();
		ARootPlayerController::ShowMessageTo(GetPlayerPawn(), FText::Format(
			LOCTEXT("Shielded", "{0}: 찬바람으로 작물 {1}칸을 지켰습니다"), PetName, FText::AsNumber(ShieldedCount)));
	}
}

void ARootPet::FindTreasure()
{
	AActor* Nearest = nullptr;
	float NearestDistance = Element->CompassRange;
	for (AActor* Actor : TActorRange<AActor>(GetWorld()))
	{
		const float Distance = GetDistanceTo(Actor);
		if (Distance <= NearestDistance && FMath::Abs(Actor->GetActorLocation().Z - GetActorLocation().Z) <= RootCompassMaxHeight
			&& IsTreasure(*Actor))
		{
			NearestDistance = Distance;
			Nearest = Actor;
		}
	}

	if (Nearest && Treasure != Nearest)
	{
		TurnTo(Nearest->GetActorLocation());
		PlayWorkAnimation();
		URootAudioSubsystem::PlayAt(this, ERootSound::Pet, GetActorLocation(), 0.7f, 0.05f);
		const FText Format = Nearest->IsA<ARootChestDeposit>()
			? LOCTEXT("FoundChest", "{0}: {1}m 떨어진 곳에 보물 상자가 있습니다")
			: LOCTEXT("FoundItem", "{0}: {1}m 떨어진 곳에 귀한 물건이 떨어져 있습니다");
		ARootPlayerController::ShowMessageTo(GetPlayerPawn(),
			FText::Format(Format, PetName, FText::AsNumber(FMath::CeilToInt32(NearestDistance / 100.0f))));
	}
	Treasure = Nearest;
}

void ARootPet::UpdateNeedle(float DeltaSeconds)
{
	const AActor* Target = Treasure.Get();
	const FVector ToTarget = Target ? Target->GetActorLocation() - GetActorLocation() : FVector::ZeroVector;
	const bool bPointing = Target && ToTarget.Size2D() > RootCompassArriveDistance;
	Needle->SetVisibility(bPointing);
	if (bPointing)
	{
		// 바늘이 흔들리다가 천천히 맞춰지는 느낌을 줌
		const FRotator Aim(0.0f, ToTarget.Rotation().Yaw + 5.0f * FMath::Sin(GetWorld()->GetTimeSeconds() * 5.0f), 0.0f);
		Needle->SetWorldRotation(FMath::RInterpTo(Needle->GetComponentRotation(), Aim, DeltaSeconds, 5.0f));
	}
}

void ARootPet::ShockEnemy()
{
	const ARootGameState* RootGameState = GetWorld()->GetGameState<ARootGameState>();
	if (!RootGameState || !Element->BoostWeather || RootGameState->GetCurrentWeather() != Element->BoostWeather)
	{
		return;
	}

	if (ARootEnemy* Target = FindNearestEnemy(WorkRadius))
	{
		StrikeEnemy(*Target, Element->OverchargeDamage);
	}
}

void ARootPet::Attack()
{
	if (!bFollowing)
	{
		return;
	}

	if (ARootEnemy* Target = FindNearestEnemy(AttackRange))
	{
		StrikeEnemy(*Target, AttackDamage);
	}
}

bool ARootPet::HasClearShot(const AActor& Target) const
{
	return !GetWorld()->LineTraceTestByObjectType(
		GetActorLocation(), Target.GetActorLocation(), FCollisionObjectQueryParams(ECC_WorldStatic));
}

ARootEnemy* ARootPet::FindNearestEnemy(float Range) const
{
	ARootEnemy* Target = nullptr;
	float NearestDistance = Range;
	for (ARootEnemy* Enemy : TActorRange<ARootEnemy>(GetWorld()))
	{
		const float Distance = GetDistanceTo(Enemy);
		if (Distance <= NearestDistance && HasClearShot(*Enemy))
		{
			NearestDistance = Distance;
			Target = Enemy;
		}
	}
	return Target;
}

void ARootPet::StrikeEnemy(ARootEnemy& Enemy, float Damage)
{
	ShowBeamTo(Enemy);

	// 함께 다니는 펫이 많을수록 한 마리의 공격은 약해짐
	const float DamageScale = GetCompanionDamageScale(bFollowing ? GetFollowing(GetWorld()).Num() : 1);
	UGameplayStatics::ApplyDamage(&Enemy, Damage * DamageScale, GetController(), this, nullptr);
}

void ARootPet::ShowBeamTo(const AActor& Target)
{
	TurnTo(Target.GetActorLocation());

	UMeshComponent* TargetBody = FindBody(Target);
	UMeshComponent* PetBody = FindBody(*this);
	const FVector Center = GetActorLocation();
	const FVector Goal = TargetBody ? TargetBody->Bounds.Origin : Target.GetActorLocation();
	const FVector Start = PetBody ? FindSurface(*PetBody, Center, Goal) : Center;
	const FVector End = TargetBody ? FindSurface(*TargetBody, Goal, Start) : Goal;

	const FLinearColor BeamColor = Element ? Element->BodyColor : NeutralColor;
	Laser->Shoot(Start, End, BeamColor, RootPetLaserVisibleTime);
	ARootEffect::Spawn(this, ERootEffect::LaserMuzzle, Start, (End - Start).Rotation(), BeamColor);
	ARootEffect::Spawn(this, ERootEffect::LaserHit, End + (Start - End).GetSafeNormal() * 3.0, (Start - End).Rotation(), BeamColor);
}

FRootPetState ARootPet::GetState() const
{
	FRootPetState State;
	State.PetName = PetName;
	State.Element = Element;
	State.FeedingElement = FeedingElement;
	State.FeedCount = FeedCount;
	State.bFollowing = bFollowing;
	State.bSmelting = bSmelting;
	State.bDyed = bDyed;
	State.DyeColor = DyeColor;
	State.Transform = GetActorTransform();
	State.LastGiftDay = LastGiftDay;
	return State;
}

void ARootPet::RestoreState(const FRootPetState& State)
{
	if (!State.PetName.IsEmpty())
	{
		PetName = State.PetName;
	}
	Element = State.Element;
	FeedingElement = State.FeedingElement;
	FeedCount = State.FeedCount;
	bFollowing = State.bFollowing;
	bSmelting = State.bSmelting;
	bDyed = State.bDyed;
	DyeColor = State.DyeColor;
	LastGiftDay = State.LastGiftDay;
	SetActorLocationAndRotation(State.Transform.GetLocation(), State.Transform.GetRotation(), false, nullptr,
		ETeleportType::TeleportPhysics);
	ApplyElement();
}

#undef LOCTEXT_NAMESPACE
