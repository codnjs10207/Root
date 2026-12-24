#pragma once

#include "CoreMinimal.h"
#include "Building/RootBuilding.h"
#include "RootConveyor.generated.h"

class UBoxComponent;
class UInstancedStaticMeshComponent;

// 위에 놓인 아이템을 앞쪽으로 옮기는 컨베이어 벨트
UCLASS()
class ROOT_API ARootConveyor : public ARootBuilding
{
	GENERATED_BODY()

public:
	ARootConveyor();

	virtual void Tick(float DeltaTime) override;

protected:
	virtual void BeginPlay() override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Conveyor")
	TObjectPtr<UBoxComponent> CarryArea;

	// 벨트를 이루는 쇠판. 두 축 사이를 도는 고리를 따라 움직임
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Conveyor")
	TObjectPtr<UInstancedStaticMeshComponent> Belt;

	UPROPERTY(EditDefaultsOnly, Category = "Conveyor", meta = (ClampMin = "0", Units = "cm/s"))
	float Speed = 100.0f;

private:
	void UpdateBelt();

	TArray<FTransform> SlatTransforms;

	// 벨트가 돈 거리
	float BeltOffset = 0.0f;
};
