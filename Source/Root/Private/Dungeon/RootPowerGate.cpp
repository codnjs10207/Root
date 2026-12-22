#include "Dungeon/RootPowerGate.h"

#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Core/RootGameState.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "UObject/ConstructorHelpers.h"

ARootPowerGate::ARootPowerGate()
{
	// 문이 열리는 동안에만 Tick 사용
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false;

	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	SetRootComponent(SceneRoot);

	// 문 메시를 정하기 전까지 폭 300cm, 높이 300cm 판으로 표시
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMesh(TEXT("/Engine/BasicShapes/Cube.Cube"));
	Door = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Door"));
	Door->SetupAttachment(SceneRoot);
	Door->SetStaticMesh(CubeMesh.Object);
	Door->SetRelativeScale3D(FVector(0.3f, 3.0f, 3.0f));
	Door->SetRelativeLocation(FVector(0.0f, 0.0f, 150.0f));
	Door->SetCollisionProfileName(TEXT("BlockAllDynamic"));
}

void ARootPowerGate::BeginPlay()
{
	Super::BeginPlay();

	ClosedLocation = Door->GetRelativeLocation();

	if (ARootGameState* RootGameState = GetWorld()->GetGameState<ARootGameState>())
	{
		RootGameState->OnPowerRestored.AddDynamic(this, &ARootPowerGate::HandlePowerRestored);
	}
}

void ARootPowerGate::HandlePowerRestored(FName RestoredId)
{
	if (RestoredId == PowerId)
	{
		SetActorTickEnabled(true);
	}
}

void ARootPowerGate::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	OpenRatio = FMath::Min(OpenRatio + DeltaTime / OpenDuration, 1.0f);
	Door->SetRelativeLocation(ClosedLocation + OpenOffset * FMath::SmoothStep(0.0f, 1.0f, OpenRatio));

	if (OpenRatio >= 1.0f)
	{
		SetActorTickEnabled(false);
	}
}
