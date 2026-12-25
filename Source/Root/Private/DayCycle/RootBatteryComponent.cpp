#include "DayCycle/RootBatteryComponent.h"

#include "Core/RootGameState.h"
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

	DelayLeft -= DeltaTime;
	if (DelayLeft <= 0.0f && ChargeRatio < 1.0f)
	{
		Charge(DeltaTime / RechargeTime);
	}
}

void URootBatteryComponent::Consume(float Ratio)
{
	ChargeRatio = FMath::Max(ChargeRatio - Ratio, 0.0f);
	DelayLeft = RechargeDelay;

	const APlayerState* PlayerState = Cast<APlayerState>(GetOwner());
	if (PlayerState && !bLowChargeWarned && ChargeRatio <= LowChargeRatio)
	{
		bLowChargeWarned = true;
		ARootPlayerController::ShowMessageTo(PlayerState->GetPawn(),
			LOCTEXT("LowCharge", "배터리가 얼마 남지 않았습니다. 잠시 기다리면 충전됩니다"));
	}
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
