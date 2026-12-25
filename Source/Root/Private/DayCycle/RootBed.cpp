#include "DayCycle/RootBed.h"

#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "DayCycle/RootSleepComponent.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/Pawn.h"
#include "Map/RootMapMarkerComponent.h"
#include "Player/RootPlayerController.h"
#include "UObject/ConstructorHelpers.h"

#define LOCTEXT_NAMESPACE "RootBed"

ARootBed::ARootBed()
{
	PrimaryActorTick.bCanEverTick = false;

	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	SetRootComponent(SceneRoot);

	// 침대 메시를 정하기 전까지 200 x 100 x 40cm 큐브로 표시
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMesh(TEXT("/Engine/BasicShapes/Cube.Cube"));
	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	Mesh->SetupAttachment(SceneRoot);
	Mesh->SetStaticMesh(CubeMesh.Object);
	Mesh->SetRelativeScale3D(FVector(2.0f, 1.0f, 0.4f));
	Mesh->SetRelativeLocation(FVector(0.0f, 0.0f, 20.0f));
	Mesh->SetCollisionProfileName(TEXT("BlockAllDynamic"));

	MapMarker = CreateDefaultSubobject<URootMapMarkerComponent>(TEXT("MapMarker"));
	MapMarker->SetMarker(LOCTEXT("MapLabel", "침대"), FLinearColor(0.4f, 0.7f, 1.0f));
}

bool ARootBed::CanInteract(const APawn* Interactor) const
{
	const URootSleepComponent* SleepComponent = GetSleepComponent(Interactor);
	return SleepComponent && !SleepComponent->IsSleeping();
}

void ARootBed::Interact(APawn* Interactor)
{
	if (URootSleepComponent* SleepComponent = GetSleepComponent(Interactor))
	{
		SleepComponent->StartSleep();
	}
}

FText ARootBed::GetInteractionText(const APawn* Interactor) const
{
	return LOCTEXT("Sleep", "충전하고 아침까지 자기");
}

URootSleepComponent* ARootBed::GetSleepComponent(const APawn* Interactor)
{
	const ARootPlayerController* PlayerController =
		Interactor ? Cast<ARootPlayerController>(Interactor->GetController()) : nullptr;
	return PlayerController ? PlayerController->GetSleepComponent() : nullptr;
}

#undef LOCTEXT_NAMESPACE
