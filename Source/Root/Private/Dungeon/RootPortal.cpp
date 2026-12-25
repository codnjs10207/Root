#include "Dungeon/RootPortal.h"

#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Effect/RootSuctionComponent.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/Controller.h"
#include "GameFramework/Pawn.h"
#include "Map/RootMapMarkerComponent.h"
#include "Materials/MaterialInterface.h"
#include "Quest/RootQuestComponent.h"
#include "UObject/ConstructorHelpers.h"

#define LOCTEXT_NAMESPACE "RootPortal"

namespace
{
	// SM_Portal에서 소용돌이의 한가운데
	const FVector RootPortalCenter(0.0, 0.0, 121.0);
}

ARootPortal::ARootPortal()
{
	PrimaryActorTick.bCanEverTick = false;
	DestinationName = LOCTEXT("DefaultDestination", "거신 내부");

	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	SetRootComponent(SceneRoot);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> PortalMesh(TEXT("/Game/Root/Art/Props/SM_Portal.SM_Portal"));
	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	Mesh->SetupAttachment(SceneRoot);
	Mesh->SetStaticMesh(PortalMesh.Object);
	Mesh->SetCollisionProfileName(TEXT("BlockAllDynamic"));

	static ConstructorHelpers::FObjectFinder<UStaticMesh> WindMesh(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> ScrapMesh(TEXT("/Engine/BasicShapes/Cube.Cube"));
	CyanWind = CreateDefaultSubobject<URootSuctionComponent>(TEXT("CyanWind"));
	CyanWind->SetupAttachment(SceneRoot);
	CyanWind->SetRelativeLocation(RootPortalCenter);
	CyanWind->SetStaticMesh(WindMesh.Object);
	CyanWind->Color = FLinearColor(0.12f, 0.85f, 1.0f);

	VioletWind = CreateDefaultSubobject<URootSuctionComponent>(TEXT("VioletWind"));
	VioletWind->SetupAttachment(SceneRoot);
	VioletWind->SetRelativeLocation(RootPortalCenter);
	VioletWind->SetStaticMesh(WindMesh.Object);
	VioletWind->Color = FLinearColor(0.45f, 0.22f, 1.0f);

	static ConstructorHelpers::FObjectFinder<UMaterialInterface> ScrapMaterial(TEXT("/Game/Root/Art/Props/M_Portal.M_Portal"));
	Scraps = CreateDefaultSubobject<URootSuctionComponent>(TEXT("Scraps"));
	Scraps->SetupAttachment(SceneRoot);
	Scraps->SetRelativeLocation(RootPortalCenter);
	Scraps->SetStaticMesh(ScrapMesh.Object);
	Scraps->SolidMaterial = ScrapMaterial.Object;
	Scraps->Count = 10;
	Scraps->TrailSegments = 0;
	Scraps->Size = 8.0f;

	MapMarker = CreateDefaultSubobject<URootMapMarkerComponent>(TEXT("MapMarker"));
	MapMarker->SetMarker(LOCTEXT("MapLabel", "출입구"), FLinearColor(0.8f, 0.4f, 1.0f));
}

bool ARootPortal::CanInteract(const APawn* Interactor) const
{
	return Destination != nullptr;
}

void ARootPortal::Interact(APawn* Interactor)
{
	if (!Interactor || !Destination)
	{
		return;
	}

	const FRotator Facing(0.0f, Destination->GetActorRotation().Yaw, 0.0f);
	if (Interactor->TeleportTo(Destination->GetActorLocation(), Facing) && Interactor->GetController())
	{
		Interactor->GetController()->SetControlRotation(Facing);
		URootQuestComponent::Report(this, ERootQuestGoal::UsePortal);
	}
}

FText ARootPortal::GetInteractionText(const APawn* Interactor) const
{
	return FText::Format(LOCTEXT("Enter", "{0}(으)로 이동"), DestinationName);
}

#undef LOCTEXT_NAMESPACE
