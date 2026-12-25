#include "Dungeon/RootPowerGate.h"

#include "Audio/RootAudioSubsystem.h"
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

	// 원점이 문 한가운데인 폭 300cm, 높이 300cm 메시
	static ConstructorHelpers::FObjectFinder<UStaticMesh> DoorMesh(TEXT("/Game/Root/Art/Dungeon/SM_Dungeon_Door.SM_Dungeon_Door"));
	Door = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Door"));
	Door->SetupAttachment(SceneRoot);
	Door->SetStaticMesh(DoorMesh.Object);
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

bool ARootPowerGate::IsPowered() const
{
	const ARootGameState* RootGameState = GetWorld()->GetGameState<ARootGameState>();
	return RootGameState && RootGameState->GetRestoredPowerIds().Contains(PowerId);
}

void ARootPowerGate::HandlePowerRestored(FName RestoredId)
{
	if (RestoredId == PowerId)
	{
		URootAudioSubsystem::PlayAt(this, ERootSound::Door, GetActorLocation());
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
