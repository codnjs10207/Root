#include "Farming/RootFarmTile.h"

#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Core/RootGameState.h"
#include "Core/RootPlayerState.h"
#include "Engine/Engine.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Farming/RootCropData.h"
#include "GameFramework/Pawn.h"
#include "Inventory/RootInventoryComponent.h"
#include "Inventory/RootItemData.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "UObject/ConstructorHelpers.h"
#include "Weather/RootWeatherData.h"

#define LOCTEXT_NAMESPACE "RootFarmTile"

namespace
{
	const FName RootTileColorParameter(TEXT("Color"));

	URootInventoryComponent* GetInteractorInventory(const APawn* Interactor)
	{
		const ARootPlayerState* RootPlayerState = Interactor ? Interactor->GetPlayerState<ARootPlayerState>() : nullptr;
		return RootPlayerState ? RootPlayerState->GetInventory() : nullptr;
	}
}

ARootFarmTile::ARootFarmTile()
{
	PrimaryActorTick.bCanEverTick = false;

	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	SetRootComponent(SceneRoot);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMesh(TEXT("/Engine/BasicShapes/Cube.Cube"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> SphereMesh(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> ShapeMaterial(
		TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
	PlaceholderCropMesh = SphereMesh.Object;
	PlaceholderMaterial = ShapeMaterial.Object;

	// 100cm 큐브를 칸 사이에 틈이 보이는 5cm 두께의 판으로 사용
	Ground = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Ground"));
	Ground->SetupAttachment(SceneRoot);
	Ground->SetStaticMesh(CubeMesh.Object);
	Ground->SetMaterial(0, PlaceholderMaterial);
	Ground->SetRelativeScale3D(FVector(0.95f, 0.95f, 0.05f));
	Ground->SetRelativeLocation(FVector(0.0f, 0.0f, 2.5f));
	Ground->SetCollisionProfileName(TEXT("BlockAllDynamic"));

	CropMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("CropMesh"));
	CropMesh->SetupAttachment(SceneRoot);
	CropMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
}

void ARootFarmTile::BeginPlay()
{
	Super::BeginPlay();

	GroundMaterial = Ground->CreateDynamicMaterialInstance(0);
	SetWatered(false);

	if (ARootGameState* RootGameState = GetWorld()->GetGameState<ARootGameState>())
	{
		RootGameState->OnDayChanged.AddDynamic(this, &ARootFarmTile::HandleDayChanged);
		RootGameState->OnWeatherChanged.AddDynamic(this, &ARootFarmTile::HandleWeatherChanged);
	}
}

ARootFarmTile::ETileAction ARootFarmTile::GetAvailableAction(const APawn* Interactor) const
{
	if (!Crop)
	{
		const URootInventoryComponent* Inventory = GetInteractorInventory(Interactor);
		return Inventory && Inventory->GetSelectedSeed() ? ETileAction::Plant : ETileAction::None;
	}

	if (IsMature())
	{
		return ETileAction::Harvest;
	}

	return bWatered ? ETileAction::None : ETileAction::Water;
}

bool ARootFarmTile::IsMature() const
{
	return Crop && GrownDays >= Crop->GrowthDays;
}

const FRootWeatherCropEffect* ARootFarmTile::GetWeatherEffect() const
{
	const ARootGameState* RootGameState = GetWorld()->GetGameState<ARootGameState>();
	const URootWeatherData* Weather = RootGameState ? RootGameState->GetCurrentWeather() : nullptr;
	return Weather ? Weather->FindCropEffect(Crop) : nullptr;
}

bool ARootFarmTile::IsGrowthStopped() const
{
	const FRootWeatherCropEffect* Effect = GetWeatherEffect();
	return Effect && Effect->bStopsGrowth;
}

bool ARootFarmTile::CanInteract(const APawn* Interactor) const
{
	return GetAvailableAction(Interactor) != ETileAction::None;
}

void ARootFarmTile::Interact(APawn* Interactor)
{
	switch (GetAvailableAction(Interactor))
	{
	case ETileAction::Plant:
		Plant(Interactor);
		break;
	case ETileAction::Water:
		SetWatered(true);
		break;
	case ETileAction::Harvest:
		Harvest(Interactor);
		break;
	case ETileAction::None:
		break;
	}
}

FText ARootFarmTile::GetInteractionText(const APawn* Interactor) const
{
	switch (GetAvailableAction(Interactor))
	{
	case ETileAction::Plant:
		return FText::Format(LOCTEXT("Plant", "{0} 심기"),
			GetInteractorInventory(Interactor)->GetSelectedSeed()->DisplayName);
	case ETileAction::Water:
		return FText::Format(IsGrowthStopped()
			? LOCTEXT("WaterStopped", "{0}에 윤활유 주기 (날씨 때문에 오늘은 자라지 않음)")
			: LOCTEXT("Water", "{0}에 윤활유 주기"), Crop->DisplayName);
	case ETileAction::Harvest:
		return FText::Format(LOCTEXT("Harvest", "{0} 수확"), Crop->DisplayName);
	case ETileAction::None:
		break;
	}

	return FText::GetEmpty();
}

void ARootFarmTile::Plant(APawn* Interactor)
{
	URootInventoryComponent* Inventory = GetInteractorInventory(Interactor);
	const URootItemData* Seed = Inventory->GetSelectedSeed();
	URootCropData* NewCrop = Seed->CropToPlant;
	if (!Inventory->RemoveItem(Seed, 1))
	{
		return;
	}

	Crop = NewCrop;
	GrownDays = 0;
	UpdateCropVisual();
}

void ARootFarmTile::Harvest(APawn* Interactor)
{
	URootInventoryComponent* Inventory = GetInteractorInventory(Interactor);
	if (!Inventory || !Crop->HarvestItem)
	{
		return;
	}

	const FRootWeatherCropEffect* Effect = GetWeatherEffect();
	const int32 HarvestCount = Crop->HarvestCount + (Effect ? Effect->BonusHarvest : 0);

	// 다 들어가지 않으면 수확하지 않고 작물을 남겨 둠
	const bool bHasSpace = Inventory->HasSpaceFor(Crop->HarvestItem, HarvestCount);

	// 인벤토리 UI를 만들기 전까지 쓰는 화면 표시
	if (GEngine)
	{
		const FString Message = bHasSpace
			? FString::Printf(TEXT("+%d %s"), HarvestCount, *Crop->HarvestItem->GetName())
			: FString(TEXT("Inventory full"));
		GEngine->AddOnScreenDebugMessage(INDEX_NONE, 3.0f, FColor::Green, Message);
	}

	if (!bHasSpace)
	{
		return;
	}

	Inventory->AddItem(Crop->HarvestItem, HarvestCount);
	Crop = nullptr;
	GrownDays = 0;
	UpdateCropVisual();
}

void ARootFarmTile::SetWatered(bool bNewWatered)
{
	bWatered = bNewWatered;

	if (GroundMaterial)
	{
		GroundMaterial->SetVectorParameterValue(RootTileColorParameter, bWatered ? WateredColor : DryColor);
	}
}

void ARootFarmTile::HandleDayChanged(int32 NewDay)
{
	if (Crop && bWatered && !IsMature() && !IsGrowthStopped())
	{
		++GrownDays;
		UpdateCropVisual();
	}

	SetWatered(false);
}

void ARootFarmTile::HandleWeatherChanged(URootWeatherData* NewWeather)
{
	if (NewWeather && NewWeather->bWatersCrops)
	{
		SetWatered(true);
	}
}

void ARootFarmTile::UpdateCropVisual()
{
	if (!Crop)
	{
		CropMesh->SetStaticMesh(nullptr);
		return;
	}

	const float Growth = FMath::Clamp(static_cast<float>(GrownDays) / FMath::Max(Crop->GrowthDays, 1), 0.0f, 1.0f);
	CropMesh->EmptyOverrideMaterials();

	if (Crop->StageMeshes.Num() > 0)
	{
		// 마지막 메시는 다 자랐을 때만 나오도록 내림
		const int32 StageIndex = FMath::FloorToInt32(Growth * (Crop->StageMeshes.Num() - 1));
		CropMesh->SetStaticMesh(Crop->StageMeshes[StageIndex]);
		CropMesh->SetRelativeScale3D(FVector::OneVector);
		CropMesh->SetRelativeLocation(FVector(0.0f, 0.0f, 5.0f));
		return;
	}

	// 지름 100cm 구체를 성장에 따라 15cm에서 60cm로 키움
	const float Scale = FMath::Lerp(0.15f, 0.6f, Growth);
	CropMesh->SetStaticMesh(PlaceholderCropMesh);
	CropMesh->SetRelativeScale3D(FVector(Scale));
	CropMesh->SetRelativeLocation(FVector(0.0f, 0.0f, 5.0f + Scale * 50.0f));

	if (UMaterialInstanceDynamic* CropMaterial = CropMesh->CreateDynamicMaterialInstance(0, PlaceholderMaterial))
	{
		CropMaterial->SetVectorParameterValue(RootTileColorParameter, Crop->PlaceholderColor);
	}
}

#undef LOCTEXT_NAMESPACE
