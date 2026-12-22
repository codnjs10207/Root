#include "DayCycle/RootSleepComponent.h"

#include "Blueprint/UserWidget.h"
#include "Core/RootGameMode.h"
#include "Core/RootGameState.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "Kismet/GameplayStatics.h"
#include "Player/RootPlayerController.h"
#include "Quest/RootQuestComponent.h"
#include "Save/RootSaveSubsystem.h"
#include "Sound/SoundBase.h"
#include "UI/RootSleepWidget.h"

DEFINE_LOG_CATEGORY_STATIC(LogRootSleep, Log, All);

namespace
{
	// 다른 UI를 모두 덮는 순서
	constexpr int32 RootSleepWidgetZOrder = 100;
}

URootSleepComponent::URootSleepComponent()
{
	// 자는 동안에만 Tick 사용
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = false;
}

void URootSleepComponent::StartSleep(bool bForced)
{
	ARootPlayerController* PlayerController = Cast<ARootPlayerController>(GetOwner());
	if (bSleeping || !PlayerController || !PlayerController->IsLocalController())
	{
		return;
	}

	// 창을 연 채로 방전되면 창을 닫고 잠듦
	PlayerController->CloseModal();

	bSleeping = true;
	bDayAdvanced = false;
	bReturnToBase = bForced;
	ElapsedTime = 0.0f;
	SetPawnInputEnabled(false);
	SetComponentTickEnabled(true);

	if (SleepWidgetClass)
	{
		SleepWidget = CreateWidget<URootSleepWidget>(PlayerController, SleepWidgetClass);
	}
	else
	{
		UE_LOG(LogRootSleep, Warning, TEXT("SleepWidgetClass is not set. Sleeping without a screen transition."));
	}

	if (SleepWidget)
	{
		SleepWidget->SetDay(GetCurrentDay());
		SleepWidget->UpdateTransition(0.0f, 0.0f);
		SleepWidget->AddToViewport(RootSleepWidgetZOrder);
	}

	if (TravelSound)
	{
		UGameplayStatics::PlaySound2D(this, TravelSound);
	}
}

void URootSleepComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	if (!bSleeping)
	{
		return;
	}

	ElapsedTime += DeltaTime;

	if (!bDayAdvanced && ElapsedTime >= FadeDuration + DarkDuration * 0.5f)
	{
		AdvanceDay();
	}

	const float FadeInStartTime = FadeDuration + DarkDuration;
	if (SleepWidget)
	{
		const float Opacity = ElapsedTime < FadeInStartTime
			? ElapsedTime / FadeDuration
			: 1.0f - (ElapsedTime - FadeInStartTime) / FadeDuration;
		SleepWidget->UpdateTransition(FMath::Clamp(Opacity, 0.0f, 1.0f), ElapsedTime);
	}

	if (ElapsedTime >= FadeInStartTime + FadeDuration)
	{
		FinishSleep();
	}
}

void URootSleepComponent::AdvanceDay()
{
	bDayAdvanced = true;

	if (ARootGameMode* RootGameMode = GetWorld()->GetAuthGameMode<ARootGameMode>())
	{
		if (bReturnToBase)
		{
			RootGameMode->ReturnToBase(Cast<AController>(GetOwner()));
		}

		RootGameMode->AdvanceDay();
		URootQuestComponent::Report(this, ERootQuestGoal::Sleep);
		GetWorld()->GetSubsystem<URootSaveSubsystem>()->SaveProgress();
	}

	if (SleepWidget)
	{
		SleepWidget->SetDay(GetCurrentDay());
	}
}

void URootSleepComponent::FinishSleep()
{
	bSleeping = false;
	SetComponentTickEnabled(false);
	SetPawnInputEnabled(true);

	if (SleepWidget)
	{
		SleepWidget->RemoveFromParent();
		SleepWidget = nullptr;
	}
}

void URootSleepComponent::SetPawnInputEnabled(bool bEnabled) const
{
	APlayerController* PlayerController = Cast<APlayerController>(GetOwner());
	APawn* Pawn = PlayerController ? PlayerController->GetPawn() : nullptr;
	if (!Pawn)
	{
		return;
	}

	if (bEnabled)
	{
		Pawn->EnableInput(PlayerController);
	}
	else
	{
		Pawn->DisableInput(PlayerController);
	}
}

int32 URootSleepComponent::GetCurrentDay() const
{
	const ARootGameState* RootGameState = GetWorld()->GetGameState<ARootGameState>();
	return RootGameState ? RootGameState->GetCurrentDay() : 1;
}
