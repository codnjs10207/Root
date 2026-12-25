#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "RootStreetLamp.generated.h"

class UPointLightComponent;
class UStaticMeshComponent;

// 농장을 밝히는 가로등. 등이 +X 쪽으로 매달려 있음
UCLASS()
class ROOT_API ARootStreetLamp : public AActor
{
	GENERATED_BODY()

public:
	ARootStreetLamp();

protected:
	virtual void BeginPlay() override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Lamp")
	TObjectPtr<UStaticMeshComponent> Mesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Lamp")
	TObjectPtr<UPointLightComponent> LampLight;

private:
	// 가로등의 불은 밤에만 켬
	UFUNCTION()
	void HandleNightChanged(bool bNewNight);
};
