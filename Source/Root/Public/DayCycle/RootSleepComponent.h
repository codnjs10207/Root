#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "RootSleepComponent.generated.h"

class URootSleepWidget;

// 플레이어 컨트롤러에 붙어 수면 연출(암전, 날짜 변경, 아침)을 진행
UCLASS(ClassGroup = (Root))
class ROOT_API URootSleepComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	URootSleepComponent();

	void StartSleep();

	UFUNCTION(BlueprintPure, Category = "Sleep")
	bool IsSleeping() const { return bSleeping; }

protected:
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	UPROPERTY(EditDefaultsOnly, Category = "Sleep")
	TSubclassOf<URootSleepWidget> SleepWidgetClass;

	// 어두워지는 시간과 밝아지는 시간에 똑같이 적용
	UPROPERTY(EditDefaultsOnly, Category = "Sleep", meta = (ClampMin = "0.1", Units = "s"))
	float FadeDuration = 1.0f;

	// 화면이 완전히 어두운 시간. 절반이 지났을 때 아침이 됨
	UPROPERTY(EditDefaultsOnly, Category = "Sleep", meta = (ClampMin = "0", Units = "s"))
	float DarkDuration = 2.5f;

private:
	// 아침으로 건너뛰고 충전과 수리를 마친 뒤 저장
	void WakeUp();
	void FinishSleep();
	void SetPawnInputEnabled(bool bEnabled) const;
	int32 GetCurrentDay() const;

	UPROPERTY(Transient)
	TObjectPtr<URootSleepWidget> SleepWidget;

	float ElapsedTime = 0.0f;
	bool bSleeping = false;
	bool bMorningCame = false;
};
