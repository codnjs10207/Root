#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "RootRepairPart.generated.h"

class UPointLightComponent;
class UStaticMeshComponent;

// 보일러 보스에게서 떨어지는 수리 부품. 다친 플레이어가 닿으면 바로 내구도를 채워 주고, 줍지 않으면 얼마 뒤 사라짐.
// 가방에 들어가지 않고 저장에도 남지 않음
UCLASS(NotPlaceable, Transient)
class ROOT_API ARootRepairPart : public AActor
{
	GENERATED_BODY()

public:
	ARootRepairPart();

	virtual void Tick(float DeltaSeconds) override;

protected:
	virtual void BeginPlay() override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "RepairPart")
	TObjectPtr<UStaticMeshComponent> Mesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "RepairPart")
	TObjectPtr<UPointLightComponent> Light;
};
