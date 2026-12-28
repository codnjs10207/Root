#pragma once

#include "CoreMinimal.h"
#include "Building/RootBuilding.h"
#include "TimerManager.h"
#include "RootFieldMachine.generated.h"

class ARootFarmTile;

// 전력이 있는 동안 주변 농사 타일에 주기적으로 일하는 시설의 공통 부분
UCLASS(Abstract)
class ROOT_API ARootFieldMachine : public ARootBuilding
{
	GENERATED_BODY()

public:
	ARootFieldMachine();

	virtual float GetRangeHalfSize() const override { return WorkHalfSize; }
	virtual bool WorksOnFarmTiles() const override { return true; }

protected:
	virtual void BeginPlay() override;

	// 전력이 있어 일을 시작할 때마다 한 번 호출
	virtual void OnWorkStarted() {}

	virtual void WorkOnTile(ARootFarmTile& Tile) PURE_VIRTUAL(ARootFieldMachine::WorkOnTile, );

	// 일하는 네모의 절반 크기. 250이면 시설을 가운데 둔 5x5칸
	UPROPERTY(EditDefaultsOnly, Category = "Machine", meta = (ClampMin = "0", Units = "cm"))
	float WorkHalfSize = 250.0f;

	UPROPERTY(EditDefaultsOnly, Category = "Machine", meta = (ClampMin = "0.5", Units = "s"))
	float WorkInterval = 5.0f;

private:
	void Work();

	FTimerHandle WorkTimerHandle;
};
