#include "Dungeon/RootPortal.h"

#include "Audio/RootAudioSubsystem.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Effect/RootSuctionComponent.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/Controller.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Map/RootMapMarkerComponent.h"
#include "Materials/MaterialInterface.h"
#include "Player/RootPlayerController.h"
#include "Quest/RootQuestComponent.h"
#include "UObject/ConstructorHelpers.h"

#define LOCTEXT_NAMESPACE "RootPortal"

namespace
{
	// SM_Portal에서 소용돌이의 한가운데
	const FVector RootPortalCenter(0.0, 0.0, 121.0);

	// 바람 줄기가 도는 범위. 카메라가 이 안에 있으면 화면이 푸른 줄기로 덮임
	constexpr double RootPortalWindRadius = 190.0;
	constexpr double RootPortalWindDepth = 140.0;
}

ARootPortal::ARootPortal()
{
	PrimaryActorTick.bCanEverTick = true;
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

	const bool bStarted = ARootPlayerController::PassThroughDark(*Interactor,
		[WeakThis = TWeakObjectPtr<ARootPortal>(this), Traveler = TWeakObjectPtr<APawn>(Interactor)]()
		{
			if (WeakThis.IsValid() && Traveler.IsValid())
			{
				WeakThis->Transport(*Traveler);
			}
		});
	if (bStarted)
	{
		URootAudioSubsystem::Play(this, ERootSound::Portal, 0.8f, 0.04f);
	}
}

void ARootPortal::Transport(APawn& Traveler)
{
	if (!Destination)
	{
		return;
	}

	const FRotator Facing(0.0f, Destination->GetActorRotation().Yaw, 0.0f);
	if (Traveler.TeleportTo(Destination->GetActorLocation(), Facing) && Traveler.GetController())
	{
		Traveler.GetController()->SetControlRotation(Facing);
		URootQuestComponent::Report(this, ERootQuestGoal::UsePortal);
	}
}

void ARootPortal::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	const bool bShowWind = !IsBlockingView();
	if (bShowWind != CyanWind->IsVisible())
	{
		// 고리 가운데의 소용돌이 판도 화면을 덮으므로 함께 숨김
		for (USceneComponent* Part : std::initializer_list<USceneComponent*>{ Mesh, CyanWind, VioletWind, Scraps })
		{
			Part->SetVisibility(bShowWind);
		}
	}
}

bool ARootPortal::IsBlockingView() const
{
	const APlayerController* Viewer = GetWorld()->GetFirstPlayerController();
	const APawn* ViewedPawn = Viewer ? Viewer->GetPawn() : nullptr;
	if (!ViewedPawn || !Viewer->PlayerCameraManager || Viewer->GetViewTarget() != ViewedPawn)
	{
		return false;
	}

	const FVector Eye = GetActorTransform().InverseTransformPosition(Viewer->PlayerCameraManager->GetCameraLocation()) - RootPortalCenter;
	if (FMath::Abs(Eye.X) < RootPortalWindDepth && FVector2D(Eye.Y, Eye.Z).Size() < RootPortalWindRadius)
	{
		return true;
	}

	// 카메라와 플레이어 사이에 문이 있으면 플레이어가 줄기에 가림
	const FVector Body = GetActorTransform().InverseTransformPosition(ViewedPawn->GetActorLocation()) - RootPortalCenter;
	if (Eye.X * Body.X >= 0.0)
	{
		return false;
	}
	const FVector Crossing = FMath::Lerp(Eye, Body, Eye.X / (Eye.X - Body.X));
	return FVector2D(Crossing.Y, Crossing.Z).Size() < RootPortalWindRadius;
}

FText ARootPortal::GetInteractionText(const APawn* Interactor) const
{
	return FText::Format(LOCTEXT("Enter", "{0}(으)로 이동"), DestinationName);
}

#undef LOCTEXT_NAMESPACE
