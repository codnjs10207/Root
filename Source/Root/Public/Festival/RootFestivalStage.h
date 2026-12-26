#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "RootFestivalStage.generated.h"

enum class ERootFestival : uint8;

// 광장을 축제의 모습으로 바꿈. 같은 맵에서 축제 태그가 붙은 액터를 날짜에 맞춰 보이거나 숨김
// 태그는 FestivalDay_Lantern(당일)이나 FestivalNotice_Lantern(7일 전부터 당일까지)처럼 적음
UCLASS()
class ROOT_API ARootFestivalStage : public AActor
{
	GENERATED_BODY()

public:
	ARootFestivalStage();

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	struct FProp
	{
		TWeakObjectPtr<AActor> Actor;
		ERootFestival Festival;
		bool bNotice;
	};

	void Refresh(int32 Day);

	UFUNCTION()
	void HandleDayChanged(int32 NewDay);

	TArray<FProp> Props;
};
