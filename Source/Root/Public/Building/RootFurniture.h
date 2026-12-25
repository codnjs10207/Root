#pragma once

#include "CoreMinimal.h"
#include "Building/RootBuilding.h"
#include "RootFurniture.generated.h"

class UPointLightComponent;

// 상점에서 산 가구와 농장 장식. 모습, 불빛, 밟고 지나갈 수 있는지는 RootBuildableData에서 정함
UCLASS()
class ROOT_API ARootFurniture : public ARootBuilding
{
	GENERATED_BODY()

public:
	ARootFurniture();

	virtual void Tick(float DeltaSeconds) override;

protected:
	virtual void BeginPlay() override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Furniture")
	TObjectPtr<UPointLightComponent> Light;

	// 풍차의 날개처럼 도는 부분. SpinMesh가 없는 가구에서는 숨어 있음
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Furniture")
	TObjectPtr<UStaticMeshComponent> Spinner;
};
