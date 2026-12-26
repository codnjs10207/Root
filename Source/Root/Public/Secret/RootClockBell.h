#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "RootClockBell.generated.h"

class URootResidentData;
class USoundAttenuation;
class USoundBase;

// 광장의 시계 종. 주인의 마지막 이야기를 보기 전에는 늘 늦고 둔한 소리로 울림
UCLASS()
class ROOT_API ARootClockBell : public AActor
{
	GENERATED_BODY()

public:
	ARootClockBell();

	virtual void Tick(float DeltaSeconds) override;

protected:
	// 종을 돌보는 주민 (태오)
	UPROPERTY(EditAnywhere, Category = "Bell")
	TObjectPtr<URootResidentData> Keeper;

	// 주인의 마지막 선택이 이 번호이면 종을 정각에 맞춤
	UPROPERTY(EditAnywhere, Category = "Bell", meta = (ClampMin = "0"))
	int32 OnTimeChoice = 0;

	UPROPERTY(EditAnywhere, Category = "Bell")
	TObjectPtr<USoundBase> DullSound;

	UPROPERTY(EditAnywhere, Category = "Bell")
	TObjectPtr<USoundBase> ClearSound;

	// 광장 어디에서나 들리도록 다른 소리보다 멀리 퍼짐
	UPROPERTY()
	TObjectPtr<USoundAttenuation> Reach;

	// 종이 울리는 시각
	UPROPERTY(EditAnywhere, Category = "Bell")
	TArray<int32> Hours = { 6, 9, 12, 15, 18, 21 };

	// 정각보다 늦게 울리는 시간(분)
	UPROPERTY(EditAnywhere, Category = "Bell", meta = (ClampMin = "0"))
	float LateMinutes = 7.0f;

private:
	bool IsRepaired() const;
	float GetDelay() const;

	// 지난번에 확인한 시각. 0보다 작으면 아직 없음
	float LastMinute = -1.0f;
};
