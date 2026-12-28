#include "Farming/RootFarmTile.h"

#include "Achievement/RootAchievements.h"
#include "Audio/RootAudioSubsystem.h"
#include "Building/RootBuilding.h"
#include "CollisionQueryParams.h"
#include "CollisionShape.h"
#include "Components/PrimitiveComponent.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Core/RootGameState.h"
#include "Core/RootPlayerState.h"
#include "Effect/RootEffect.h"
#include "Engine/OverlapResult.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Farming/RootCropData.h"
#include "Farming/RootFarmToolComponent.h"
#include "GameFramework/Pawn.h"
#include "Inventory/RootInventoryComponent.h"
#include "Inventory/RootItemData.h"
#include "Inventory/RootItemFly.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Player/RootCharacter.h"
#include "Player/RootPlayerController.h"
#include "Player/RootWorkMotionComponent.h"
#include "Quest/RootQuestComponent.h"
#include "Skill/RootSkillComponent.h"
#include "UObject/ConstructorHelpers.h"
#include "Weather/RootWeatherData.h"

#define LOCTEXT_NAMESPACE "RootFarmTile"

namespace
{
	const FName RootTileColorParameter(TEXT("Color"));

	// 타일 판의 윗면
	const FVector RootTileTop(0.0, 0.0, 8.0);

	// 다 자란 작물의 열매쯤 되는 높이
	const FVector RootCropHeight(0.0, 0.0, 40.0);

	// 윤활유를 준 타일은 1, 아니면 0. 타일 머티리얼이 회로에 불을 켜는 데 사용
	const FName RootTileWateredParameter(TEXT("Watered"));

	// 회로의 불이 번진 정도와, 작물 머티리얼에서 흙이 젖은 정도와 흙의 윗면 높이(월드 Z)
	const FName RootTileWaterFrontParameter(TEXT("WaterFront"));
	const FName RootCropWetParameter(TEXT("Wet"));
	const FName RootCropWetHeightParameter(TEXT("WetHeight"));
	constexpr float RootWaterSpreadTime = 0.6f;
	constexpr double RootSoilHeight = 12.0;

	// 타일 위에 놓인 건물을 찾는 높이
	constexpr double RootCoverMinHeight = 15.0;
	constexpr double RootCoverMaxHeight = 75.0;

	URootInventoryComponent* GetInteractorInventory(const APawn* Interactor)
	{
		const ARootPlayerState* RootPlayerState = Interactor ? Interactor->GetPlayerState<ARootPlayerState>() : nullptr;
		return RootPlayerState ? RootPlayerState->GetInventory() : nullptr;
	}
}

ARootFarmTile::ARootFarmTile()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false;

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

	// 같은 무늬가 반복되어 보이지 않도록 바닥만 90도 단위로 돌림
	Ground->SetRelativeRotation(FRotator(0.0f, 90.0f * FMath::RandRange(0, 3), 0.0f));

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
		return Inventory && Inventory->GetSelectedSeed() && !IsCovered() ? ETileAction::Plant : ETileAction::None;
	}

	if (IsMature())
	{
		return ETileAction::Harvest;
	}

	const URootItemData* ProtectionItem = GetProtectionItem();
	const URootInventoryComponent* Inventory = GetInteractorInventory(Interactor);
	if (ProtectionItem && Inventory && Inventory->GetItemCount(ProtectionItem) > 0)
	{
		return ETileAction::Protect;
	}

	return bWatered ? ETileAction::None : ETileAction::Water;
}

bool ARootFarmTile::IsCovered() const
{
	FCollisionObjectQueryParams ObjectParams;
	ObjectParams.AddObjectTypesToQuery(ECC_WorldStatic);
	ObjectParams.AddObjectTypesToQuery(ECC_WorldDynamic);
	const FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(RootFarmTileCover), false, this);
	const FVector Center = GetActorLocation() + FVector(0.0, 0.0, (RootCoverMinHeight + RootCoverMaxHeight) * 0.5);
	const FVector HalfExtent(CropRadius, CropRadius, (RootCoverMaxHeight - RootCoverMinHeight) * 0.5);

	TArray<FOverlapResult> Overlaps;
	GetWorld()->OverlapMultiByObjectType(Overlaps, Center, GetActorQuat(), ObjectParams, FCollisionShape::MakeBox(HalfExtent), QueryParams);
	return Overlaps.ContainsByPredicate([this](const FOverlapResult& Overlap)
	{
		const UPrimitiveComponent* Component = Overlap.GetComponent();
		const ARootBuilding* Building = Cast<ARootBuilding>(Overlap.GetActor());
		return Building && Building != GetOwner() && !Building->LeavesRoomForCrop(GetActorLocation() - Building->GetActorLocation())
			&& Component && Component->GetCollisionResponseToChannel(ECC_Pawn) == ECR_Block;
	});
}

bool ARootFarmTile::IsMature() const
{
	return Crop && GrownDays >= Crop->GrowthDays;
}

URootItemData* ARootFarmTile::GetMutantItem() const
{
	return Crop && bMutant ? Crop->RareHarvestItem.Get() : nullptr;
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
	return Effect && Effect->bStopsGrowth && !bProtected;
}

const URootItemData* ARootFarmTile::GetProtectionItem() const
{
	const FRootWeatherCropEffect* Effect = GetWeatherEffect();
	const bool bNeedsProtection = Effect && !bProtected && (Effect->bStopsGrowth || (Effect->RustChance > 0.0f && !bRusted));
	return bNeedsProtection ? Effect->ProtectionItem.Get() : nullptr;
}

bool ARootFarmTile::CanInteract(const APawn* Interactor) const
{
	return GetAvailableAction(Interactor) != ETileAction::None;
}

void ARootFarmTile::Interact(APawn* Interactor)
{
	const ETileAction Action = GetAvailableAction(Interactor);
	ERootWorkMotion Motion = ERootWorkMotion::Plant;
	if (Action == ETileAction::Water)
	{
		Motion = ERootWorkMotion::Water;
	}
	else if (Action == ETileAction::Harvest)
	{
		Motion = ERootWorkMotion::Harvest;
	}

	URootWorkMotionComponent::Perform(Interactor, Motion, GetActorLocation(),
		[WeakThis = TWeakObjectPtr<ARootFarmTile>(this), Worker = TWeakObjectPtr<APawn>(Interactor), Action]()
		{
			// 손이 닿기까지 사이에 펫이나 날씨가 먼저 했을 수 있음
			if (WeakThis.IsValid() && Worker.IsValid() && WeakThis->GetAvailableAction(Worker.Get()) == Action)
			{
				WeakThis->Work(Action, Worker.Get());
			}
		});
}

void ARootFarmTile::Work(ETileAction Action, APawn* Interactor)
{
	const ARootCharacter* RootCharacter = Cast<ARootCharacter>(Interactor);
	const int32 WorkRange = RootCharacter ? RootCharacter->GetFarmTool()->GetWorkRange() : 0;
	if (WorkRange > 0)
	{
		PerformActionAround(Action, Interactor, WorkRange);
	}
	else
	{
		PerformAction(Action, Interactor);
	}
}

void ARootFarmTile::PerformAction(ETileAction Action, APawn* Interactor)
{
	switch (Action)
	{
	case ETileAction::Plant:
		Plant(Interactor);
		break;
	case ETileAction::Water:
		SetWatered(true, true);
		URootAudioSubsystem::PlayAt(this, ERootSound::Water, GetActorLocation(), 0.7f, 0.06f);
		ARootEffect::Spawn(this, ERootEffect::Water, GetActorLocation() + RootTileTop);
		URootQuestComponent::Report(this, ERootQuestGoal::Water, Crop);
		break;
	case ETileAction::Protect:
		Protect(Interactor);
		break;
	case ETileAction::Harvest:
		Harvest(Interactor);
		break;
	case ETileAction::None:
		break;
	}
}

void ARootFarmTile::PerformActionAround(ETileAction Action, APawn* Interactor, int32 WorkRange)
{
	// 심던 씨앗이 떨어졌을 때 다른 씨앗을 대신 심지 않기 위해 기억
	const URootInventoryComponent* Inventory = GetInteractorInventory(Interactor);
	const URootItemData* Seed = Inventory ? Inventory->GetSelectedSeed() : nullptr;
	const double MaxOffset = WorkRange * TileSize + TileSize * 0.5;

	int32 HarvestedCount = 0;
	for (ARootFarmTile* Tile : TActorRange<ARootFarmTile>(GetWorld()))
	{
		// 농장이 돌아가 있어도 맞도록 이 타일을 기준으로 거리를 잼
		const FVector Offset = GetActorTransform().InverseTransformPosition(Tile->GetActorLocation());
		if (FMath::Abs(Offset.X) > MaxOffset || FMath::Abs(Offset.Y) > MaxOffset
			|| Tile->GetAvailableAction(Interactor) != Action)
		{
			continue;
		}
		if (Action == ETileAction::Plant && Inventory->GetSelectedSeed() != Seed)
		{
			break;
		}

		Tile->PerformAction(Action, Interactor);
		if (Action == ETileAction::Harvest && !Tile->IsMature())
		{
			++HarvestedCount;
		}
	}

	if (HarvestedCount > 1)
	{
		ARootPlayerController::ShowMessageTo(Interactor,
			FText::Format(LOCTEXT("HarvestedTiles", "{0}칸을 한꺼번에 수확했습니다"), FText::AsNumber(HarvestedCount)));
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
	case ETileAction::Protect:
		return FText::Format(LOCTEXT("Protect", "{0}에 {1} 사용"),
			Crop->DisplayName, GetProtectionItem()->DisplayName);
	case ETileAction::Harvest:
		if (bMutant)
		{
			return FText::Format(LOCTEXT("HarvestMutant", "희귀 변이 {0} 수확"), Crop->DisplayName);
		}
		return FText::Format(bRusted ? LOCTEXT("HarvestRusted", "녹슨 {0} 수확") : LOCTEXT("Harvest", "{0} 수확"), Crop->DisplayName);
	case ETileAction::None:
		break;
	}

	return FText::GetEmpty();
}

FRootFarmTileState ARootFarmTile::GetState() const
{
	FRootFarmTileState State;
	State.Crop = Crop;
	State.GrownDays = GrownDays;
	State.HarvestedTimes = HarvestedTimes;
	State.bWatered = bWatered;
	State.bProtected = bProtected;
	State.bRusted = bRusted;
	State.bMutant = bMutant;
	return State;
}

void ARootFarmTile::RestoreState(const FRootFarmTileState& State)
{
	Crop = State.Crop;
	GrownDays = Crop ? State.GrownDays : 0;
	HarvestedTimes = Crop ? State.HarvestedTimes : 0;
	bProtected = State.bProtected;
	bRusted = State.bRusted;
	bMutant = State.bMutant;
	SetWatered(State.bWatered);
	UpdateCropVisual();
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
	HarvestedTimes = 0;
	bRusted = false;
	bMutant = false;
	UpdateCropVisual();
	URootAudioSubsystem::PlayAt(this, ERootSound::Plant, GetActorLocation(), 0.8f, 0.06f);
	ARootEffect::Spawn(this, ERootEffect::Plant, GetActorLocation() + RootTileTop);
	URootQuestComponent::Report(this, ERootQuestGoal::Plant, Crop);
}

FRootItemStack ARootFarmTile::GetHarvest() const
{
	FRootItemStack HarvestStack;
	if (IsMature())
	{
		const FRootWeatherCropEffect* Effect = GetWeatherEffect();
		HarvestStack.Item = Crop->HarvestItem;
		HarvestStack.Count = Crop->HarvestCount + (Effect ? Effect->BonusHarvest : 0);
		if (bRusted)
		{
			HarvestStack.Count = FMath::Max(HarvestStack.Count / 2, 1);
		}
	}

	return HarvestStack;
}

FRootItemStack ARootFarmTile::TakeHarvest()
{
	const FRootItemStack HarvestStack = GetHarvest();
	if (!HarvestStack.IsEmpty())
	{
		++HarvestedTimes;
		if (HarvestedTimes < Crop->HarvestTimes)
		{
			GrownDays = FMath::Max(Crop->GrowthDays - Crop->RegrowDays, 0);
		}
		else
		{
			Crop = nullptr;
			GrownDays = 0;
			HarvestedTimes = 0;
		}
		bRusted = false;
		bMutant = false;
		UpdateCropVisual();
	}

	return HarvestStack;
}

void ARootFarmTile::Harvest(APawn* Interactor)
{
	const ARootPlayerState* RootPlayerState = Interactor ? Interactor->GetPlayerState<ARootPlayerState>() : nullptr;
	FRootItemStack HarvestStack = GetHarvest();
	if (!RootPlayerState || HarvestStack.IsEmpty())
	{
		return;
	}

	// 소수점 아래는 그만큼의 확률로 하나 더 얻음
	URootSkillComponent* Skills = RootPlayerState->GetSkills();
	const float ExtraCount = HarvestStack.Count * Skills->GetBonus(ERootSkill::HarvestYield);
	HarvestStack.Count += FMath::FloorToInt32(ExtraCount + FMath::FRand());

	// 다 들어가지 않으면 수확하지 않고 작물을 남겨 둠
	URootInventoryComponent* Inventory = RootPlayerState->GetInventory();
	const URootItemData* MutantItem = GetMutantItem();
	if (!Inventory->HasSpaceFor(HarvestStack.Item, HarvestStack.Count) || (MutantItem && !Inventory->HasSpaceFor(MutantItem, 1)))
	{
		ARootPlayerController::ShowMessageTo(Interactor, LOCTEXT("InventoryFull", "가방이 가득 찼습니다"));
		return;
	}

	Inventory->AddItem(HarvestStack.Item, HarvestStack.Count);
	FText Message = FText::Format(LOCTEXT("Harvested", "+{0} {1}"), FText::AsNumber(HarvestStack.Count), HarvestStack.Item->DisplayName);

	// 변이의 모습이 있는 작물은 자랄 때 이미 정해졌으므로, 여기서는 스킬이 늘려 주는 확률만 봄
	const float RareChance = (Crop->MutantMesh ? 0.0f : Crop->RareHarvestChance) + Skills->GetBonus(ERootSkill::RareChance);
	if (Crop->RareHarvestItem && (MutantItem || FMath::FRand() < RareChance) && Inventory->AddItem(Crop->RareHarvestItem, 1) > 0)
	{
		Message = FText::Format(LOCTEXT("RareHarvested", "{0}, 희귀한 {1} 발견!"), Message, Crop->RareHarvestItem->DisplayName);
	}
	ARootPlayerController::ShowMessageTo(Interactor, Message);

	ARootItemFly::Launch(*Interactor, HarvestStack.Item, HarvestStack.Count, GetActorLocation() + RootCropHeight);
	URootAudioSubsystem::PlayAt(this, ERootSound::Harvest, GetActorLocation(), 0.8f, 0.04f);
	ARootEffect::Spawn(this, ERootEffect::Harvest, GetActorLocation() + RootTileTop);
	URootQuestComponent::FindSecret(this, Crop->Secret);
	if (bRusted)
	{
		URootAchievements::Report(*this, RootDeed::RustyHarvest);
	}
	if (MutantItem)
	{
		URootAchievements::Report(*this, RootDeed::MutantHarvest);
	}
	const URootWeatherData* Weather = GetWorld()->GetGameState<ARootGameState>()->GetCurrentWeather();
	URootAchievements::Report(*this, RootDeed::Harvest, HarvestStack.Count, Weather ? Weather->GetFName() : FName(TEXT("Clear")));

	const int32 Experience = Crop->HarvestExperience;
	TakeHarvest();
	Skills->AddExperience(Experience);
	URootQuestComponent::Report(this, ERootQuestGoal::Harvest, HarvestStack.Item, HarvestStack.Count);
}

bool ARootFarmTile::NeedsWater() const
{
	return Crop && !IsMature() && !bWatered;
}

void ARootFarmTile::WaterIfNeeded(float SpreadDelay)
{
	if (NeedsWater())
	{
		SetWatered(true, true);
		WaterSpread = -SpreadDelay / RootWaterSpreadTime;
	}
}

void ARootFarmTile::ProtectToday()
{
	bProtected = true;
}

void ARootFarmTile::Protect(APawn* Interactor)
{
	bProtected = GetInteractorInventory(Interactor)->RemoveItem(GetProtectionItem(), 1);
	if (bProtected)
	{
		URootAudioSubsystem::PlayAt(this, ERootSound::Plant, GetActorLocation(), 0.6f, 0.06f);
		ARootEffect::Spawn(this, ERootEffect::Plant, GetActorLocation() + RootTileTop);
	}
}

void ARootFarmTile::SetWatered(bool bNewWatered, bool bSpread)
{
	bWatered = bNewWatered;
	WaterSpread = bWatered && !bSpread ? 1.0f : 0.0f;
	SetActorTickEnabled(bWatered && bSpread);

	if (GroundMaterial)
	{
		GroundMaterial->SetVectorParameterValue(RootTileColorParameter, bWatered ? WateredColor : DryColor);
	}
	ApplyWaterSpread();
}

void ARootFarmTile::ApplyWaterSpread()
{
	if (GroundMaterial)
	{
		// Watered가 흙을 어둡게 하므로, 물이 닿기 전에 색이 먼저 바뀌지 않게 함께 번짐
		GroundMaterial->SetScalarParameterValue(RootTileWateredParameter, FMath::Max(WaterSpread, 0.0f));
		GroundMaterial->SetScalarParameterValue(RootTileWaterFrontParameter, FMath::Max(WaterSpread, 0.0f));
	}
	if (CropMesh->GetStaticMesh())
	{
		CropMesh->SetScalarParameterValueOnMaterials(RootCropWetHeightParameter, static_cast<float>(GetActorLocation().Z + RootSoilHeight));
		CropMesh->SetScalarParameterValueOnMaterials(RootCropWetParameter, FMath::Max(WaterSpread, 0.0f));
	}
}

void ARootFarmTile::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	WaterSpread = FMath::Min(WaterSpread + DeltaSeconds / RootWaterSpreadTime, 1.0f);
	ApplyWaterSpread();
	if (WaterSpread >= 1.0f)
	{
		SetActorTickEnabled(false);
	}
}

void ARootFarmTile::HandleDayChanged(int32 NewDay)
{
	// 다 자란 작물은 막을 방법이 없으므로 자라는 동안에만 녹슮
	const FRootWeatherCropEffect* Effect = GetWeatherEffect();
	if (Crop && Effect && !IsMature() && !bProtected && FMath::FRand() < Effect->RustChance)
	{
		bRusted = true;
		UpdateCropVisual();
	}

	const ARootGameState* RootGameState = GetWorld()->GetGameState<ARootGameState>();
	const URootWeatherData* Weather = RootGameState ? RootGameState->GetCurrentWeather() : nullptr;
	const int32 Growth = (bWatered && !IsGrowthStopped() ? 1 : 0) + (Weather && Weather->bHastensGrowth ? 1 : 0);
	if (Crop && Growth > 0 && !IsMature())
	{
		GrownDays += Growth;
		bMutant = IsMature() && Crop->MutantMesh && FMath::FRand() < Crop->RareHarvestChance;
		UpdateCropVisual();
	}

	bProtected = false;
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
		CropMesh->SetStaticMesh(bMutant && Crop->MutantMesh ? Crop->MutantMesh : Crop->StageMeshes[StageIndex]);
		CropMesh->SetRelativeScale3D(FVector::OneVector);
		CropMesh->SetRelativeLocation(FVector(0.0f, 0.0f, 5.0f));

		if (bRusted)
		{
			if (UMaterialInstanceDynamic* CropMaterial = CropMesh->CreateDynamicMaterialInstance(0))
			{
				CropMaterial->SetVectorParameterValue(RootTileColorParameter, RustTint);
			}
		}

		// 메시와 머티리얼이 바뀌었으므로 흙의 젖은 정도를 다시 맞춤
		ApplyWaterSpread();
		return;
	}

	// 지름 100cm 구체를 성장에 따라 15cm에서 60cm로 키움
	const float Scale = FMath::Lerp(0.15f, 0.6f, Growth);
	CropMesh->SetStaticMesh(PlaceholderCropMesh);
	CropMesh->SetRelativeScale3D(FVector(Scale));
	CropMesh->SetRelativeLocation(FVector(0.0f, 0.0f, 5.0f + Scale * 50.0f));

	if (UMaterialInstanceDynamic* CropMaterial = CropMesh->CreateDynamicMaterialInstance(0, PlaceholderMaterial))
	{
		CropMaterial->SetVectorParameterValue(RootTileColorParameter, bRusted ? RustColor : Crop->PlaceholderColor);
	}
}

#undef LOCTEXT_NAMESPACE
