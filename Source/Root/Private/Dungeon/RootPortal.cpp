#include "Dungeon/RootPortal.h"

#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/Controller.h"
#include "GameFramework/Pawn.h"
#include "Map/RootMapMarkerComponent.h"
#include "Quest/RootQuestComponent.h"
#include "UObject/ConstructorHelpers.h"

#define LOCTEXT_NAMESPACE "RootPortal"

ARootPortal::ARootPortal()
{
	PrimaryActorTick.bCanEverTick = false;
	DestinationName = LOCTEXT("DefaultDestination", "거신 내부");

	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	SetRootComponent(SceneRoot);

	// 해치 메시를 정하기 전까지 지름 150cm의 납작한 원기둥으로 표시
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CylinderMesh(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	Mesh->SetupAttachment(SceneRoot);
	Mesh->SetStaticMesh(CylinderMesh.Object);
	Mesh->SetRelativeScale3D(FVector(1.5f, 1.5f, 0.1f));
	Mesh->SetRelativeLocation(FVector(0.0f, 0.0f, 5.0f));
	Mesh->SetCollisionProfileName(TEXT("BlockAllDynamic"));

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
