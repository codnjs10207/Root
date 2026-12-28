#pragma once

#include "CoreMinimal.h"
#include "Building/RootFieldMachine.h"
#include "RootSprinkler.generated.h"

class URootSprinklerSprayComponent;

// 주변의 마른 작물에 윤활유를 뿌리는 시설. 머리가 높아 밑에 작물이나 자동 수확기를 함께 둘 수 있음
UCLASS()
class ROOT_API ARootSprinkler : public ARootFieldMachine
{
	GENERATED_BODY()

public:
	ARootSprinkler();

	virtual const UStaticMeshComponent* GetMovingMesh() const override { return Rotor; }
	virtual bool CanShareTile(const ARootBuilding& Other) const override;
	virtual bool LeavesRoomForCrop(const FVector& Offset) const override;

protected:
	virtual void BeginPlay() override;
	virtual void OnWorkStarted() override;
	virtual void WorkOnTile(ARootFarmTile& Tile) override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Sprinkler")
	TObjectPtr<UStaticMeshComponent> Rotor;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Sprinkler")
	TObjectPtr<URootSprinklerSprayComponent> OilSpray;

	// 일할 때마다 윤활유를 뿜는 시간
	UPROPERTY(EditDefaultsOnly, Category = "Sprinkler", meta = (ClampMin = "0.1", Units = "s"))
	float SprayDuration = 2.5f;
};
