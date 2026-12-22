#include "Player/RootPlayerController.h"

#include "Core/RootGameMode.h"
#include "DayCycle/RootSleepComponent.h"
#include "EnhancedInputSubsystems.h"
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
	if (ARootGameMode* RootGameMode = GetWorld()->GetAuthGameMode<ARootGameMode>())
	{
		RootGameMode->AdvanceDay();
	}
#endif
}

void ARootPlayerController::NextWeather()
{
#if !UE_BUILD_SHIPPING
	if (ARootGameMode* RootGameMode = GetWorld()->GetAuthGameMode<ARootGameMode>())
	{
		RootGameMode->CycleWeather();
	}
#endif
}
