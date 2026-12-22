#pragma once

#include "CoreMinimal.h"
#include "Building/RootBuilding.h"
#include "RootConveyor.generated.h"

class UBoxComponent;

// 위에 놓인 아이템을 앞쪽으로 옮기는 컨베이어 벨트
UCLASS()
class ROOT_API ARootConveyor : public ARootBuilding
{
	GENERATED_BODY()

public:
	ARootConveyor();

	virtual void Tick(float DeltaTime) override;

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Conveyor")
	TObjectPtr<UBoxComponent> CarryArea;

	UPROPERTY(EditDefaultsOnly, Category = "Conveyor", meta = (ClampMin = "0", Units = "cm/s"))
	float Speed = 100.0f;
};
