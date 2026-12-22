#include "Dungeon/RootPowerLine.h"

#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Core/RootGameMode.h"
#include "Core/RootGameState.h"
#include "Core/RootPlayerState.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "Inventory/RootItemData.h"
#include "Map/RootMapMarkerComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Player/RootPlayerController.h"
#include "UObject/ConstructorHelpers.h"

#define LOCTEXT_NAMESPACE "RootPowerLine"

ARootPowerLine::ARootPowerLine()
{
	PrimaryActorTick.bCanEverTick = false;

	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	SetRootComponent(SceneRoot);

	// 배전반 메시를 정하기 전까지 높이 150cm 상자로 표시
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMesh(TEXT("/Engine/BasicShapes/Cube.Cube"));
	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	Mesh->SetupAttachment(SceneRoot);
	Mesh->SetStaticMesh(CubeMesh.Object);
	Mesh->SetRelativeScale3D(FVector(0.4f, 0.8f, 1.5f));
	Mesh->SetRelativeLocation(FVector(0.0f, 0.0f, 75.0f));
	Mesh->SetCollisionProfileName(TEXT("BlockAllDynamic"));

	MapMarker = CreateDefaultSubobject<URootMapMarkerComponent>(TEXT("MapMarker"));
	MapMarker->SetMarker(LOCTEXT("MapLabel", "동력선"), FLinearColor(0.6f, 0.6f, 0.6f));
}

void ARootPowerLine::BeginPlay()
{
	Super::BeginPlay();

	if (ARootGameState* RootGameState = GetWorld()->GetGameState<ARootGameState>())
	{
		RootGameState->OnPowerRestored.AddDynamic(this, &ARootPowerLine::HandlePowerRestored);
	}
	UpdateVisual();
}

bool ARootPowerLine::IsRestored() const
{
	const ARootGameState* RootGameState = GetWorld()->GetGameState<ARootGameState>();
	return RootGameState && RootGameState->IsPowerRestored(GetPowerId());
}

bool ARootPowerLine::CanInteract(const APawn* Interactor) const
{
	return !IsRestored();
}

void ARootPowerLine::Interact(APawn* Interactor)
{
	const ARootPlayerState* RootPlayerState = Interactor ? Interactor->GetPlayerState<ARootPlayerState>() : nullptr;
	ARootGameMode* RootGameMode = GetWorld()->GetAuthGameMode<ARootGameMode>();
	if (!RootPlayerState || !RootGameMode || IsRestored())
	{
		return;
	}

	if (!RootPlayerState->GetInventory()->RemoveItems(RepairCost))
	{
		ARootPlayerController::ShowMessageTo(Interactor, LOCTEXT("NotEnough", "재료가 모자랍니다"));
		return;
	}

	ARootPlayerController::ShowMessageTo(Interactor, LOCTEXT("Restored", "동력선을 복구했습니다"));
	RootGameMode->RestorePower(GetPowerId());
}

FText ARootPowerLine::GetInteractionText(const APawn* Interactor) const
{
	return FText::Format(LOCTEXT("Repair", "동력선 복구 ({0})"), URootInventoryComponent::DescribeItems(RepairCost));
}

void ARootPowerLine::HandlePowerRestored(FName RestoredId)
{
	UpdateVisual();
}

void ARootPowerLine::UpdateVisual()
{
	if (UMaterialInstanceDynamic* Material = Mesh->CreateDynamicMaterialInstance(0))
	{
		Material->SetVectorParameterValue(TEXT("Color"), IsRestored() ? RestoredColor : BrokenColor);
	}
	if (IsRestored())
	{
		MapMarker->SetColor(RestoredColor);
	}
}

#undef LOCTEXT_NAMESPACE
