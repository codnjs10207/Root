#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "RootBatteryComponent.generated.h"

// 플레이어 배터리. 공격과 대시에 쓰고 가만히 두면 천천히 충전됨. 다 닳으면 대시를 쓸 수 없음
UCLASS(ClassGroup = (Root))
class ROOT_API URootBatteryComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	URootBatteryComponent();

	// 0(방전)부터 1(완전 충전)까지
	UFUNCTION(BlueprintPure, Category = "Battery")
	float GetChargeRatio() const { return ChargeRatio; }

	bool HasCharge(float Ratio) const { return ChargeRatio >= Ratio; }
	void Consume(float Ratio);
	void Charge(float Ratio);

protected:
	virtual void BeginPlay() override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	// 방전에서 완전 충전까지 걸리는 시간
	UPROPERTY(EditDefaultsOnly, Category = "Battery", meta = (ClampMin = "1", Units = "s"))
	float RechargeTime = 120.0f;

	// 배터리를 쓴 뒤 다시 충전되기 시작할 때까지의 시간
	UPROPERTY(EditDefaultsOnly, Category = "Battery", meta = (ClampMin = "0", Units = "s"))
	float RechargeDelay = 1.5f;

	// 이 비율 아래로 떨어지면 한 번 경고
	UPROPERTY(EditDefaultsOnly, Category = "Battery", meta = (ClampMin = "0", ClampMax = "1"))
	float LowChargeRatio = 0.2f;

private:
	UFUNCTION()
	void HandleDayChanged(int32 NewDay);

	float ChargeRatio = 1.0f;
	float DelayLeft = 0.0f;
	bool bLowChargeWarned = false;
};
