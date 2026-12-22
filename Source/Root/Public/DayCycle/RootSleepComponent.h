#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "RootSleepComponent.generated.h"

class URootSleepWidget;
class USoundBase;

// 플레이어 컨트롤러에 붙어 수면 연출(암전, 날짜 변경, 아침)을 진행
UCLASS(ClassGroup = (Root))
class ROOT_API URootSleepComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	URootSleepComponent();

	// bForced는 침대가 아닌 곳에서 방전된 경우. 자는 동안 베이스캠프로 옮겨짐
	void StartSleep(bool bForced = false);

	UFUNCTION(BlueprintPure, Category = "Sleep")
	bool IsSleeping() const { return bSleeping; }

protected:
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	UPROPERTY(EditDefaultsOnly, Category = "Sleep")
	TSubclassOf<URootSleepWidget> SleepWidgetClass;

	// 거신이 걸어가는 발소리. 비워 두면 소리 없이 진행
	UPROPERTY(EditDefaultsOnly, Category = "Sleep")
	TObjectPtr<USoundBase> TravelSound;

	// 어두워지는 시간과 밝아지는 시간에 똑같이 적용
	UPROPERTY(EditDefaultsOnly, Category = "Sleep", meta = (ClampMin = "0.1", Units = "s"))
	float FadeDuration = 1.0f;

	// 화면이 완전히 어두운 시간. 절반이 지났을 때 날짜가 바뀜
	UPROPERTY(EditDefaultsOnly, Category = "Sleep", meta = (ClampMin = "0", Units = "s"))
	float DarkDuration = 2.5f;

private:
	void AdvanceDay();
	void FinishSleep();
	void SetPawnInputEnabled(bool bEnabled) const;
	int32 GetCurrentDay() const;

	UPROPERTY(Transient)
	TObjectPtr<URootSleepWidget> SleepWidget;

	float ElapsedTime = 0.0f;
	bool bSleeping = false;
	bool bDayAdvanced = false;
	bool bReturnToBase = false;
};
