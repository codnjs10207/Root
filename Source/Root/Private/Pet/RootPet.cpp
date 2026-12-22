#include "Pet/RootPet.h"

#include "AIController.h"
#include "Combat/RootLaserDamageType.h"
#include "Components/CapsuleComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Core/RootGameState.h"
#include "Core/RootPlayerState.h"
#include "Dungeon/RootMineral.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Inventory/RootInventoryComponent.h"
#include "Inventory/RootItemData.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Navigation/PathFollowingComponent.h"
#include "Pet/RootPetElementData.h"
#include "Player/RootPlayerController.h"
#include "TimerManager.h"
#include "UI/RootMenuWidget.h"
#include "UObject/ConstructorHelpers.h"
#include "Weather/RootWeatherData.h"

#define LOCTEXT_NAMESPACE "RootPet"

namespace
{
	constexpr float RootPetFollowInterval = 0.3f;
	constexpr float RootPetFollowDistance = 220.0f;

	// 이보다 멀어지면 걸어오지 않고 곁에 나타남. 던전 출입구를 지날 때도 따라오게 함
	constexpr float RootPetTeleportDistance = 2500.0f;
	constexpr float RootPetLaserVisibleTime = 0.25f;
}

ARootPet::ARootPet()
{
	PrimaryActorTick.bCanEverTick = false;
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

	LaserBeam = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("LaserBeam"));
	LaserBeam->SetupAttachment(RootComponent);
	LaserBeam->SetStaticMesh(CubeMesh.Object);
	LaserBeam->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	LaserBeam->SetCastShadow(false);
	LaserBeam->SetVisibility(false);

	Lamp = CreateDefaultSubobject<UPointLightComponent>(TEXT("Lamp"));
	Lamp->SetupAttachment(RootComponent);
	Lamp->SetMobility(EComponentMobility::Movable);
	Lamp->SetRelativeLocation(FVector(0.0f, 0.0f, 80.0f));
	Lamp->SetAttenuationRadius(800.0f);
	Lamp->SetVisibility(false);
}

void ARootPet::BeginPlay()
{
	Super::BeginPlay();

	if (ARootGameState* RootGameState = GetWorld()->GetGameState<ARootGameState>())
	{
		RootGameState->OnWeatherChanged.AddDynamic(this, &ARootPet::HandleWeatherChanged);
	}

	GetWorldTimerManager().SetTimer(FollowTimerHandle, this, &ARootPet::UpdateFollow, RootPetFollowInterval, true);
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

	Menu.AddEntry(
		bFollowing ? LOCTEXT("Stay", "여기서 기다려") : LOCTEXT("Follow", "따라와"),
		bFollowing ? LOCTEXT("NowFollowing", "따라오는 중") : LOCTEXT("NowStaying", "머무는 중"),
		true,
		[WeakThis = TWeakObjectPtr<ARootPet>(this)]()
		{
			if (WeakThis.IsValid())
			{
				WeakThis->bFollowing = !WeakThis->bFollowing;
			}
		});

	const ARootPlayerState* RootPlayerState = Interactor->GetPlayerState<ARootPlayerState>();
	if (!RootPlayerState)
	{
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
			});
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

	++FeedCount;
	if (FeedCount < FeedCountToEvolve)
	{
		return;
	}

	Element = FoodElement;
	FeedingElement = nullptr;
	FeedCount = 0;
	ApplyElement();
	ARootPlayerController::ShowMessageTo(Feeder,
		FText::Format(LOCTEXT("Evolved", "{0}: {1} 속성으로 진화했습니다"), PetName, Element->DisplayName));
}

void ARootPet::ApplyElement()
{
	if (UMaterialInstanceDynamic* Material = Body->CreateDynamicMaterialInstance(0))
	{
		Material->SetVectorParameterValue(TEXT("Color"), Element ? Element->BodyColor : NeutralColor);
	}

	if (UMaterialInstanceDynamic* Material = LaserBeam->CreateDynamicMaterialInstance(0))
	{
		Material->SetVectorParameterValue(TEXT("Color"), Element ? Element->BodyColor : NeutralColor);
	}

	Lamp->SetVisibility(Element && Element->Ability == ERootPetAbility::Battery);
	Lamp->SetLightColor(Element ? Element->BodyColor : NeutralColor);
	GetCharacterMovement()->MaxWalkSpeed = WalkSpeed * GetBoost();

	if (Element && Element->Ability != ERootPetAbility::None)
	{
		GetWorldTimerManager().SetTimer(
			WorkTimerHandle, this, &ARootPet::Work, Element->WorkInterval / GetBoost(), true);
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

float ARootPet::GetPowerOutput() const
{
	const bool bSupplying = Element && Element->Ability == ERootPetAbility::Battery && !bFollowing;
	return bSupplying ? Element->PowerOutput * GetBoost() : 0.0f;
}

void ARootPet::HandleWeatherChanged(URootWeatherData* NewWeather)
{
	ApplyElement();
}

APawn* ARootPet::GetPlayerPawn() const
{
	const APlayerController* PlayerController = GetWorld()->GetFirstPlayerController();
	return PlayerController ? PlayerController->GetPawn() : nullptr;
}

void ARootPet::CallTo(const APawn* Caller)
{
	bFollowing = true;

	// 플레이어 뒤쪽에 나타남. 막혀 있으면 엔진이 가까운 빈자리를 찾음
	const FVector Location = Caller->GetActorLocation() - Caller->GetActorForwardVector() * RootPetFollowDistance * 0.6f;
	TeleportTo(Location, Caller->GetActorRotation());
}

void ARootPet::UpdateFollow()
{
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
		CallTo(PlayerPawn);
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
	case ERootPetAbility::None:
		// 전력은 시설이 GetPowerOutput으로 직접 확인
		break;
	}
}

void ARootPet::Smelt() const
{
	const APawn* PlayerPawn = GetPlayerPawn();
	const ARootPlayerState* RootPlayerState = PlayerPawn ? PlayerPawn->GetPlayerState<ARootPlayerState>() : nullptr;
	const FRootItemStack& Input = Element->SmeltInput;
	const FRootItemStack& Output = Element->SmeltOutput;
	if (!RootPlayerState || Input.IsEmpty() || Output.IsEmpty() || GetDistanceTo(PlayerPawn) > WorkRadius)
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

	// 100cm 큐브를 펫과 광석 사이에 가늘게 늘려 광선으로 표시
	const FVector Start = GetActorLocation();
	const FVector ToTarget = Target->GetActorLocation() - Start;
	LaserBeam->SetWorldLocationAndRotation(Start + ToTarget * 0.5f, ToTarget.Rotation());
	LaserBeam->SetWorldScale3D(FVector(ToTarget.Size() / 100.0f, 0.05f, 0.05f));
	LaserBeam->SetVisibility(true);
	GetWorldTimerManager().SetTimer(LaserTimerHandle, this, &ARootPet::HideLaser, RootPetLaserVisibleTime, false);

	UGameplayStatics::ApplyDamage(Target, Element->LaserDamage, GetController(), this, URootLaserDamageType::StaticClass());
}

void ARootPet::HideLaser()
{
	LaserBeam->SetVisibility(false);
}

FRootPetState ARootPet::GetState() const
{
	FRootPetState State;
	State.Element = Element;
	State.FeedingElement = FeedingElement;
	State.FeedCount = FeedCount;
	State.bFollowing = bFollowing;
	State.Transform = GetActorTransform();
	return State;
}

void ARootPet::RestoreState(const FRootPetState& State)
{
	Element = State.Element;
	FeedingElement = State.FeedingElement;
	FeedCount = State.FeedCount;
	bFollowing = State.bFollowing;
	SetActorLocationAndRotation(State.Transform.GetLocation(), State.Transform.GetRotation(), false, nullptr,
		ETeleportType::TeleportPhysics);
	ApplyElement();
}

#undef LOCTEXT_NAMESPACE
