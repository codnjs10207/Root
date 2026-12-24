#pragma once

#include "CoreMinimal.h"
#include "Building/RootFieldMachine.h"
#include "TimerManager.h"
#include "RootSprinkler.generated.h"

class URootEmitterComponent;

// 주변의 마른 작물에 윤활유를 뿌리는 시설
UCLASS()
class ROOT_API ARootSprinkler : public ARootFieldMachine
{
	GENERATED_BODY()

public:
	ARootSprinkler();

protected:
	virtual void OnWorkStarted() override;
	virtual void WorkOnTile(ARootFarmTile& Tile) override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Sprinkler")
	TObjectPtr<URootEmitterComponent> Spray;

	// 일할 때마다 윤활유를 뿜는 시간
	UPROPERTY(EditDefaultsOnly, Category = "Sprinkler", meta = (ClampMin = "0.1", Units = "s"))
	float SprayDuration = 2.5f;

private:
	void StopSpray();

	FTimerHandle SprayTimerHandle;
};
