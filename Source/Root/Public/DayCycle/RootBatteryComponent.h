#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "RootBatteryComponent.generated.h"

// 플레이어 배터리. 하루 동안 시간에 따라 줄고, 다 닳으면 강제로 하루가 끝남
UCLASS(ClassGroup = (Root))
class ROOT_API URootBatteryComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	URootBatteryComponent();

	// 0(방전)부터 1(완전 충전)까지
	UFUNCTION(BlueprintPure, Category = "Battery")
	float GetChargeRatio() const { return ChargeRatio; }

	void Consume(float Ratio);
	void Charge(float Ratio);

protected:
	virtual void BeginPlay() override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	// 완전 충전에서 방전까지 걸리는 시간
	UPROPERTY(EditDefaultsOnly, Category = "Battery", meta = (ClampMin = "10", Units = "s"))
	float DayLength = 600.0f;

	// 이 비율 아래로 떨어지면 한 번 경고
	UPROPERTY(EditDefaultsOnly, Category = "Battery", meta = (ClampMin = "0", ClampMax = "1"))
	float LowChargeRatio = 0.2f;

private:
	UFUNCTION()
	void HandleDayChanged(int32 NewDay);

	float ChargeRatio = 1.0f;
	bool bLowChargeWarned = false;
};
