#include "Building/RootConveyor.h"

#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Inventory/RootItemPickup.h"

namespace
{
	constexpr float RootConveyorHeight = 20.0f;
}

ARootConveyor::ARootConveyor()
{
	PrimaryActorTick.bCanEverTick = true;

	Mesh->SetRelativeScale3D(FVector(1.0f, 0.8f, RootConveyorHeight / 100.0f));
	Mesh->SetRelativeLocation(FVector(0.0f, 0.0f, RootConveyorHeight * 0.5f));

	CarryArea = CreateDefaultSubobject<UBoxComponent>(TEXT("CarryArea"));
	CarryArea->SetupAttachment(SceneRoot);
	CarryArea->SetBoxExtent(FVector(GridSize * 0.5f, GridSize * 0.5f, 40.0f));
	CarryArea->SetRelativeLocation(FVector(0.0f, 0.0f, 40.0f));
	CarryArea->SetCollisionProfileName(TEXT("OverlapAllDynamic"));

	// 상호작용 검사와 카메라에는 잡히지 않게 함
	CarryArea->SetCollisionResponseToChannel(ECC_Visibility, ECR_Ignore);
	CarryArea->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
}

void ARootConveyor::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	TArray<AActor*> Items;
	CarryArea->GetOverlappingActors(Items, ARootItemPickup::StaticClass());

	for (AActor* Item : Items)
	{
		// 이웃한 벨트와 겹치는 경계에서는 중심이 올라와 있는 벨트만 옮김
		FVector LocalLocation = GetActorTransform().InverseTransformPosition(Item->GetActorLocation());
		if (FMath::Abs(LocalLocation.X) > GridSize * 0.5f || FMath::Abs(LocalLocation.Y) > GridSize * 0.5f)
		{
			continue;
		}

		LocalLocation.X += Speed * DeltaTime;
		LocalLocation.Y = FMath::FInterpConstantTo(LocalLocation.Y, 0.0, DeltaTime, Speed);
		LocalLocation.Z = RootConveyorHeight;
		Item->SetActorLocation(GetActorTransform().TransformPosition(LocalLocation));
	}
}
