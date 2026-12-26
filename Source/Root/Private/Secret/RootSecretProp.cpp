#include "Secret/RootSecretProp.h"

#include "Components/StaticMeshComponent.h"
#include "Core/RootGameState.h"
#include "Engine/World.h"
#include "Quest/RootQuestComponent.h"
#include "TimerManager.h"

namespace
{
	constexpr float RootSecretPropCheckInterval = 2.0f;
}

ARootSecretProp::ARootSecretProp()
{
	PrimaryActorTick.bCanEverTick = false;

	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	SetRootComponent(Mesh);
	Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
}

void ARootSecretProp::BeginPlay()
{
	Super::BeginPlay();

	SetActorHiddenInGame(true);
	GetWorldTimerManager().SetTimer(PresenceTimerHandle, this, &ARootSecretProp::UpdatePresence, RootSecretPropCheckInterval, true, 0.0f);
}

void ARootSecretProp::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	// 광장 맵이 내려가도 타이머는 남아 월드 없이 불리므로 멈춤
	GetWorldTimerManager().ClearTimer(PresenceTimerHandle);
	Super::EndPlay(EndPlayReason);
}

void ARootSecretProp::UpdatePresence()
{
	const ARootGameState* RootGameState = GetWorld()->GetGameState<ARootGameState>();
	if (RootGameState && RootGameState->GetQuests()->HasRecord(ERootQuestGoal::SeeSecret, RequiredSecret))
	{
		SetActorHiddenInGame(false);
		GetWorldTimerManager().ClearTimer(PresenceTimerHandle);
	}
}
