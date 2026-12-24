#include "Dungeon/RootPowerLine.h"

#include "Components/PointLightComponent.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Core/RootGameMode.h"
#include "Core/RootGameState.h"
#include "Core/RootPlayerState.h"
#include "Dungeon/RootDeviceGlow.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Pawn.h"
#include "Inventory/RootItemData.h"
#include "Map/RootMapMarkerComponent.h"
#include "Materials/MaterialInterface.h"
#include "Player/RootPlayerController.h"
#include "UObject/ConstructorHelpers.h"

#define LOCTEXT_NAMESPACE "RootPowerLine"

ARootPowerLine::ARootPowerLine()
{
	PrimaryActorTick.bCanEverTick = false;

	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	SetRootComponent(SceneRoot);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> BoxMesh(TEXT("/Game/Root/Art/Dungeon/SM_Device_PowerBox.SM_Device_PowerBox"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> BrokenCableMesh(TEXT("/Game/Root/Art/Dungeon/SM_Device_CableBroken.SM_Device_CableBroken"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> RestoredCableMesh(TEXT("/Game/Root/Art/Dungeon/SM_Device_CableFixed.SM_Device_CableFixed"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> BodyMaterial(TEXT("/Game/Root/Art/Dungeon/M_Device.M_Device"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> GlowMaterial(TEXT("/Game/Root/Art/Dungeon/M_DeviceGlow.M_DeviceGlow"));

	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	Mesh->SetupAttachment(SceneRoot);
	Mesh->SetStaticMesh(BoxMesh.Object);
	Mesh->SetCollisionProfileName(TEXT("BlockAllDynamic"));

	BrokenCable = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("BrokenCable"));
	BrokenCable->SetupAttachment(Mesh);
	BrokenCable->SetStaticMesh(BrokenCableMesh.Object);
	BrokenCable->SetCollisionProfileName(TEXT("NoCollision"));

	RestoredCable = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("RestoredCable"));
	RestoredCable->SetupAttachment(Mesh);
	RestoredCable->SetStaticMesh(RestoredCableMesh.Object);
	RestoredCable->SetCollisionProfileName(TEXT("NoCollision"));

	for (UStaticMeshComponent* Part : { Mesh.Get(), BrokenCable.Get(), RestoredCable.Get() })
	{
		RootDeviceGlow::ApplyMaterials(Part, BodyMaterial.Object, GlowMaterial.Object);
	}

	StatusLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("StatusLight"));
	StatusLight->SetupAttachment(Mesh);
	StatusLight->SetRelativeLocation(FVector(85.0f, 0.0f, 100.0f));
	StatusLight->SetIntensityUnits(ELightUnits::Candelas);
	StatusLight->SetIntensity(8.0f);
	StatusLight->SetAttenuationRadius(450.0f);
	StatusLight->SetCastShadows(false);

	MapMarker = CreateDefaultSubobject<URootMapMarkerComponent>(TEXT("MapMarker"));
	MapMarker->SetMarker(LOCTEXT("MapLabel", "동력선"), FLinearColor(0.6f, 0.6f, 0.6f));
}

void ARootPowerLine::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);

	// 에디터에서는 고장 난 모습을 보여 줌
	ShowState(false);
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

bool ARootPowerLine::AreAllRestored(const UWorld* World)
{
	bool bFound = false;
	for (const ARootPowerLine* PowerLine : TActorRange<ARootPowerLine>(World))
	{
		if (!PowerLine->IsRestored())
		{
			return false;
		}
		bFound = true;
	}
	return bFound;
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

void ARootPowerLine::ShowState(bool bRestored)
{
	const FLinearColor& Color = bRestored ? RestoredColor : BrokenColor;
	RootDeviceGlow::SetColor(Mesh, Color);
	RootDeviceGlow::SetColor(RestoredCable, Color);
	StatusLight->SetLightColor(Color);

	BrokenCable->SetVisibility(!bRestored);
	RestoredCable->SetVisibility(bRestored);
}

void ARootPowerLine::UpdateVisual()
{
	const bool bRestored = IsRestored();
	ShowState(bRestored);
	if (bRestored)
	{
		MapMarker->SetColor(RestoredColor);
	}
}

#undef LOCTEXT_NAMESPACE
