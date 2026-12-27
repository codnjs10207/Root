#include "DayCycle/RootSleepComponent.h"

#include "Achievement/RootAchievements.h"
#include "Audio/RootAudioSubsystem.h"
#include "Blueprint/UserWidget.h"
#include "Combat/RootHealthComponent.h"
#include "Core/RootGameMode.h"
#include "Core/RootGameState.h"
#include "Core/RootPlayerState.h"
#include "DayCycle/RootBatteryComponent.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "Player/RootCharacter.h"
#include "Player/RootPlayerController.h"
#include "Quest/RootQuestComponent.h"
#include "Save/RootSaveSubsystem.h"
#include "UI/RootSleepWidget.h"

DEFINE_LOG_CATEGORY_STATIC(LogRootSleep, Log, All);

namespace
{
	// 다른 UI를 모두 덮는 순서
	constexpr int32 RootSleepWidgetZOrder = 100;

	// 도전과제에서 낮잠으로 보는 시각(분). 10시부터 16시까지
	constexpr float RootNapStartMinute = 600.0f;
	constexpr float RootNapEndMinute = 960.0f;
}

URootSleepComponent::URootSleepComponent()
{
	// 자는 동안에만 Tick 사용
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = false;
}

void URootSleepComponent::StartSleep()
{
	ARootPlayerController* PlayerController = Cast<ARootPlayerController>(GetOwner());
	if (bSleeping || !PlayerController || !PlayerController->IsLocalController())
	{
		return;
	}

	PlayerController->CloseModal();

	const ARootGameState* RootGameState = GetWorld()->GetGameState<ARootGameState>();
	if (RootGameState && FMath::IsWithin(RootGameState->GetMinuteOfDay(), RootNapStartMinute, RootNapEndMinute))
	{
		URootAchievements::Report(*this, RootDeed::DayNap);
	}

	bSleeping = true;
	bMorningCame = false;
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

	URootAudioSubsystem::Play(this, ERootSound::TitanStep);
}

void URootSleepComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	if (!bSleeping)
	{
		return;
	}

	ElapsedTime += DeltaTime;

	if (!bMorningCame && ElapsedTime >= FadeDuration + DarkDuration * 0.5f)
	{
		WakeUp();
	}

	const float FadeInStartTime = FadeDuration + DarkDuration;
	if (SleepWidget)
	{
		const float Opacity = ElapsedTime < FadeInStartTime
			? ElapsedTime / FadeDuration
			: 1.0f - (ElapsedTime - FadeInStartTime) / FadeDuration;
		SleepWidget->UpdateTransition(FMath::SmoothStep(0.0f, 1.0f, Opacity), ElapsedTime);
	}

	if (ElapsedTime >= FadeInStartTime + FadeDuration)
	{
		FinishSleep();
	}
}

void URootSleepComponent::WakeUp()
{
	bMorningCame = true;

	// 새벽에 자면 날짜가 바뀌지 않으므로 충전과 수리는 여기서 따로 함
	const APlayerController* PlayerController = Cast<APlayerController>(GetOwner());
	if (const ARootPlayerState* RootPlayerState = PlayerController->GetPlayerState<ARootPlayerState>())
	{
		RootPlayerState->GetBattery()->Charge(1.0f);
	}
	if (const ARootCharacter* RootCharacter = Cast<ARootCharacter>(PlayerController->GetPawn()))
	{
		RootCharacter->GetHealth()->RestoreFull();
	}

	if (ARootGameMode* RootGameMode = GetWorld()->GetAuthGameMode<ARootGameMode>())
	{
		RootGameMode->SkipToMorning();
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
