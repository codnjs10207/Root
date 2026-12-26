#include "Memory/RootMemoryFragment.h"

#include "Audio/RootAudioSubsystem.h"
#include "Components/BoxComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Core/RootGameState.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "Map/RootMapMarkerComponent.h"
#include "Materials/MaterialInterface.h"
#include "Memory/RootMemoryComponent.h"
#include "Player/RootPlayerController.h"
#include "UObject/ConstructorHelpers.h"

#define LOCTEXT_NAMESPACE "RootMemoryFragment"

namespace
{
	const FLinearColor RootFragmentColor(0.25f, 0.75f, 1.0f);

	// 떠 있는 높이와 위아래로 흔들리는 폭(cm)
	constexpr double RootFragmentHeight = 70.0;
	constexpr double RootFragmentSway = 9.0;
	constexpr float RootFragmentSwaySpeed = 1.8f;
	constexpr float RootFragmentTurnSpeed = 40.0f;
}

ARootMemoryFragment::ARootMemoryFragment()
{
	PrimaryActorTick.bCanEverTick = true;

	static ConstructorHelpers::FObjectFinder<UStaticMesh> ShardMesh(TEXT("/Game/Root/Art/Environment/SM_MemoryShard.SM_MemoryShard"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> ShardMaterial(TEXT("/Game/Root/Art/Environment/M_Memory.M_Memory"));

	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot")));

	// 상호작용 검사에만 잡히고 아무것도 막지 않음
	Trigger = CreateDefaultSubobject<UBoxComponent>(TEXT("Trigger"));
	Trigger->SetupAttachment(RootComponent);
	Trigger->SetRelativeLocation(FVector(0.0, 0.0, 90.0));
	Trigger->SetBoxExtent(FVector(50.0, 50.0, 90.0));
	Trigger->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	Trigger->SetCollisionResponseToAllChannels(ECR_Ignore);
	Trigger->SetCollisionResponseToChannel(ECC_Visibility, ECR_Overlap);
	Trigger->SetCanEverAffectNavigation(false);

	Shard = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Shard"));
	Shard->SetupAttachment(RootComponent);
	Shard->SetRelativeLocation(FVector(0.0, 0.0, RootFragmentHeight));
	Shard->SetStaticMesh(ShardMesh.Object);
	Shard->SetMaterial(0, ShardMaterial.Object);
	Shard->SetCollisionProfileName(TEXT("NoCollision"));
	Shard->SetCanEverAffectNavigation(false);

	Glow = CreateDefaultSubobject<UPointLightComponent>(TEXT("Glow"));
	Glow->SetupAttachment(RootComponent);
	Glow->SetRelativeLocation(FVector(0.0, 0.0, RootFragmentHeight + 20.0));
	Glow->SetIntensityUnits(ELightUnits::Candelas);
	Glow->SetIntensity(6.0f);
	Glow->SetLightColor(RootFragmentColor);
	Glow->SetAttenuationRadius(420.0f);
	Glow->SetCastShadows(false);
}

void ARootMemoryFragment::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	const double Height = RootFragmentHeight + RootFragmentSway * FMath::Sin(GetGameTimeSinceCreation() * RootFragmentSwaySpeed);
	Shard->SetRelativeLocation(FVector(0.0, 0.0, Height));
	Shard->AddRelativeRotation(FRotator(0.0, RootFragmentTurnSpeed * DeltaSeconds, 0.0));
}

void ARootMemoryFragment::SetOnMap(bool bOnMap)
{
	if (bOnMap && !MapMarker)
	{
		MapMarker = NewObject<URootMapMarkerComponent>(this);
		MapMarker->SetMarker(LOCTEXT("Marker", "기억 조각"), RootFragmentColor);
		MapMarker->RegisterComponent();
	}
}

void ARootMemoryFragment::Interact(APawn* Interactor)
{
	ARootGameState* RootGameState = GetWorld()->GetGameState<ARootGameState>();
	if (!Interactor || !RootGameState)
	{
		return;
	}

	URootAudioSubsystem::PlayAt(this, ERootSound::MemoryChime, GetActorLocation());
	ARootPlayerController::ShowMessageTo(Interactor, LOCTEXT("Taken", "거신의 기억 조각을 찾았습니다. 거신의 귀에 가져가세요"));

	// 조각은 여기서 사라짐
	RootGameState->GetMemories()->TakeFragment();
}

FText ARootMemoryFragment::GetInteractionText(const APawn* Interactor) const
{
	return LOCTEXT("Take", "기억 조각 줍기");
}

#undef LOCTEXT_NAMESPACE
