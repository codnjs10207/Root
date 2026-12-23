#include "Building/RootBuildComponent.h"

#include "Building/RootBuildableData.h"
#include "Building/RootBuilding.h"
#include "Building/RootBuildZone.h"
#include "CollisionQueryParams.h"
#include "CollisionShape.h"
#include "Components/StaticMeshComponent.h"
#include "Core/RootPlayerState.h"
#include "Engine/HitResult.h"
#include "Engine/OverlapResult.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Pawn.h"
#include "Inventory/RootInventoryComponent.h"
#include "Inventory/RootItemData.h"
#include "Inventory/RootItemPickup.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Player/RootPlayerController.h"
#include "Quest/RootQuestComponent.h"
#include "UI/RootMenuWidget.h"
#include "UObject/ConstructorHelpers.h"

#define LOCTEXT_NAMESPACE "RootBuildComponent"

namespace
{
	const FLinearColor RootValidPreviewColor(0.0f, 0.8f, 0.2f);
	const FLinearColor RootInvalidPreviewColor(0.9f, 0.05f, 0.05f);

	// 이보다 기울어진 바닥에는 지을 수 없음
	constexpr float RootMinFloorNormalZ = 0.95f;

	// 바닥과 이웃한 건물을 겹친 것으로 보지 않기 위한 여유
	constexpr float RootBuildFloorClearance = 10.0f;
	constexpr float RootBuildSideClearance = 5.0f;
	constexpr float RootBuildCheckHeight = 90.0f;
}

URootBuildComponent::URootBuildComponent()
{
	// 건축 중에만 Tick 사용
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = false;

	static ConstructorHelpers::FObjectFinder<UMaterialInterface> ShapeMaterial(
		TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
	PreviewBaseMaterial = ShapeMaterial.Object;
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

	Menu.AddEntry(LOCTEXT("DemolishEntry", "철거"), LOCTEXT("DemolishDetail", "재료를 모두 돌려받음"), true,
		[WeakThis]()
		{
			if (WeakThis.IsValid())
			{
				WeakThis->StartDemolishing();
			}
		});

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

void URootBuildComponent::StartPlacing(URootBuildableData* Data)
{
	if (ARootPlayerController* PlayerController = Cast<ARootPlayerController>(GetPawn()->GetController()))
	{
		PlayerController->CloseModal();
	}

	if (!Data->BuildingClass)
	{
		return;
	}

	Mode = EMode::Place;
	SelectedData = Data;
	RotationStep = 0;
	bCanPlace = false;

	// 실제 건물과 같은 메시를 초록이나 빨강으로 칠해 미리 보여 줌
	const UStaticMeshComponent* SourceMesh = Data->BuildingClass->GetDefaultObject<ARootBuilding>()->GetMesh();
	Preview = NewObject<UStaticMeshComponent>(GetOwner());
	Preview->SetMobility(EComponentMobility::Movable);
	Preview->SetStaticMesh(SourceMesh->GetStaticMesh());
	Preview->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Preview->SetCastShadow(false);
	Preview->SetVisibility(false);
	Preview->RegisterComponent();

	PreviewMaterial = UMaterialInstanceDynamic::Create(PreviewBaseMaterial, this);
	for (int32 Index = 0; Index < Preview->GetNumMaterials(); ++Index)
	{
		Preview->SetMaterial(Index, PreviewMaterial);
	}

	SetComponentTickEnabled(true);
}

void URootBuildComponent::StartDemolishing()
{
	if (ARootPlayerController* PlayerController = Cast<ARootPlayerController>(GetPawn()->GetController()))
	{
		PlayerController->CloseModal();
	}

	Mode = EMode::Demolish;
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
	case EMode::None:
		break;
	}
}

void URootBuildComponent::Rotate()
{
	RotationStep = (RotationStep + 1) % 4;
}

void URootBuildComponent::Cancel()
{
	Mode = EMode::None;
	SelectedData = nullptr;
	SetComponentTickEnabled(false);

	if (Preview)
	{
		Preview->DestroyComponent();
		Preview = nullptr;
	}
}

void URootBuildComponent::Place()
{
	URootInventoryComponent* Inventory = GetInventory();
	if (!Inventory || !bCanPlace)
	{
		ARootPlayerController::ShowMessageTo(GetPawn(), LOCTEXT("Blocked", "여기에는 지을 수 없습니다"));
		return;
	}

	if (!Inventory->RemoveItems(SelectedData->Cost))
	{
		ARootPlayerController::ShowMessageTo(GetPawn(), LOCTEXT("NotEnough", "재료가 모자랍니다"));
		Cancel();
		return;
	}

	// 재료가 남아 있으면 이어서 지을 수 있도록 미리보기를 유지
	ARootBuilding::Spawn(GetWorld(), SelectedData, PlacementTransform);
	URootQuestComponent::Report(this, ERootQuestGoal::Build, SelectedData);
	UpdatePreview();
}

void URootBuildComponent::Demolish()
{
	FHitResult Hit;
	URootInventoryComponent* Inventory = GetInventory();
	ARootBuilding* Building = TraceView(Hit) ? Cast<ARootBuilding>(Hit.GetActor()) : nullptr;
	if (!Inventory || !Building || !Building->GetData())
	{
		ARootPlayerController::ShowMessageTo(GetPawn(), LOCTEXT("NothingToDemolish", "철거할 건물을 바라보세요"));
		return;
	}

	TArray<FRootItemStack> Refunds = Building->GetData()->Cost;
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
}

bool URootBuildComponent::TraceView(FHitResult& OutHit) const
{
	FVector ViewLocation;
	FRotator ViewRotation;
	const AController* PlayerController = GetPawn()->GetController();
	if (!PlayerController)
	{
		return false;
	}
	PlayerController->GetPlayerViewPoint(ViewLocation, ViewRotation);

	const FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(RootBuild), false, GetOwner());
	return GetWorld()->LineTraceSingleByChannel(OutHit, ViewLocation,
		ViewLocation + ViewRotation.Vector() * BuildDistance, ECC_Camera, QueryParams);
}

void URootBuildComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	UpdatePreview();
}

void URootBuildComponent::UpdatePreview()
{
	if (!Preview || !SelectedData)
	{
		return;
	}

	FHitResult Hit;
	const bool bHit = TraceView(Hit);
	Preview->SetVisibility(bHit);
	if (!bHit)
	{
		bCanPlace = false;
		return;
	}

	// 90도나 270도로 돌리면 가로와 세로 칸 수가 바뀜
	const bool bSideways = RotationStep % 2 == 1;
	const int32 SizeX = bSideways ? SelectedData->SizeInTiles.Y : SelectedData->SizeInTiles.X;
	const int32 SizeY = bSideways ? SelectedData->SizeInTiles.X : SelectedData->SizeInTiles.Y;

	// 홀수 칸은 칸의 중심에, 짝수 칸은 칸의 경계에 중심을 맞춤
	const auto SnapToGrid = [](double Value, int32 TileCount)
	{
		const double Offset = TileCount % 2 == 0 ? ARootBuilding::GridSize * 0.5 : 0.0;
		return FMath::GridSnap(Value - Offset, static_cast<double>(ARootBuilding::GridSize)) + Offset;
	};

	const FVector Location(SnapToGrid(Hit.ImpactPoint.X, SizeX), SnapToGrid(Hit.ImpactPoint.Y, SizeY), Hit.ImpactPoint.Z);
	PlacementTransform = FTransform(FRotator(0.0f, 90.0f * RotationStep, 0.0f), Location);
	bCanPlace = Hit.ImpactNormal.Z >= RootMinFloorNormalZ && CanPlaceAt(PlacementTransform);

	const UStaticMeshComponent* SourceMesh = SelectedData->BuildingClass->GetDefaultObject<ARootBuilding>()->GetMesh();
	Preview->SetWorldTransform(SourceMesh->GetRelativeTransform() * PlacementTransform);
	PreviewMaterial->SetVectorParameterValue(TEXT("Color"), bCanPlace ? RootValidPreviewColor : RootInvalidPreviewColor);
}

bool URootBuildComponent::CanPlaceAt(const FTransform& Transform) const
{
	bool bHasZone = false;
	bool bInsideZone = false;
	for (const ARootBuildZone* Zone : TActorRange<ARootBuildZone>(GetWorld()))
	{
		bHasZone = true;
		bInsideZone |= Zone->ContainsPoint(Transform.GetLocation());
	}
	if (bHasZone && !bInsideZone)
	{
		return false;
	}

	FCollisionObjectQueryParams ObjectParams;
	ObjectParams.AddObjectTypesToQuery(ECC_WorldStatic);
	ObjectParams.AddObjectTypesToQuery(ECC_WorldDynamic);
	ObjectParams.AddObjectTypesToQuery(ECC_Pawn);

	const FVector HalfExtent(
		SelectedData->SizeInTiles.X * ARootBuilding::GridSize * 0.5f - RootBuildSideClearance,
		SelectedData->SizeInTiles.Y * ARootBuilding::GridSize * 0.5f - RootBuildSideClearance,
		RootBuildCheckHeight * 0.5f);
	const FVector Center = Transform.GetLocation() + FVector(0.0f, 0.0f, RootBuildFloorClearance + HalfExtent.Z);

	TArray<FOverlapResult> Overlaps;
	GetWorld()->OverlapMultiByObjectType(Overlaps, Center, Transform.GetRotation(), ObjectParams,
		FCollisionShape::MakeBox(HalfExtent));

	// 막지 않는 감지 영역과 떨어진 아이템 위에는 지을 수 있음
	for (const FOverlapResult& Overlap : Overlaps)
	{
		const UPrimitiveComponent* Component = Overlap.GetComponent();
		if (Component && Component->GetCollisionResponseToChannel(ECC_Pawn) == ECR_Block)
		{
			return false;
		}
	}

	return true;
}

FText URootBuildComponent::GetPromptText() const
{
	switch (Mode)
	{
	case EMode::Place:
		return LOCTEXT("PlacePrompt", "[좌클릭] 짓기  [R] 돌리기  [우클릭] 그만두기");
	case EMode::Demolish:
		return LOCTEXT("DemolishPrompt", "[좌클릭] 바라보는 건물 철거  [우클릭] 그만두기");
	case EMode::None:
		break;
	}

	return FText::GetEmpty();
}

#undef LOCTEXT_NAMESPACE
