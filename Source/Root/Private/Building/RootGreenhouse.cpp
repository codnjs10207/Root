#include "Building/RootGreenhouse.h"

#include "Building/RootBuildableData.h"
#include "CollisionQueryParams.h"
#include "CollisionShape.h"
#include "Components/PointLightComponent.h"
#include "Components/PrimitiveComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Core/RootGameState.h"
#include "Core/RootPlayerState.h"
#include "Engine/OverlapResult.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Farming/RootFarmTile.h"
#include "GameFramework/Pawn.h"
#include "Inventory/RootInventoryComponent.h"
#include "Materials/MaterialInterface.h"
#include "Player/RootPlayerController.h"
#include "UI/RootMenuWidget.h"
#include "UObject/ConstructorHelpers.h"

#define LOCTEXT_NAMESPACE "RootGreenhouse"

namespace
{
	constexpr int32 RootGreenhouseStageCount = 3;
	constexpr int32 RootGreenhouseMaxLamps = 4;
	constexpr double RootGreenhouseLampHeight = 210.0;

	// 밭은 문 쪽에 드나들 자리를 남기고 조금 안쪽에 놓임
	constexpr double RootGreenhouseFarmOffset = -30.0;
	constexpr double RootGreenhouseTileSpacing = ARootFarmTile::TileSize + 5.0;

	// 바깥 문 앞에서 안내가 뜨는 범위
	constexpr double RootGreenhouseDoorReach = 220.0;
	constexpr double RootGreenhouseDoorHalfWidth = 170.0;

	constexpr double RootGreenhouseCheckHeight = 100.0;
	constexpr double RootGreenhouseClearance = 10.0;
}

ARootGreenhouse::ARootGreenhouse()
{
	SetBuildingArt(TEXT("SM_Greenhouse1"), TEXT("M_Home3"));

	static ConstructorHelpers::FClassFinder<ARootFarmTile> TileFinder(TEXT("/Game/Root/Blueprints/Farming/BP_FarmTile"));
	TileClass = TileFinder.Class;

	static ConstructorHelpers::FObjectFinder<UMaterialInterface> GlassMaterial(TEXT("/Game/Root/Art/Props/M_GreenhouseGlass.M_GreenhouseGlass"));
	Glass = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Glass"));
	Glass->SetupAttachment(Mesh);
	Glass->SetMaterial(0, GlassMaterial.Object);
	Glass->SetCollisionProfileName(TEXT("BlockAllDynamic"));
	Glass->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
	Glass->SetCastShadow(false);

	const FIntPoint Sizes[] = { FIntPoint(5, 5), FIntPoint(7, 6), FIntPoint(9, 7) };
	const FIntPoint FarmSizes[] = { FIntPoint(3, 3), FIntPoint(5, 4), FIntPoint(7, 5) };
	Stages.SetNum(RootGreenhouseStageCount);
	for (int32 Index = 0; Index < RootGreenhouseStageCount; ++Index)
	{
		const FString Path = FString::Printf(TEXT("/Game/Root/Art/Props/SM_Greenhouse%d"), Index + 1);
		Stages[Index].SizeInTiles = Sizes[Index];
		Stages[Index].FarmTiles = FarmSizes[Index];
		Stages[Index].FrameMesh = ConstructorHelpers::FObjectFinder<UStaticMesh>(*Path).Object;
		Stages[Index].GlassMesh = ConstructorHelpers::FObjectFinder<UStaticMesh>(*(Path + TEXT("Glass"))).Object;
	}

	for (int32 Index = 0; Index < RootGreenhouseMaxLamps; ++Index)
	{
		UPointLightComponent* Lamp = CreateDefaultSubobject<UPointLightComponent>(*FString::Printf(TEXT("Lamp%d"), Index));
		Lamp->SetupAttachment(Mesh);
		Lamp->SetLightColor(FLinearColor(1.0f, 0.68f, 0.36f));
		Lamp->SetIntensity(5500.0f);
		Lamp->SetAttenuationRadius(650.0f);
		Lamp->SetSourceRadius(9.0f);
		Lamp->SetCastShadows(false);
		Lamp->SetVisibility(false);
		Lamps.Add(Lamp);
	}
}

void ARootGreenhouse::BeginPlay()
{
	Super::BeginPlay();

	ApplyStage();
	if (ARootGameState* RootGameState = GetWorld()->GetGameState<ARootGameState>())
	{
		RootGameState->OnWeatherChanged.AddDynamic(this, &ARootGreenhouse::HandleWeatherChanged);
		RootGameState->OnNightChanged.AddDynamic(this, &ARootGreenhouse::HandleNightChanged);
		HandleNightChanged(RootGameState->IsNight());
	}
}

void ARootGreenhouse::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	// 철거하면 안의 밭도 함께 사라짐
	if (EndPlayReason == EEndPlayReason::Destroyed)
	{
		for (ARootFarmTile* Tile : Tiles)
		{
			if (Tile)
			{
				Tile->Destroy();
			}
		}
	}

	Super::EndPlay(EndPlayReason);
}

void ARootGreenhouse::ApplyStage()
{
	const FRootGreenhouseStage& Current = Stages[Stage];
	Mesh->SetStaticMesh(Current.FrameMesh);
	Glass->SetStaticMesh(Current.GlassMesh);
	ApplyLamps();

	const TArray<FRootFarmTileState> OldStates = GetTileStates();
	const FIntPoint OldTiles = BuiltTiles;
	for (ARootFarmTile* Tile : Tiles)
	{
		if (Tile)
		{
			Tile->Destroy();
		}
	}
	Tiles.Reset();

	FActorSpawnParameters SpawnParameters;
	SpawnParameters.Owner = this;
	SpawnParameters.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	BuiltTiles = Current.FarmTiles;
	for (int32 Row = 0; Row < BuiltTiles.X; ++Row)
	{
		for (int32 Column = 0; Column < BuiltTiles.Y; ++Column)
		{
			const FVector Offset(
				RootGreenhouseFarmOffset + (Row - (BuiltTiles.X - 1) * 0.5) * RootGreenhouseTileSpacing,
				(Column - (BuiltTiles.Y - 1) * 0.5) * RootGreenhouseTileSpacing, 0.0);
			ARootFarmTile* Tile = GetWorld()->SpawnActor<ARootFarmTile>(
				TileClass, FTransform(Offset) * GetActorTransform(), SpawnParameters);
			Tiles.Add(Tile);
			if (Tile && Row < OldTiles.X && Column < OldTiles.Y)
			{
				Tile->RestoreState(OldStates[Row * OldTiles.Y + Column]);
			}
		}
	}
	ProtectCrops();
}

void ARootGreenhouse::ApplyLamps()
{
	// 등은 앞뒤 1m마다 있는 기둥 사이에 하나 걸러 하나씩 매달려 있음
	const int32 Length = Stages[Stage].SizeInTiles.X;
	for (int32 Index = 0; Index < Lamps.Num(); ++Index)
	{
		const int32 Rib = Index * 2 + 1;
		Lamps[Index]->SetVisibility(bNight && Rib < Length);
		Lamps[Index]->SetRelativeLocation(FVector((Rib - Length * 0.5) * GridSize, 0.0, RootGreenhouseLampHeight));
	}
}

void ARootGreenhouse::ProtectCrops()
{
	for (ARootFarmTile* Tile : Tiles)
	{
		if (Tile)
		{
			Tile->ProtectToday();
		}
	}
}

void ARootGreenhouse::HandleWeatherChanged(URootWeatherData* NewWeather)
{
	// 타일의 보호는 날짜가 바뀔 때 풀리므로 매일 아침 다시 걸어 줌
	ProtectCrops();
}

void ARootGreenhouse::HandleNightChanged(bool bNewNight)
{
	bNight = bNewNight;
	ApplyLamps();
}

void ARootGreenhouse::RestoreSavedStage(int32 SavedStage)
{
	Stage = FMath::Clamp(SavedStage, 0, Stages.Num() - 1);
	ApplyStage();
}

TArray<FRootFarmTileState> ARootGreenhouse::GetTileStates() const
{
	TArray<FRootFarmTileState> States;
	for (const ARootFarmTile* Tile : Tiles)
	{
		States.Add(Tile ? Tile->GetState() : FRootFarmTileState());
	}
	return States;
}

void ARootGreenhouse::RestoreTileStates(const TArray<FRootFarmTileState>& States)
{
	if (States.Num() != Tiles.Num())
	{
		return;
	}

	for (int32 Index = 0; Index < Tiles.Num(); ++Index)
	{
		if (Tiles[Index])
		{
			Tiles[Index]->RestoreState(States[Index]);
		}
	}
}

TArray<FRootItemStack> ARootGreenhouse::GetRefund() const
{
	TArray<FRootItemStack> Refund = Super::GetRefund();
	for (int32 Index = 1; Index <= Stage; ++Index)
	{
		Refund.Append(Stages[Index].Cost);
	}
	return Refund;
}

bool ARootGreenhouse::CanInteract(const APawn* Interactor) const
{
	if (!Interactor || !Stages.IsValidIndex(Stage + 1))
	{
		return false;
	}

	const FVector Location = GetActorTransform().InverseTransformPosition(Interactor->GetActorLocation());
	const double DistanceFromDoor = Location.X - Stages[Stage].SizeInTiles.X * GridSize * 0.5;
	return DistanceFromDoor > 0.0 && DistanceFromDoor <= RootGreenhouseDoorReach && FMath::Abs(Location.Y) <= RootGreenhouseDoorHalfWidth;
}

void ARootGreenhouse::Interact(APawn* Interactor)
{
	ARootPlayerController* PlayerController =
		Interactor ? Cast<ARootPlayerController>(Interactor->GetController()) : nullptr;
	ARootPlayerState* User = Interactor ? Interactor->GetPlayerState<ARootPlayerState>() : nullptr;
	if (!PlayerController || !User)
	{
		return;
	}

	PlayerController->OpenMenu(LOCTEXT("Title", "온실"),
		[WeakThis = TWeakObjectPtr<ARootGreenhouse>(this), WeakUser = TWeakObjectPtr<ARootPlayerState>(User)](URootMenuWidget& Menu)
		{
			if (WeakThis.IsValid() && WeakUser.IsValid())
			{
				WeakThis->BuildMenu(Menu, *WeakUser);
			}
		});
}

FText ARootGreenhouse::GetInteractionText(const APawn* Interactor) const
{
	return LOCTEXT("Widen", "온실 넓히기");
}

void ARootGreenhouse::BuildMenu(URootMenuWidget& Menu, const ARootPlayerState& User)
{
	const FIntPoint CurrentFarm = Stages[Stage].FarmTiles;
	Menu.AddHeader(FText::Format(LOCTEXT("Current", "지금 {0}단계, 밭 {1}칸"),
		FText::AsNumber(Stage + 1), FText::AsNumber(CurrentFarm.X * CurrentFarm.Y)));
	if (!Stages.IsValidIndex(Stage + 1))
	{
		Menu.AddText(LOCTEXT("Max", "더 넓힐 수 없습니다"));
		return;
	}

	const FRootGreenhouseStage& NextStage = Stages[Stage + 1];
	const bool bHasRoom = HasRoomFor(NextStage);
	Menu.AddText(bHasRoom
		? LOCTEXT("Keep", "심어 둔 작물은 그대로 남습니다")
		: LOCTEXT("NoRoom", "넓힐 자리가 모자랍니다. 옆에 있는 것을 재배치하세요"));
	Menu.AddEntry(
		FText::Format(LOCTEXT("Next", "{0}m x {1}m로 넓히기, 밭 {2}칸"), FText::AsNumber(NextStage.SizeInTiles.X),
			FText::AsNumber(NextStage.SizeInTiles.Y), FText::AsNumber(NextStage.FarmTiles.X * NextStage.FarmTiles.Y)),
		URootInventoryComponent::DescribeItems(NextStage.Cost), bHasRoom && User.GetInventory()->HasItems(NextStage.Cost),
		[WeakThis = TWeakObjectPtr<ARootGreenhouse>(this), WeakUser = TWeakObjectPtr<const ARootPlayerState>(&User)]()
		{
			if (WeakThis.IsValid() && WeakUser.IsValid())
			{
				WeakThis->Upgrade(*WeakUser);
			}
		});
}

void ARootGreenhouse::Upgrade(const ARootPlayerState& User)
{
	const FRootGreenhouseStage& NextStage = Stages[Stage + 1];
	if (!HasRoomFor(NextStage) || !User.GetInventory()->RemoveItems(NextStage.Cost))
	{
		return;
	}

	++Stage;
	APawn* Pawn = User.GetPawn();
	const TFunction<void()> Widen = [WeakThis = TWeakObjectPtr<ARootGreenhouse>(this), WeakPawn = TWeakObjectPtr<APawn>(Pawn)]()
	{
		if (WeakThis.IsValid())
		{
			WeakThis->Widen(WeakPawn.Get());
		}
	};
	if (!Pawn || !ARootPlayerController::PassThroughDark(*Pawn, Widen))
	{
		Widen();
	}
}

void ARootGreenhouse::Widen(APawn* Pawn)
{
	ApplyStage();

	// 넓어진 벽에 끼지 않게 문 앞으로 옮김
	if (Pawn)
	{
		const double DoorX = Stages[Stage].SizeInTiles.X * GridSize * 0.5 + RootGreenhouseDoorReach * 0.5;
		FVector Front = GetActorTransform().TransformPosition(FVector(DoorX, 0.0, 0.0));
		Front.Z = Pawn->GetActorLocation().Z;
		Pawn->TeleportTo(Front, Pawn->GetActorRotation());
		ARootPlayerController::ShowMessageTo(Pawn, LOCTEXT("Widened", "온실이 넓어졌습니다"));
	}
}

bool ARootGreenhouse::HasRoomFor(const FRootGreenhouseStage& NextStage) const
{
	FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(RootGreenhouseRoom), false, this);
	for (const ARootFarmTile* Tile : Tiles)
	{
		QueryParams.AddIgnoredActor(Tile);
	}

	const FVector HalfSize(FVector2D(NextStage.SizeInTiles) * GridSize * 0.5, RootGreenhouseCheckHeight * 0.5);
	const FVector Center = GetActorLocation() + FVector(0.0, 0.0, RootGreenhouseClearance + HalfSize.Z);
	FCollisionObjectQueryParams ObjectParams;
	ObjectParams.AddObjectTypesToQuery(ECC_WorldStatic);
	ObjectParams.AddObjectTypesToQuery(ECC_WorldDynamic);

	TArray<FOverlapResult> Overlaps;
	GetWorld()->OverlapMultiByObjectType(Overlaps, Center, GetActorQuat(), ObjectParams, FCollisionShape::MakeBox(HalfSize), QueryParams);
	return !Overlaps.ContainsByPredicate([](const FOverlapResult& Overlap)
	{
		const UPrimitiveComponent* Component = Overlap.GetComponent();
		return Component && Component->GetCollisionResponseToChannel(ECC_Pawn) == ECR_Block;
	});
}

#undef LOCTEXT_NAMESPACE
