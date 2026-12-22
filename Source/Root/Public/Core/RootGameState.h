#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameStateBase.h"
#include "RootGameState.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FRootDayChangedSignature, int32, NewDay);

UCLASS()
class ROOT_API ARootGameState : public AGameStateBase
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintPure, Category = "Day")
	int32 GetCurrentDay() const { return CurrentDay; }

	// 하루를 넘기고 작물 등에 알림
	void AdvanceDay();

	UPROPERTY(BlueprintAssignable, Category = "Day")
	FRootDayChangedSignature OnDayChanged;

private:
	UPROPERTY(Transient)
	int32 CurrentDay = 1;
};
