#include "Inventory/RootItemPickup.h"

#include "CollisionQueryParams.h"
#include "Combat/RootWeaponData.h"
#include "Components/PointLightComponent.h"
#include "Components/SceneComponent.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Core/RootPlayerState.h"
#include "Engine/HitResult.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "Inventory/RootInventoryComponent.h"
#include "Inventory/RootItemData.h"
#include "Inventory/RootItemFly.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Player/RootPlayerController.h"
#include "Player/RootWorkMotionComponent.h"
#include "Save/RootSaveSubsystem.h"
#include "UObject/ConstructorHelpers.h"

#define LOCTEXT_NAMESPACE "RootItemPickup"

namespace
{
	constexpr float RootDropScatterRadius = 90.0f;
	constexpr float RootDropTraceDistance = 500.0f;
	constexpr float RootPickupTouchRadius = 20.0f;

	// 떨어진 무기는 비스듬히 기울여 바닥에서 띄움
	constexpr float RootWeaponFloatHeight = 45.0f;
	const FRotator RootWeaponFloatTilt(-65.0f, 0.0f, 0.0f);

	// 빛기둥의 높이와 굵기. 기본 원기둥은 높이와 지름이 100cm
	constexpr float RootBeamHeight = 260.0f;
	constexpr float RootBeamWidth = 5.0f;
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

	// 알이나 씨앗처럼 메시에 충돌이 없는 아이템도 줍고 벨트로 나를 수 있게 함
	TouchArea = CreateDefaultSubobject<USphereComponent>(TEXT("TouchArea"));
	TouchArea->SetupAttachment(SceneRoot);
	TouchArea->SetSphereRadius(RootPickupTouchRadius);
	TouchArea->SetCollisionProfileName(TEXT("OverlapAllDynamic"));
	TouchArea->SetCanEverAffectNavigation(false);

	// WorldMesh가 없는 아이템은 부품 상자로 표시
	static ConstructorHelpers::FObjectFinder<UStaticMesh> BoxMesh(TEXT("/Game/Root/Art/Props/SM_ItemPickup.SM_ItemPickup"));
	PlaceholderMesh = BoxMesh.Object;
	Mesh->SetStaticMesh(PlaceholderMesh);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CylinderMesh(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> BeamFinder(
		TEXT("/Game/Root/Art/Weather/M_WeatherParticle.M_WeatherParticle"));
	BeamMesh = CylinderMesh.Object;
	BeamMaterial = BeamFinder.Object;
}

void ARootItemPickup::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);

	Mesh->SetStaticMesh(Item && Item->WorldMesh ? Item->WorldMesh : PlaceholderMesh);

	// 맵에 저장된 예전 큐브의 크기와 높이가 남지 않도록 매번 되돌림
	Mesh->SetRelativeScale3D(FVector::OneVector);
	Mesh->SetRelativeLocation(FVector::ZeroVector);
}

void ARootItemPickup::BeginPlay()
{
	Super::BeginPlay();

	if (Item && Item->WeaponData)
	{
		ShowAsTreasure(*Item->WeaponData);
	}
}

void ARootItemPickup::ShowAsTreasure(const URootWeaponData& Weapon)
{
	Mesh->SetRelativeLocationAndRotation(FVector(0.0f, 0.0f, RootWeaponFloatHeight), RootWeaponFloatTilt);

	UStaticMeshComponent* Beam = NewObject<UStaticMeshComponent>(this);
	Beam->SetupAttachment(SceneRoot);
	Beam->SetStaticMesh(BeamMesh);
	Beam->SetRelativeLocation(FVector(0.0f, 0.0f, RootBeamHeight * 0.5f));
	Beam->SetRelativeScale3D(FVector(RootBeamWidth, RootBeamWidth, RootBeamHeight) / 100.0f);
	Beam->SetCollisionProfileName(TEXT("NoCollision"));
	Beam->SetCanEverAffectNavigation(false);
	Beam->SetCastShadow(false);
	Beam->RegisterComponent();
	if (UMaterialInstanceDynamic* Material = Beam->CreateDynamicMaterialInstance(0, BeamMaterial))
	{
		Material->SetVectorParameterValue(TEXT("Color"), Weapon.GetRankColor());
		Material->SetScalarParameterValue(TEXT("Glow"), 2.5f);
		Material->SetScalarParameterValue(TEXT("Opacity"), 0.3f);
	}

	UPointLightComponent* Light = NewObject<UPointLightComponent>(this);
	Light->SetupAttachment(SceneRoot);
	Light->SetRelativeLocation(FVector(0.0f, 0.0f, RootWeaponFloatHeight + 30.0f));
	Light->SetIntensityUnits(ELightUnits::Candelas);
	Light->SetIntensity(12.0f);
	Light->SetAttenuationRadius(320.0f);
	Light->SetLightColor(Weapon.GetRankColor());
	Light->SetCastShadows(false);
	Light->RegisterComponent();
}

bool ARootItemPickup::CanInteract(const APawn* Interactor) const
{
	return Item != nullptr && Count > 0;
}

void ARootItemPickup::Interact(APawn* Interactor)
{
	URootWorkMotionComponent::Perform(Interactor, ERootWorkMotion::PickUp, GetActorLocation(),
		[WeakThis = TWeakObjectPtr<ARootItemPickup>(this), Taker = TWeakObjectPtr<APawn>(Interactor)]()
		{
			if (WeakThis.IsValid() && WeakThis->CanInteract(Taker.Get()))
			{
				WeakThis->PickUp(Taker.Get());
			}
		});
}

void ARootItemPickup::PickUp(APawn* Interactor)
{
	const ARootPlayerState* RootPlayerState = Interactor ? Interactor->GetPlayerState<ARootPlayerState>() : nullptr;
	if (!RootPlayerState)
	{
		return;
	}

	// 다 옮기면 이 액터가 없어지므로 뒤에 쓸 것을 먼저 보관
	const URootItemData* TakenItem = Item;
	const FVector From = Mesh->Bounds.Origin;
	const int32 Added = TransferTo(*RootPlayerState->GetInventory());
	ARootItemFly::Launch(*Interactor, TakenItem, Added, From);

	ARootPlayerController::ShowMessageTo(Interactor, Added > 0
		? FText::Format(LOCTEXT("PickedUp", "+{0} {1}"), FText::AsNumber(Added), TakenItem->DisplayName)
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
