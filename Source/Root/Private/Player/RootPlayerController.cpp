#include "Player/RootPlayerController.h"

#include "Core/RootGameState.h"
#include "DayCycle/RootSleepComponent.h"
#include "EnhancedInputSubsystems.h"
#include "Engine/Engine.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "InputMappingContext.h"

ARootPlayerController::ARootPlayerController()
{
	SleepComponent = CreateDefaultSubobject<URootSleepComponent>(TEXT("SleepComponent"));
}

void ARootPlayerController::BeginPlay()
{
	Super::BeginPlay();

	// 로컬 플레이어가 없는 컨트롤러(서버의 원격 클라이언트)는 Subsystem이 nullptr
	if (UEnhancedInputLocalPlayerSubsystem* Subsystem =
		ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(GetLocalPlayer()))
	{
		if (DefaultMappingContext)
		{
			Subsystem->AddMappingContext(DefaultMappingContext, 0);
		}

		if (MouseLookMappingContext)
		{
			Subsystem->AddMappingContext(MouseLookMappingContext, 0);
		}
	}
}

void ARootPlayerController::NextDay()
{
#if !UE_BUILD_SHIPPING
	ARootGameState* RootGameState = GetWorld()->GetGameState<ARootGameState>();
	if (!RootGameState)
	{
		return;
	}

	RootGameState->AdvanceDay();

	if (GEngine)
	{
		GEngine->AddOnScreenDebugMessage(INDEX_NONE, 3.0f, FColor::Yellow,
			FString::Printf(TEXT("Day %d"), RootGameState->GetCurrentDay()));
	}
#endif
}
