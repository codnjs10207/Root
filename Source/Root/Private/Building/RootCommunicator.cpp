#include "Building/RootCommunicator.h"

#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/Pawn.h"
#include "Materials/MaterialInterface.h"
#include "Player/RootPlayerController.h"
#include "UI/RootCommunicatorWidget.h"
#include "UObject/ConstructorHelpers.h"

ARootCommunicator::ARootCommunicator()
{
	PrimaryActorTick.bCanEverTick = false;

	static ConstructorHelpers::FObjectFinder<UStaticMesh> MeshFinder(TEXT("/Game/Root/Art/Props/SM_Communicator.SM_Communicator"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> MaterialFinder(TEXT("/Game/Root/Art/Props/M_Home2.M_Home2"));
	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	SetRootComponent(Mesh);
	Mesh->SetStaticMesh(MeshFinder.Object);
	Mesh->SetMaterial(0, MaterialFinder.Object);
	Mesh->SetCollisionProfileName(TEXT("BlockAllDynamic"));

	ScreenLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("ScreenLight"));
	ScreenLight->SetupAttachment(Mesh);
	ScreenLight->SetRelativeLocation(FVector(70.0f, 0.0f, 135.0f));
	ScreenLight->SetLightColor(FLinearColor(0.35f, 1.0f, 0.6f));
	ScreenLight->SetIntensity(350.0f);
	ScreenLight->SetAttenuationRadius(260.0f);
	ScreenLight->SetCastShadows(false);
}

void ARootCommunicator::Interact(APawn* Interactor)
{
	if (ARootPlayerController* PlayerController =
		Interactor ? Cast<ARootPlayerController>(Interactor->GetController()) : nullptr)
	{
		PlayerController->OpenModal(
			CreateWidget<URootCommunicatorWidget>(PlayerController, URootCommunicatorWidget::StaticClass()),
			PlayerController->GetInteractAction());
	}
}

FText ARootCommunicator::GetInteractionText(const APawn* Interactor) const
{
	return NSLOCTEXT("RootCommunicator", "Use", "통신기 켜기");
}
