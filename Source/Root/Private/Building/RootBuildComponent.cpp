#include "Building/RootBuildComponent.h"

#include "Achievement/RootAchievements.h"
#include "Building/RootBuildableData.h"
#include "Building/RootBuilding.h"
#include "Building/RootBuildZone.h"
#include "Building/RootCabinInterior.h"
#include "Building/RootRangePreviewComponent.h"
#include "Building/RootRelocation.h"
#include "CollisionQueryParams.h"
#include "CollisionShape.h"
#include "Components/CapsuleComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/ShapeComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Core/RootKeys.h"
#include "Core/RootPlayerState.h"
#include "Dungeon/RootPortal.h"
#include "Engine/HitResult.h"
#include "Engine/OverlapResult.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Farming/RootFarmGrid.h"
#include "Farming/RootFarmTile.h"
#include "GameFramework/Character.h"
#include "Interaction/RootInteractionComponent.h"
#include "Inventory/RootInventoryComponent.h"
#include "Inventory/RootItemData.h"
#include "Inventory/RootItemPickup.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Pet/RootPet.h"
#include "Player/RootPlayerController.h"
#include "Quest/RootQuestComponent.h"
#include "Save/RootSaveSubsystem.h"
#include "UI/RootMenuWidget.h"
#include "UObject/ConstructorHelpers.h"

#define LOCTEXT_NAMESPACE "RootBuildComponent"

namespace
{
	const FLinearColor RootValidPreviewColor(0.0f, 0.8f, 0.2f);
	const FLinearColor RootInvalidPreviewColor(0.9f, 0.05f, 0.05f);
	const FLinearColor RootDemolishColor(1.0f, 0.02f, 0.02f);
	const FLinearColor RootRelocateColor(0.05f, 0.45f, 1.0f);
	constexpr float RootPreviewOpacity = 0.7f;
	constexpr float RootTargetOpacity = 0.55f;

	// 이보다 기울어진 바닥에는 지을 수 없음
	constexpr float RootMinFloorNormalZ = 0.95f;

	// 바닥과 이웃한 건물을 겹친 것으로 보지 않기 위한 여유
	constexpr float RootBuildFloorClearance = 10.0f;
	constexpr float RootBuildSideClearance = 5.0f;
	constexpr float RootBuildCheckHeight = 100.0f;

	// 한 칸을 함께 쓰는 두 건물의 중심이 이보다 어긋나면 겹친 것으로 봄
	constexpr double RootSharedTileTolerance = 5.0;

	// 칸에 맞추지 않는 장식을 놓는 간격과 한 번에 돌리는 각도
	constexpr double RootFreeSnapSize = 10.0;
	constexpr float RootFreeYawStep = 45.0f;
	constexpr float RootGridYawStep = 90.0f;

	// 작거나 납작한 것은 바라본 바닥에서 이 거리 안에 있으면 고름
	constexpr float RootSelectAssistRadius = 60.0f;
	constexpr double RootFloorTraceDistance = 300.0;

	// 집 안에서 이보다 곧게 선 면은 벽으로 봄
	constexpr double RootMaxWallNormalZ = 0.3;
	constexpr double RootIndoorFloorTraceDistance = 500.0;

	// 벽을 찾으면서 지나쳐 볼 수 있는 가구의 수
	constexpr int32 RootMaxWallTraceCount = 8;

	// 맞닿게 건 것을 겹친 것으로 보지 않기 위한 여유
	constexpr double RootWallItemClearance = 2.0;

	FCollisionObjectQueryParams GetBuildObjectTypes()
	{
		FCollisionObjectQueryParams ObjectParams;
		ObjectParams.AddObjectTypesToQuery(ECC_WorldStatic);
		ObjectParams.AddObjectTypesToQuery(ECC_WorldDynamic);
		ObjectParams.AddObjectTypesToQuery(ECC_Pawn);
		return ObjectParams;
	}

	bool BlocksPawn(const UPrimitiveComponent* Component)
	{
		return Component && Component->GetCollisionResponseToChannel(ECC_Pawn) == ECR_Block;
	}

	// 벽에 건 것은 몸을 막지 않지만 자리는 차지함
	bool TakesSpace(const FOverlapResult& Overlap)
	{
		const ARootBuilding* Building = Cast<ARootBuilding>(Overlap.GetActor());
		return BlocksPawn(Overlap.GetComponent()) || (Building && Building->GetData() && Building->GetData()->IsWallItem());
	}

	// 눈에 보이는 메시만 모음. 연기 같은 입자와 벨트의 쇠판은 뺌
	void CollectVisibleMeshes(const AActor& Actor, TArray<const UMeshComponent*>& OutMeshes)
	{
		TInlineComponentArray<UMeshComponent*> MeshComponents(&Actor);
		for (const UMeshComponent* MeshComponent : MeshComponents)
		{
			const UStaticMeshComponent* StaticMesh = Cast<UStaticMeshComponent>(MeshComponent);
			const USkeletalMeshComponent* SkeletalMesh = Cast<USkeletalMeshComponent>(MeshComponent);
			const bool bHasAsset = (StaticMesh && StaticMesh->GetStaticMesh())
				|| (SkeletalMesh && SkeletalMesh->GetSkeletalMeshAsset());
			if (bHasAsset && MeshComponent->IsVisible() && !MeshComponent->IsA<UInstancedStaticMeshComponent>())
			{
				OutMeshes.Add(MeshComponent);
			}
		}
	}

	TArray<const UMeshComponent*> GetVisibleMeshes(const AActor& Target)
	{
		TArray<const UMeshComponent*> Meshes;
		CollectVisibleMeshes(Target, Meshes);
		for (const AActor* Linked : RootRelocation::GetLinkedActors(Target))
		{
			// 상인의 머리 위에 떠 있는 비행선은 자리를 차지하지 않음
			if (Linked->IsA<ARootFarmTile>())
			{
				CollectVisibleMeshes(*Linked, Meshes);
			}
		}

		return Meshes;
	}
}

URootBuildComponent::URootBuildComponent()
{
	// 건축 중에만 Tick 사용
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = false;

	static ConstructorHelpers::FObjectFinder<UMaterialInterface> OverlayFinder(
		TEXT("/Game/Root/Art/Materials/M_BuildOverlay.M_BuildOverlay"));
	OverlayMaterial = OverlayFinder.Object;
}

APawn* URootBuildComponent::GetPawn() const
{
	return CastChecked<APawn>(GetOwner());
}

URootInventoryComponent* URootBuildComponent::GetInventory() const
{
	const ARootPlayerState* RootPlayerState = GetPawn()->GetPlayerState<ARootPlayerState>();
	return RootPlayerState ? RootPlayerState->GetInventory() : nullptr;
}

void URootBuildComponent::OpenMenu()
{
	Cancel();

	if (ARootPlayerController* PlayerController = Cast<ARootPlayerController>(GetPawn()->GetController()))
	{
		PlayerController->OpenMenu(LOCTEXT("Title", "건축"),
			[WeakThis = TWeakObjectPtr<URootBuildComponent>(this)](URootMenuWidget& Menu)
			{
				if (WeakThis.IsValid())
				{
					WeakThis->BuildMenu(Menu);
				}
			},
			PlayerController->GetBuildAction());
	}
}

void URootBuildComponent::BuildMenu(URootMenuWidget& Menu)
{
	const TWeakObjectPtr<URootBuildComponent> WeakThis(this);
	const URootInventoryComponent* Inventory = GetInventory();
	if (!Inventory)
	{
		return;
	}

	AddModeEntry(Menu, LOCTEXT("RelocateEntry", "재배치"), LOCTEXT("RelocateDetail", "이미 놓인 것을 다른 자리로 옮김"),
		EMode::SelectTarget);
	AddModeEntry(Menu, LOCTEXT("DemolishEntry", "철거"), LOCTEXT("DemolishDetail", "재료를 모두 돌려받음"), EMode::Demolish);

	AddFurnitureEntries(Menu);

	Menu.AddHeader(LOCTEXT("BuildHeader", "짓기"));
	for (URootBuildableData* Data : Buildables)
	{
		if (!Data)
		{
			continue;
		}

		const bool bUnlocked = !Data->RequiredBlueprint || Inventory->GetItemCount(Data->RequiredBlueprint) > 0;
		const FText Detail = bUnlocked
			? URootInventoryComponent::DescribeItems(Data->Cost)
			: FText::Format(LOCTEXT("NeedsBlueprint", "{0} 필요"), Data->RequiredBlueprint->DisplayName);

		Menu.AddEntry(Data->DisplayName, Detail, bUnlocked && Inventory->HasItems(Data->Cost),
			[WeakThis, Data]()
			{
				if (WeakThis.IsValid())
				{
					WeakThis->StartPlacing(Data);
				}
			});
	}
}

void URootBuildComponent::AddFurnitureEntries(URootMenuWidget& Menu)
{
	const ARootPlayerState* RootPlayerState = GetPawn()->GetPlayerState<ARootPlayerState>();
	const ARootCabinInterior* Interior = ARootCabinInterior::Find(GetWorld());
	const TWeakObjectPtr<URootBuildComponent> WeakThis(this);
	TArray<URootBuildableData*> Applied;
	for (const ERootRoomSurface Surface : { ERootRoomSurface::Wallpaper, ERootRoomSurface::Flooring })
	{
		if (URootBuildableData* Data = Interior ? Interior->GetSurface(Surface) : nullptr)
		{
			Applied.Add(Data);
		}
	}
	if (!RootPlayerState || (RootPlayerState->GetFurniture().IsEmpty() && Applied.IsEmpty()))
	{
		return;
	}

	Menu.AddHeader(LOCTEXT("FurnitureHeader", "내 가구"));
	for (URootBuildableData* Data : Applied)
	{
		Menu.AddEntry(Data->DisplayName, LOCTEXT("AppliedSurface", "바르는 중, 누르면 떼어 냄"), true,
			[WeakThis, Surface = Data->Surface]()
			{
				if (WeakThis.IsValid())
				{
					WeakThis->ApplySurface(Surface, nullptr);
				}
			},
			FRootKeys::Describe(Data->Description), Data->GetIcon());
	}
	for (const TPair<TObjectPtr<URootBuildableData>, int32>& Owned : RootPlayerState->GetFurniture())
	{
		URootBuildableData* Data = Owned.Key;
		if (!Data || Owned.Value <= 0)
		{
			continue;
		}

		if (Data->Surface != ERootRoomSurface::None)
		{
			Menu.AddEntry(Data->DisplayName, FText::Format(LOCTEXT("OwnedSurface", "{0}개, 누르면 집 안에 바름"), FText::AsNumber(Owned.Value)), true,
				[WeakThis, Data]()
				{
					if (WeakThis.IsValid())
					{
						WeakThis->ApplySurface(Data->Surface, Data);
					}
				},
				FRootKeys::Describe(Data->Description), Data->GetIcon());
			continue;
		}

		FText Place = LOCTEXT("PlaceAnywhere", "어디에나");
		switch (Data->Placement)
		{
		case ERootPlacement::Indoor:
			Place = LOCTEXT("PlaceIndoor", "집 안");
			break;
		case ERootPlacement::Outdoor:
			Place = LOCTEXT("PlaceOutdoor", "농장");
			break;
		case ERootPlacement::Wall:
			Place = LOCTEXT("PlaceWall", "집 안의 벽");
			break;
		default:
			break;
		}
		Menu.AddEntry(Data->DisplayName, FText::Format(LOCTEXT("OwnedFurniture", "{0}개, {1}"), FText::AsNumber(Owned.Value), Place), true,
			[WeakThis, Data]()
			{
				if (WeakThis.IsValid())
				{
					WeakThis->StartPlacing(Data);
				}
			},
			FRootKeys::Describe(Data->Description), Data->GetIcon());
	}
}

void URootBuildComponent::ApplySurface(ERootRoomSurface Surface, URootBuildableData* NewData)
{
	ARootPlayerState* RootPlayerState = GetPawn()->GetPlayerState<ARootPlayerState>();
	ARootCabinInterior* Interior = ARootCabinInterior::Find(GetWorld());
	if (!RootPlayerState || !Interior || !Interior->Contains(*GetPawn()))
	{
		// 안내가 메뉴 뒤에 가리지 않게 닫음
		if (ARootPlayerController* PlayerController = Cast<ARootPlayerController>(GetPawn()->GetController()))
		{
			PlayerController->CloseModal();
		}
		ARootPlayerController::ShowMessageTo(GetPawn(), LOCTEXT("SurfaceIndoors", "집 안에서만 바꿀 수 있습니다"));
		return;
	}
	if (NewData && RootPlayerState->GetFurnitureCount(NewData) <= 0)
	{
		return;
	}

	if (NewData)
	{
		RootPlayerState->AddFurniture(NewData, -1);
	}
	RootPlayerState->AddFurniture(Interior->SetSurface(Surface, NewData), 1);
	ARootPlayerController::ShowMessageTo(GetPawn(), NewData
		? FText::Format(LOCTEXT("SurfaceApplied", "{0}|hpp(을,를) 발랐습니다"), NewData->DisplayName)
		: LOCTEXT("SurfaceRemoved", "떼어 내어 내 가구에 넣었습니다"));
}

void URootBuildComponent::AddModeEntry(URootMenuWidget& Menu, const FText& Name, const FText& Detail, EMode NewMode)
{
	Menu.AddEntry(Name, Detail, true,
		[WeakThis = TWeakObjectPtr<URootBuildComponent>(this), NewMode]()
		{
			if (WeakThis.IsValid())
			{
				WeakThis->StartMode(NewMode);
			}
		});
}

void URootBuildComponent::StartMode(EMode NewMode)
{
	if (ARootPlayerController* PlayerController = Cast<ARootPlayerController>(GetPawn()->GetController()))
	{
		PlayerController->CloseModal();
	}

	ClearPreview();
	Mode = NewMode;
	SourceTransform = FTransform::Identity;
	HeightOffset = 0.0;
	PlacementYaw = 0.0f;
	bCanPlace = false;

	// 바라보는 대상을 여기서 강조하므로 상호작용 강조와 겹치지 않게 함
	if (URootInteractionComponent* Interaction = GetOwner()->FindComponentByClass<URootInteractionComponent>())
	{
		Interaction->SetSuspended(true);
	}

	PreviewMaterial = UMaterialInstanceDynamic::Create(OverlayMaterial, this);
	PreviewMaterial->SetScalarParameterValue(TEXT("Opacity"), RootPreviewOpacity);
	TargetMaterial = UMaterialInstanceDynamic::Create(OverlayMaterial, this);
	TargetMaterial->SetScalarParameterValue(TEXT("Opacity"), RootTargetOpacity);
	TargetMaterial->SetVectorParameterValue(TEXT("Color"), Mode == EMode::Demolish ? RootDemolishColor : RootRelocateColor);

	SetComponentTickEnabled(true);
}

void URootBuildComponent::StartPlacing(URootBuildableData* Data)
{
	StartMode(EMode::Place);
	if (!Data->BuildingClass)
	{
		Cancel();
		return;
	}

	SelectedData = Data;
	Footprint = FFootprint();
	Footprint.Tiles = Data->SizeInTiles;
	Footprint.HalfSize = FVector2D(Data->SizeInTiles) * ARootBuilding::GridSize * 0.5;
	Footprint.Height = RootBuildCheckHeight;

	// 실제 건물과 같은 메시를 초록이나 빨강으로 칠해 미리 보여 줌
	const ARootBuilding* DefaultBuilding = Data->BuildingClass->GetDefaultObject<ARootBuilding>();
	const UStaticMeshComponent* SourceMesh = DefaultBuilding->GetMesh();
	AddPreview(*SourceMesh, FTransform::Identity);
	PreviewOffsets.Last() = SourceMesh->GetRelativeTransform();
	if (const UStaticMeshComponent* MovingMesh = DefaultBuilding->GetMovingMesh())
	{
		AddPreview(*MovingMesh, FTransform::Identity);
		PreviewOffsets.Last() = MovingMesh->GetRelativeTransform() * SourceMesh->GetRelativeTransform();
	}
	AddRangePreview(*DefaultBuilding);

	if (Data->IsFurniture() && Data->Mesh)
	{
		CastChecked<UStaticMeshComponent>(PreviewMeshes.Last())->SetStaticMesh(Data->GetMesh());
		for (int32 Index = 0; Index < PreviewMeshes.Last()->GetNumMaterials(); ++Index)
		{
			PreviewMeshes.Last()->SetMaterial(Index, PreviewMaterial);
		}
		SetFurnitureFootprint(*Data);
	}
	if (Data->IsFurniture() && Data->SpinMesh)
	{
		AddPreview(*SourceMesh, FTransform::Identity);
		PreviewOffsets.Last() = FTransform(Data->SpinLocation);
		CastChecked<UStaticMeshComponent>(PreviewMeshes.Last())->SetStaticMesh(Data->SpinMesh);
		for (int32 Index = 0; Index < PreviewMeshes.Last()->GetNumMaterials(); ++Index)
		{
			PreviewMeshes.Last()->SetMaterial(Index, PreviewMaterial);
		}
	}
}

void URootBuildComponent::SetFurnitureFootprint(const URootBuildableData& Data)
{
	// 가구는 칸에 맞추지 않고 메시의 크기만큼 자리를 차지함
	const FBox Bounds = Data.Mesh->GetBoundingBox();
	Footprint.Tiles = FIntPoint::ZeroValue;
	Footprint.Center = Data.HasOwnFootprint() ? FVector2D::ZeroVector : FVector2D(Bounds.GetCenter());
	Footprint.HalfSize = Data.HasOwnFootprint() ? Data.FootprintSize * 0.5 : FVector2D(Bounds.GetExtent());
	Footprint.Height = Data.bWalkable ? 0.0 : Bounds.Max.Z;
}

void URootBuildComponent::StartRelocating()
{
	const AActor* Held = Target.Get();
	if (!Held)
	{
		ARootPlayerController::ShowMessageTo(GetPawn(), LOCTEXT("NothingToRelocate", "옮길 것을 바라보세요"));
		return;
	}

	Mode = EMode::Relocate;
	SourceTransform = Held->GetActorTransform();
	PlacementYaw = static_cast<float>(Held->GetActorRotation().Yaw);
	HeightOffset = GetHeightAboveFloor(*Held);
	Footprint = MeasureTarget();

	const FTransform Origin(SourceTransform.GetRotation(), SourceTransform.GetLocation());
	for (const UMeshComponent* Source : GetVisibleMeshes(*Held))
	{
		AddPreview(*Source, Origin);
	}
	if (const ARootBuilding* Building = Cast<ARootBuilding>(Held))
	{
		AddRangePreview(*Building);
	}
	UpdatePreview();
}

void URootBuildComponent::Confirm()
{
	switch (Mode)
	{
	case EMode::Place:
		Place();
		break;
	case EMode::Demolish:
		Demolish();
		break;
	case EMode::SelectTarget:
		StartRelocating();
		break;
	case EMode::Relocate:
		Relocate();
		break;
	case EMode::None:
		break;
	}
}

void URootBuildComponent::Rotate()
{
	// 벽에 거는 것은 늘 방 안쪽을 봄
	if (IsHoldingWallItem())
	{
		return;
	}

	// 비스듬히 놓인 것은 첫 번째에 가장 가까운 다음 각도로 맞춰짐
	const float YawStep = Footprint.Tiles.X > 0 ? RootGridYawStep : RootFreeYawStep;
	PlacementYaw = FRotator::ClampAxis((FMath::FloorToFloat(PlacementYaw / YawStep + UE_KINDA_SMALL_NUMBER) + 1.0f) * YawStep);
}

void URootBuildComponent::GoBack()
{
	if (Mode == EMode::Relocate)
	{
		StartMode(EMode::SelectTarget);
		return;
	}

	Cancel();
}

void URootBuildComponent::Cancel()
{
	if (Mode == EMode::None)
	{
		return;
	}

	Mode = EMode::None;
	SelectedData = nullptr;
	SetComponentTickEnabled(false);
	SetTarget(nullptr);
	ClearPreview();

	if (URootInteractionComponent* Interaction = GetOwner()->FindComponentByClass<URootInteractionComponent>())
	{
		Interaction->SetSuspended(false);
	}
}

void URootBuildComponent::Place()
{
	URootInventoryComponent* Inventory = GetInventory();
	if (!Inventory || !bCanPlace)
	{
		ARootPlayerController::ShowMessageTo(GetPawn(), IsHoldingWallItem()
			? LOCTEXT("WallBlocked", "집 안의 빈 벽을 바라보세요")
			: LOCTEXT("Blocked", "여기에는 지을 수 없습니다"));
		return;
	}

	ARootPlayerState* RootPlayerState = GetPawn()->GetPlayerState<ARootPlayerState>();
	const bool bFurniture = SelectedData->IsFurniture();
	const bool bPaid = bFurniture
		? RootPlayerState->GetFurnitureCount(SelectedData) > 0
		: Inventory->RemoveItems(SelectedData->Cost);
	if (!bPaid)
	{
		ARootPlayerController::ShowMessageTo(GetPawn(), bFurniture
			? LOCTEXT("NoFurniture", "남은 가구가 없습니다")
			: LOCTEXT("NotEnough", "재료가 모자랍니다"));
		Cancel();
		return;
	}

	if (bFurniture)
	{
		RootPlayerState->AddFurniture(SelectedData, -1);
	}

	// 재료가 남아 있으면 이어서 지을 수 있도록 미리보기를 유지
	ARootBuilding::Spawn(GetWorld(), SelectedData, PlacementTransform);
	URootQuestComponent::Report(this, ERootQuestGoal::Build, SelectedData);
	UpdatePreview();
}

void URootBuildComponent::Demolish()
{
	URootInventoryComponent* Inventory = GetInventory();
	ARootBuilding* Building = Cast<ARootBuilding>(Target.Get());
	if (!Inventory || !Building || !Building->GetData())
	{
		ARootPlayerController::ShowMessageTo(GetPawn(), LOCTEXT("NothingToDemolish", "철거할 건물을 바라보세요"));
		return;
	}

	// 산 가구는 다시 내 가구로 들어감
	if (Building->GetData()->IsFurniture())
	{
		GetPawn()->GetPlayerState<ARootPlayerState>()->AddFurniture(Building->GetData(), 1);
	}

	TArray<FRootItemStack> Refunds = Building->GetRefund();
	Refunds.Append(Building->GetStoredItems());
	for (FRootItemStack& Stack : Refunds)
	{
		if (!Stack.IsEmpty())
		{
			Stack.Count -= Inventory->AddItem(Stack.Item, Stack.Count);
			ARootItemPickup::SpawnDrop(Building, Stack);
		}
	}

	Building->Destroy();
	URootAchievements::Report(*this, RootDeed::Demolish);
}

void URootBuildComponent::Relocate()
{
	AActor* Held = Target.Get();
	if (Held && !bCanPlace)
	{
		ARootPlayerController::ShowMessageTo(GetPawn(), LOCTEXT("RelocateBlocked", "여기에는 놓을 수 없습니다"));
		return;
	}

	if (Held)
	{
		RootRelocation::MoveTo(*Held, PlacementTransform);
		GetWorld()->GetSubsystem<URootSaveSubsystem>()->RecordMoved(*Held);

		// 따라오던 펫이 옮긴 자리에서 바로 돌아오지 않게 함
		if (ARootPet* Pet = Cast<ARootPet>(Held))
		{
			Pet->Stay();
		}
	}

	// 이어서 다른 것도 옮길 수 있음
	StartMode(EMode::SelectTarget);
}

bool URootBuildComponent::GetView(FVector& OutLocation, FVector& OutDirection) const
{
	const AController* PlayerController = GetPawn()->GetController();
	if (!PlayerController)
	{
		return false;
	}

	FRotator ViewRotation;
	PlayerController->GetPlayerViewPoint(OutLocation, ViewRotation);
	OutDirection = ViewRotation.Vector();
	return true;
}

bool URootBuildComponent::TraceView(FHitResult& OutHit) const
{
	FVector ViewLocation;
	FVector ViewDirection;
	if (!GetView(ViewLocation, ViewDirection))
	{
		return false;
	}

	FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(RootBuild), false, GetOwner());
	IgnoreHeldActors(QueryParams);
	const FVector End = ViewLocation + ViewDirection * BuildDistance;
	const bool bHit = GetWorld()->LineTraceSingleByChannel(OutHit, ViewLocation, End, ECC_Camera, QueryParams);

	// 살수기는 카메라가 지나쳐 가므로, 한 칸을 함께 쓸 건물은 따로 찾음
	TArray<FHitResult> Hits;
	GetWorld()->LineTraceMultiByObjectType(Hits, ViewLocation, bHit ? OutHit.ImpactPoint : End, GetBuildObjectTypes(), QueryParams);
	for (const FHitResult& Hit : Hits)
	{
		if (CanShareTileWith(Hit.GetActor()))
		{
			OutHit = Hit;
			return true;
		}
	}
	return bHit;
}

void URootBuildComponent::DropToFloorIndoors(FHitResult& InOutHit) const
{
	if (FMath::Abs(InOutHit.ImpactNormal.Z) > RootMaxWallNormalZ
		|| !ARootBuildZone::IsIndoorsAt(GetWorld(), GetPawn()->GetActorLocation()))
	{
		return;
	}

	// 벽에서 물건의 두께만큼 떨어진 곳에 붙여 놓음
	const FVector Out = InOutHit.ImpactNormal.GetSafeNormal2D();
	const FQuat Rotation = FRotator(0.0f, PlacementYaw, 0.0f).Quaternion();
	const double Reach = FMath::Abs(Out | Rotation.GetAxisX()) * Footprint.HalfSize.X
		+ FMath::Abs(Out | Rotation.GetAxisY()) * Footprint.HalfSize.Y + RootBuildSideClearance;
	const FVector Start = InOutHit.ImpactPoint + Out * Reach - Rotation.RotateVector(FVector(Footprint.Center, 0.0));

	FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(RootBuildIndoorFloor), false, GetOwner());
	IgnoreHeldActors(QueryParams);
	FHitResult Floor;
	if (GetWorld()->LineTraceSingleByChannel(Floor, Start, Start - FVector(0.0, 0.0, RootIndoorFloorTraceDistance), ECC_Camera, QueryParams))
	{
		InOutHit = Floor;
	}
}

void URootBuildComponent::IgnoreHeldActors(FCollisionQueryParams& QueryParams) const
{
	const AActor* Held = Mode == EMode::Relocate ? Target.Get() : nullptr;
	if (Held)
	{
		QueryParams.AddIgnoredActor(Held);
		QueryParams.AddIgnoredActors(RootRelocation::GetLinkedActors(*Held));
	}
}

AActor* URootBuildComponent::FindTarget() const
{
	FVector ViewLocation;
	FVector ViewDirection;
	if (!GetView(ViewLocation, ViewDirection))
	{
		return nullptr;
	}

	// 카메라와 플레이어 사이에 있는 것은 고르지 않음
	const double PawnDistance = FMath::Max(0.0, (GetPawn()->GetActorLocation() - ViewLocation) | ViewDirection);
	const FVector Start = ViewLocation + ViewDirection * PawnDistance;
	const FVector End = ViewLocation + ViewDirection * FMath::Max<double>(BuildDistance, PawnDistance);

	// 단순 충돌이 없는 태양광 패널과 가운데가 빈 출입구도 보이는 면으로 잡음
	FHitResult Blocking;
	if (AActor* Candidate = TraceTarget(Start, End, true, &Blocking))
	{
		return Candidate;
	}

	// 난초처럼 가는 것은 조준이 줄기와 꽃 사이로 빠지므로, 보이는 면이 없으면 단순 충돌로 한 번 더 찾음
	const FVector VisibleEnd = Blocking.bBlockingHit ? Blocking.ImpactPoint : End;
	if (AActor* Candidate = TraceTarget(Start, VisibleEnd, false, nullptr))
	{
		return Candidate;
	}

	// 철거는 정확히 바라본 건물만 고름
	return Mode == EMode::SelectTarget && Blocking.bBlockingHit ? FindTargetNear(Blocking.ImpactPoint) : nullptr;
}

AActor* URootBuildComponent::TraceTarget(const FVector& Start, const FVector& End, bool bVisibleFaces, FHitResult* OutBlocking) const
{
	const FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(RootBuildTarget), bVisibleFaces, GetOwner());
	TArray<FHitResult> Hits;
	GetWorld()->LineTraceMultiByObjectType(Hits, Start, End, GetBuildObjectTypes(), QueryParams);

	for (const FHitResult& Hit : Hits)
	{
		// 온실 안에 서 있을 때처럼 이미 충돌 안에서 시작한 것은 바라본 것이 아님
		if (!bVisibleFaces && Hit.bStartPenetrating)
		{
			continue;
		}

		// 보관함의 수거 범위 같은 보이지 않는 영역은 지나침. 펫은 캡슐로만 잡힘
		AActor* Candidate = RootRelocation::GetWhole(Hit.GetActor());
		const bool bInvisibleArea = Hit.GetComponent() && Hit.GetComponent()->IsA<UShapeComponent>()
			&& Candidate && !Candidate->IsA<APawn>();
		if (!bInvisibleArea && CanTarget(Candidate))
		{
			return Candidate;
		}

		if (OutBlocking && BlocksPawn(Hit.GetComponent()))
		{
			*OutBlocking = Hit;
			OutBlocking->bBlockingHit = true;
			break;
		}
	}

	return nullptr;
}

AActor* URootBuildComponent::FindTargetNear(const FVector& Location) const
{
	const FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(RootBuildTarget), true, GetOwner());
	TArray<FOverlapResult> Overlaps;
	GetWorld()->OverlapMultiByObjectType(Overlaps, Location, FQuat::Identity, GetBuildObjectTypes(),
		FCollisionShape::MakeSphere(RootSelectAssistRadius), QueryParams);

	AActor* Nearest = nullptr;
	double NearestDistance = TNumericLimits<double>::Max();
	for (const FOverlapResult& Overlap : Overlaps)
	{
		AActor* Candidate = RootRelocation::GetWhole(Overlap.GetActor());
		if (!CanTarget(Candidate))
		{
			continue;
		}

		const double Distance = FVector::DistSquared(Candidate->GetActorLocation(), Location);
		if (Distance < NearestDistance)
		{
			NearestDistance = Distance;
			Nearest = Candidate;
		}
	}

	return Nearest;
}

bool URootBuildComponent::CanTarget(const AActor* Candidate) const
{
	if (!Candidate)
	{
		return false;
	}

	if (Mode == EMode::Demolish)
	{
		const ARootBuilding* Building = Cast<ARootBuilding>(Candidate);
		return Building && Building->GetData();
	}

	return RootRelocation::CanRelocate(*Candidate);
}

void URootBuildComponent::SetTarget(AActor* NewTarget)
{
	if (Target.Get() == NewTarget)
	{
		return;
	}

	const auto SetTargetOverlay = [](const AActor* Actor, UMaterialInterface* Overlay)
	{
		if (Actor)
		{
			URootInteractionComponent::SetOverlay(Actor, Overlay);
			for (const AActor* Linked : RootRelocation::GetLinkedActors(*Actor))
			{
				URootInteractionComponent::SetOverlay(Linked, Overlay);
			}
		}
	};

	SetTargetOverlay(Target.Get(), nullptr);
	SetTargetOverlay(NewTarget, TargetMaterial);
	Target = NewTarget;
}

void URootBuildComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	switch (Mode)
	{
	case EMode::Demolish:
	case EMode::SelectTarget:
		SetTarget(FindTarget());
		break;
	case EMode::Relocate:
		// 옮기는 사이에 대상이 사라졌으면 다시 고름
		if (!Target.IsValid())
		{
			StartMode(EMode::SelectTarget);
			break;
		}
		UpdatePreview();
		break;
	case EMode::Place:
		UpdatePreview();
		break;
	case EMode::None:
		break;
	}
}

void URootBuildComponent::AddPreview(const UMeshComponent& Source, const FTransform& Origin)
{
	UMeshComponent* Preview = nullptr;
	if (const UStaticMeshComponent* StaticSource = Cast<UStaticMeshComponent>(&Source))
	{
		UStaticMeshComponent* StaticPreview = NewObject<UStaticMeshComponent>(GetOwner());
		StaticPreview->SetStaticMesh(StaticSource->GetStaticMesh());
		Preview = StaticPreview;
	}
	else if (const USkeletalMeshComponent* SkeletalSource = Cast<USkeletalMeshComponent>(&Source))
	{
		// 상인과 펫은 지금 움직이는 자세를 그대로 따라 함
		USkeletalMeshComponent* SkeletalPreview = NewObject<USkeletalMeshComponent>(GetOwner());
		SkeletalPreview->SetSkeletalMeshAsset(SkeletalSource->GetSkeletalMeshAsset());
		SkeletalPreview->SetLeaderPoseComponent(const_cast<USkeletalMeshComponent*>(SkeletalSource));
		Preview = SkeletalPreview;
	}

	if (!Preview)
	{
		return;
	}

	Preview->SetMobility(EComponentMobility::Movable);
	Preview->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Preview->SetCanEverAffectNavigation(false);
	Preview->SetCastShadow(false);
	Preview->SetVisibility(false);
	Preview->RegisterComponent();
	for (int32 Index = 0; Index < Preview->GetNumMaterials(); ++Index)
	{
		Preview->SetMaterial(Index, PreviewMaterial);
	}

	PreviewMeshes.Add(Preview);
	PreviewOffsets.Add(Source.GetComponentTransform().GetRelativeTransform(Origin));
}

void URootBuildComponent::AddRangePreview(const ARootBuilding& Building)
{
	if (Building.GetRangeHalfSize() <= 0.0f)
	{
		return;
	}

	RangePreview = NewObject<URootRangePreviewComponent>(GetOwner());
	RangePreview->SetMobility(EComponentMobility::Movable);
	RangePreview->SetVisibility(false);
	RangePreview->RegisterComponent();
	RangePreview->SetBuilding(Building);
}

void URootBuildComponent::UpdateRangePreview(bool bVisible)
{
	if (!RangePreview)
	{
		return;
	}

	RangePreview->SetVisibility(bVisible);
	if (bVisible)
	{
		FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(RootBuildRange), false, GetOwner());
		IgnoreHeldActors(QueryParams);
		RangePreview->ShowAt(PlacementTransform.GetLocation(), QueryParams);
	}
}

void URootBuildComponent::ClearPreview()
{
	if (RangePreview)
	{
		RangePreview->DestroyComponent();
		RangePreview = nullptr;
	}

	for (UMeshComponent* Preview : PreviewMeshes)
	{
		if (Preview)
		{
			Preview->DestroyComponent();
		}
	}

	PreviewMeshes.Reset();
	PreviewOffsets.Reset();
}

void URootBuildComponent::SetPreviewVisible(bool bVisible)
{
	for (UMeshComponent* Preview : PreviewMeshes)
	{
		Preview->SetVisibility(bVisible);
	}
}

const URootBuildableData* URootBuildComponent::GetHeldData() const
{
	if (Mode == EMode::Relocate)
	{
		const ARootBuilding* Building = Cast<ARootBuilding>(Target.Get());
		return Building ? Building->GetData() : nullptr;
	}
	return SelectedData;
}

bool URootBuildComponent::IsHoldingWallItem() const
{
	const URootBuildableData* Data = Mode == EMode::Place || Mode == EMode::Relocate ? GetHeldData() : nullptr;
	return Data && Data->IsWallItem() && Data->Mesh;
}

bool URootBuildComponent::FindWallPlacement(FTransform& OutPlacement, bool& bOutClear) const
{
	FVector ViewLocation;
	FVector ViewDirection;
	const ARootCabinInterior* Interior = ARootCabinInterior::Find(GetWorld());
	if (!Interior || !Interior->Contains(*GetPawn()) || !GetView(ViewLocation, ViewDirection))
	{
		return false;
	}

	FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(RootBuildWall), false, GetOwner());
	IgnoreHeldActors(QueryParams);
	for (int32 Count = 0; Count < RootMaxWallTraceCount; ++Count)
	{
		FHitResult Hit;
		if (!GetWorld()->LineTraceSingleByChannel(Hit, ViewLocation, ViewLocation + ViewDirection * BuildDistance, ECC_Camera, QueryParams)
			|| !Hit.GetActor())
		{
			return false;
		}
		if (Hit.GetActor() == Interior)
		{
			if (FMath::Abs(Hit.ImpactNormal.Z) > RootMaxWallNormalZ)
			{
				return false;
			}
			bOutClear = Interior->FindWallMount(Hit.ImpactPoint, Hit.ImpactNormal, GetHeldData()->Mesh->GetBoundingBox(), OutPlacement);
			return true;
		}
		QueryParams.AddIgnoredActor(Hit.GetActor());
	}
	return false;
}

bool URootBuildComponent::CanHangAt(const FTransform& Transform, const FBox& Bounds) const
{
	FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(RootBuildWallOverlap), false);
	IgnoreHeldActors(QueryParams);

	const FVector HalfExtent = (Bounds.GetExtent() - FVector(RootWallItemClearance)).ComponentMax(FVector::OneVector);
	TArray<FOverlapResult> Overlaps;
	GetWorld()->OverlapMultiByObjectType(Overlaps, Transform.TransformPosition(Bounds.GetCenter()), Transform.GetRotation(),
		GetBuildObjectTypes(), FCollisionShape::MakeBox(HalfExtent), QueryParams);
	for (const FOverlapResult& Overlap : Overlaps)
	{
		const AActor* Other = Overlap.GetActor();
		if (Other && !Other->IsA<ARootCabinInterior>() && !Other->IsA<APawn>() && TakesSpace(Overlap))
		{
			return false;
		}
	}
	return true;
}

void URootBuildComponent::UpdateWallPreview()
{
	bool bClear = false;
	const bool bFound = FindWallPlacement(PlacementTransform, bClear);
	SetPreviewVisible(bFound);
	bCanPlace = bFound && bClear && CanHangAt(PlacementTransform, GetHeldData()->Mesh->GetBoundingBox());
	if (bFound)
	{
		ShowPreviewAtPlacement();
	}
}

void URootBuildComponent::UpdatePreview()
{
	if (IsHoldingWallItem())
	{
		UpdateWallPreview();
		return;
	}

	FHitResult Hit;
	const bool bHit = TraceView(Hit);
	SetPreviewVisible(bHit);
	if (!bHit)
	{
		UpdateRangePreview(false);
		bCanPlace = false;
		return;
	}

	DropToFloorIndoors(Hit);

	const FQuat Turn(FVector::UpVector, FMath::DegreesToRadians(PlacementYaw - SourceTransform.Rotator().Yaw));

	// 한 칸을 함께 쓸 수 있는 건물을 바라보면 옆면이나 윗면에 걸리지 않고 그 건물의 자리에 맞춤
	const bool bSharing = CanShareTileWith(Hit.GetActor());
	FVector Location = bSharing ? Hit.GetActor()->GetActorLocation() : SnapToGrid(Hit.ImpactPoint);

	// 작물 위에 놓는 것은 온실의 밭처럼 격자에서 벗어난 칸에도 가운데를 맞춤
	const ARootBuilding* Held = GetHeldBuilding();
	if (Held && Held->LeavesRoomForCrop(FVector::ZeroVector) && Hit.GetActor() && Hit.GetActor()->IsA<ARootFarmTile>())
	{
		Location = FVector(FVector2D(Hit.GetActor()->GetActorLocation()), Hit.ImpactPoint.Z);
	}
	Location.Z += HeightOffset;
	const bool bOnFloor = bSharing || Hit.ImpactNormal.Z >= RootMinFloorNormalZ;
	PlacementTransform = FTransform(Turn * SourceTransform.GetRotation(), Location, SourceTransform.GetScale3D());
	bCanPlace = bOnFloor && CanPlaceAt(PlacementTransform)
		&& CanArriveAt(PlacementTransform);
	ShowPreviewAtPlacement();

	// 벽의 옆면이나 집 안처럼 시설을 놓을 수 없는 곳에서는 범위를 보여 주지 않음
	UpdateRangePreview(bOnFloor && IsPlacementAllowedAt(Location));
}

void URootBuildComponent::ShowPreviewAtPlacement()
{
	const FTransform Origin(PlacementTransform.GetRotation(), PlacementTransform.GetLocation());
	for (int32 Index = 0; Index < PreviewMeshes.Num(); ++Index)
	{
		PreviewMeshes[Index]->SetWorldTransform(PreviewOffsets[Index] * Origin);
	}
	PreviewMaterial->SetVectorParameterValue(TEXT("Color"), bCanPlace ? RootValidPreviewColor : RootInvalidPreviewColor);
}

URootBuildComponent::FFootprint URootBuildComponent::MeasureTarget() const
{
	const AActor& Held = *Target;
	const FTransform Origin(Held.GetActorQuat(), Held.GetActorLocation());
	FBox Bounds(ForceInit);
	for (const UMeshComponent* Mesh : GetVisibleMeshes(Held))
	{
		Bounds += Mesh->CalcBounds(Mesh->GetComponentTransform().GetRelativeTransform(Origin)).GetBox();
	}

	FFootprint Result;
	if (!Bounds.IsValid)
	{
		return Result;
	}

	Result.Center = FVector2D(Bounds.GetCenter());
	Result.HalfSize = FVector2D(Bounds.GetExtent());
	Result.Height = Bounds.Max.Z + HeightOffset;

	const ARootBuilding* Building = Cast<ARootBuilding>(&Held);
	const bool bFarm = Held.IsA<ARootFarmGrid>();
	const bool bFurniture = Building && Building->GetData() && Building->GetData()->IsFurniture();
	if (bFurniture)
	{
		// 가구와 양탄자는 메시의 크기 그대로 씀
		Result.Height = Building->GetData()->bWalkable ? 0.0 : Result.Height;
		if (Building->GetData()->HasOwnFootprint())
		{
			Result.Center = FVector2D::ZeroVector;
			Result.HalfSize = Building->GetData()->FootprintSize * 0.5;
		}
	}
	else if (Building || bFarm)
	{
		// 데이터가 없는 건물과 농장은 메시 크기에 맞는 칸 수를 구함
		Result.Tiles = Building && Building->GetData()
			? Building->GetSizeInTiles()
			: FIntPoint(FMath::Max(1, FMath::RoundToInt32(Result.HalfSize.X * 2.0 / ARootBuilding::GridSize)),
				FMath::Max(1, FMath::RoundToInt32(Result.HalfSize.Y * 2.0 / ARootBuilding::GridSize)));
		Result.Center = FVector2D::ZeroVector;
		Result.HalfSize = FVector2D(Result.Tiles) * ARootBuilding::GridSize * 0.5;
		Result.Height = RootBuildCheckHeight;
		Result.bIgnorePawns = bFarm;
	}

	return Result;
}

double URootBuildComponent::GetHeightAboveFloor(const AActor& Actor) const
{
	FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(RootBuildFloor), false, GetOwner());
	IgnoreHeldActors(QueryParams);

	const FVector Location = Actor.GetActorLocation();
	FHitResult Hit;
	if (!GetWorld()->LineTraceSingleByChannel(Hit, Location + FVector(0.0, 0.0, RootBuildFloorClearance),
		Location - FVector(0.0, 0.0, RootFloorTraceDistance), ECC_Pawn, QueryParams))
	{
		return 0.0;
	}

	// 살수기 밑의 수확기처럼 같은 자리에 다른 것이 서 있으면 둘 다 바닥에 있는 것
	if (Hit.bStartPenetrating)
	{
		return 0.0;
	}

	// 얇은 발판 위에 놓인 것은 맨바닥에 놓인 것과 같게 봄
	const double Height = Location.Z - Hit.ImpactPoint.Z;
	return FMath::Abs(Height) <= RootBuildFloorClearance ? 0.0 : Height;
}

FVector URootBuildComponent::SnapToGrid(const FVector& Location) const
{
	if (Footprint.Tiles.X <= 0)
	{
		return FVector(FMath::GridSnap(Location.X, RootFreeSnapSize), FMath::GridSnap(Location.Y, RootFreeSnapSize), Location.Z);
	}

	// 90도나 270도로 돌리면 가로와 세로 칸 수가 바뀜
	const bool bSideways = FMath::RoundToInt32(PlacementYaw / RootGridYawStep) % 2 != 0;
	const int32 SizeX = bSideways ? Footprint.Tiles.Y : Footprint.Tiles.X;
	const int32 SizeY = bSideways ? Footprint.Tiles.X : Footprint.Tiles.Y;

	// 홀수 칸은 칸의 중심에, 짝수 칸은 칸의 경계에 중심을 맞춤
	const auto Snap = [](double Value, int32 TileCount)
	{
		const double Offset = TileCount % 2 == 0 ? ARootBuilding::GridSize * 0.5 : 0.0;
		return FMath::GridSnap(Value - Offset, static_cast<double>(ARootBuilding::GridSize)) + Offset;
	};

	return FVector(Snap(Location.X, SizeX), Snap(Location.Y, SizeY), Location.Z);
}

bool URootBuildComponent::IsPlacementAllowedAt(const FVector& Location) const
{
	const bool bIndoors = ARootBuildZone::IsIndoorsAt(GetWorld(), Location);
	const URootBuildableData* Data = GetHeldData();

	// 데이터가 없는 침대나 광석은 원래 있던 쪽에만 놓음
	if (Mode == EMode::Relocate && !Data)
	{
		return bIndoors == ARootBuildZone::IsIndoorsAt(GetWorld(), SourceTransform.GetLocation());
	}

	return !Data || Data->Placement == ERootPlacement::Anywhere || (Data->Placement == ERootPlacement::Indoor) == bIndoors;
}

bool URootBuildComponent::CanPlaceAt(const FTransform& Transform) const
{
	if (!ARootBuildZone::AllowsBuildingAt(GetWorld(), Transform.GetLocation()) || !IsPlacementAllowedAt(Transform.GetLocation()))
	{
		return false;
	}

	// 웅덩이나 발판처럼 납작한 것은 다른 것과 겹쳐도 됨
	const double CheckHeight = Footprint.Height - RootBuildFloorClearance;
	if (CheckHeight <= 0.0)
	{
		return true;
	}
	if (CoversCrop(Transform))
	{
		return false;
	}

	const FVector HalfExtent(
		FMath::Max(Footprint.HalfSize.X - RootBuildSideClearance, 1.0),
		FMath::Max(Footprint.HalfSize.Y - RootBuildSideClearance, 1.0),
		CheckHeight * 0.5);
	const FVector Center = Transform.GetLocation() + Transform.GetRotation().RotateVector(FVector(Footprint.Center, 0.0))
		+ FVector(0.0, 0.0, RootBuildFloorClearance + HalfExtent.Z - HeightOffset);

	FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(RootBuildOverlap), false);
	IgnoreHeldActors(QueryParams);

	TArray<FOverlapResult> Overlaps;
	GetWorld()->OverlapMultiByObjectType(Overlaps, Center, Transform.GetRotation(), GetBuildObjectTypes(),
		FCollisionShape::MakeBox(HalfExtent), QueryParams);

	// 막지 않는 감지 영역과 떨어진 아이템 위에는 지을 수 있음
	for (const FOverlapResult& Overlap : Overlaps)
	{
		const bool bIgnored = Footprint.bIgnorePawns && Overlap.GetActor() && Overlap.GetActor()->IsA<APawn>();
		const bool bShared = CanShareTileWith(Overlap.GetActor())
			&& FVector::Dist2D(Overlap.GetActor()->GetActorLocation(), Transform.GetLocation()) < RootSharedTileTolerance;
		if (!bIgnored && !bShared && TakesSpace(Overlap))
		{
			return false;
		}
	}

	return true;
}

const ARootBuilding* URootBuildComponent::GetHeldBuilding() const
{
	if (Mode == EMode::Relocate)
	{
		return Cast<ARootBuilding>(Target.Get());
	}
	return SelectedData && SelectedData->BuildingClass ? SelectedData->BuildingClass->GetDefaultObject<ARootBuilding>() : nullptr;
}

bool URootBuildComponent::CanShareTileWith(const AActor* Other) const
{
	const ARootBuilding* Building = Cast<ARootBuilding>(Other);
	const ARootBuilding* Held = GetHeldBuilding();
	return Building && Held && Held->CanShareTile(*Building);
}

bool URootBuildComponent::CoversCrop(const FTransform& Transform) const
{
	// 펫은 밭을 밟고 다니므로 작물 옆에도 내려놓을 수 있음
	const AActor* Held = Mode == EMode::Relocate ? Target.Get() : nullptr;
	if (Held && Held->IsA<APawn>())
	{
		return false;
	}

	const ARootBuilding* HeldBuilding = GetHeldBuilding();
	const FTransform Origin(Transform.GetRotation(), Transform.GetLocation());
	for (const ARootFarmTile* Tile : TActorRange<ARootFarmTile>(GetWorld()))
	{
		// 옮기는 농장이나 온실에 딸린 밭은 함께 움직임
		if (!Tile->HasCrop() || (Held && Tile->GetOwner() == Held))
		{
			continue;
		}

		// 살수기는 작물 위에 놓을 수 있음
		if (HeldBuilding && HeldBuilding->LeavesRoomForCrop(Tile->GetActorLocation() - Transform.GetLocation()))
		{
			continue;
		}

		const FVector Offset = Origin.InverseTransformPosition(Tile->GetActorLocation()) - FVector(Footprint.Center, 0.0);
		if (FMath::Abs(Offset.X) < Footprint.HalfSize.X + ARootFarmTile::CropRadius
			&& FMath::Abs(Offset.Y) < Footprint.HalfSize.Y + ARootFarmTile::CropRadius
			&& FMath::Abs(Offset.Z + HeightOffset) < Footprint.Height)
		{
			return true;
		}
	}
	return false;
}

bool URootBuildComponent::CanArriveAt(const FTransform& TargetTransform) const
{
	const AActor* Held = Mode == EMode::Relocate ? Target.Get() : nullptr;
	const ACharacter* Character = Cast<ACharacter>(GetPawn());
	if (!Held || !Character || !Held->IsA<ARootPortal>())
	{
		return true;
	}

	FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(RootBuildArrival), false, GetOwner());
	IgnoreHeldActors(QueryParams);

	// 던전에서 돌아온 플레이어가 벽에 끼거나 밖으로 떨어지지 않게 함
	const FCollisionShape Body = Character->GetCapsuleComponent()->GetCollisionShape();
	for (const AActor* Arrival : RootRelocation::GetLinkedActors(*Held))
	{
		const FVector Location = RootRelocation::GetLinkedTransform(*Arrival, *Held, TargetTransform).GetLocation();
		const bool bHasFloor = GetWorld()->LineTraceTestByChannel(
			Location, Location - FVector(0.0, 0.0, RootFloorTraceDistance), ECC_Pawn, QueryParams);
		if (!bHasFloor || GetWorld()->OverlapBlockingTestByChannel(Location, FQuat::Identity, ECC_Pawn, Body, QueryParams))
		{
			return false;
		}
	}

	return true;
}

FText URootBuildComponent::GetPromptText() const
{
	if (IsHoldingWallItem())
	{
		return FRootKeys::Describe(LOCTEXT("WallPrompt", "벽을 바라보고 [{Attack}] 걸기  [{Guard}] 그만두기"));
	}

	switch (Mode)
	{
	case EMode::Place:
		return FRootKeys::Describe(LOCTEXT("PlacePrompt", "[{Attack}] 짓기  [{QuickSwitch}] 돌리기  [{Guard}] 그만두기"));
	case EMode::Demolish:
		return FRootKeys::Describe(Target.IsValid()
			? LOCTEXT("DemolishPrompt", "[{Attack}] 빨간색 건물 철거  [{Guard}] 그만두기")
			: LOCTEXT("DemolishAimPrompt", "철거할 건물을 바라보세요  [{Guard}] 그만두기"));
	case EMode::SelectTarget:
		return FRootKeys::Describe(Target.IsValid()
			? LOCTEXT("SelectPrompt", "[{Attack}] 파란색으로 표시된 것 옮기기  [{Guard}] 그만두기")
			: LOCTEXT("SelectAimPrompt", "옮길 것을 바라보세요  [{Guard}] 그만두기"));
	case EMode::Relocate:
		return FRootKeys::Describe(LOCTEXT("RelocatePrompt", "[{Attack}] 여기에 놓기  [{QuickSwitch}] 돌리기  [{Guard}] 취소"));
	case EMode::None:
		break;
	}

	return FText::GetEmpty();
}

#undef LOCTEXT_NAMESPACE
