#include "DayCycle/RootBatteryComponent.h"

#include "Core/RootGameState.h"
#include "DayCycle/RootSleepComponent.h"
#include "Engine/World.h"
#include "GameFramework/PlayerState.h"
#include "Player/RootPlayerController.h"

#define LOCTEXT_NAMESPACE "RootBatteryComponent"

URootBatteryComponent::URootBatteryComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
}

void URootBatteryComponent::BeginPlay()
{
	Super::BeginPlay();

	if (ARootGameState* RootGameState = GetWorld()->GetGameState<ARootGameState>())
	{
		RootGameState->OnDayChanged.AddDynamic(this, &URootBatteryComponent::HandleDayChanged);
	}
}

void URootBatteryComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	const APlayerState* PlayerState = Cast<APlayerState>(GetOwner());
	const ARootPlayerController* PlayerController =
		PlayerState ? Cast<ARootPlayerController>(PlayerState->GetPlayerController()) : nullptr;
	if (!PlayerController || PlayerController->GetSleepComponent()->IsSleeping())
	{
		return;
	}

	Consume(DeltaTime / DayLength);

	if (!bLowChargeWarned && ChargeRatio <= LowChargeRatio)
	{
		bLowChargeWarned = true;
		ARootPlayerController::ShowMessageTo(PlayerController->GetPawn(),
			LOCTEXT("LowCharge", "배터리가 얼마 남지 않았습니다. 침대에서 충전하세요"));
	}

	if (ChargeRatio <= 0.0f)
	{
		PlayerController->GetSleepComponent()->StartSleep(true);
	}
}

void URootBatteryComponent::Consume(float Ratio)
{
	ChargeRatio = FMath::Max(ChargeRatio - Ratio, 0.0f);
}

void URootBatteryComponent::Charge(float Ratio)
{
	ChargeRatio = FMath::Min(ChargeRatio + Ratio, 1.0f);
	bLowChargeWarned = ChargeRatio <= LowChargeRatio;
}

void URootBatteryComponent::HandleDayChanged(int32 NewDay)
{
	ChargeRatio = 1.0f;
	bLowChargeWarned = false;
}

#undef LOCTEXT_NAMESPACE
