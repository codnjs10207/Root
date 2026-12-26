#pragma once

#include "Building/RootBuilding.h"
#include "CoreMinimal.h"
#include "RootWindTurbine.generated.h"

class URootWeatherData;

// 바람으로 전력을 만드는 발전기. 강풍이 부는 날에는 날개가 빨리 돌며 훨씬 많이 만듦
UCLASS()
class ROOT_API ARootWindTurbine : public ARootBuilding
{
	GENERATED_BODY()

public:
	ARootWindTurbine();

	virtual void Tick(float DeltaSeconds) override;
	virtual float GetPowerSupply() const override;

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Building")
	TObjectPtr<UStaticMeshComponent> Blades;

	UPROPERTY(EditDefaultsOnly, Category = "Power", meta = (ClampMin = "0"))
	float PowerSupply = 1.0f;

	// 바람이 부는 날씨의 전력
	UPROPERTY(EditDefaultsOnly, Category = "Power", meta = (ClampMin = "0"))
	float WindyPowerSupply = 4.0f;

	// 1초에 날개가 도는 각도
	UPROPERTY(EditDefaultsOnly, Category = "Building", meta = (Units = "deg"))
	float SpinSpeed = 50.0f;

	UPROPERTY(EditDefaultsOnly, Category = "Building", meta = (Units = "deg"))
	float WindySpinSpeed = 420.0f;

private:
	bool IsWindy() const;

	float CurrentSpinSpeed = 0.0f;
};
