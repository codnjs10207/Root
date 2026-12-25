#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Interaction/RootInteractable.h"
#include "RootCommunicator.generated.h"

class UPointLightComponent;
class UStaticMeshComponent;

// 집 구석에 붙어 있는 고철 통신기. 집의 다른 것과 달리 옮기거나 철거할 수 없음
UCLASS()
class ROOT_API ARootCommunicator : public AActor, public IRootInteractable
{
	GENERATED_BODY()

public:
	ARootCommunicator();

	virtual void Interact(APawn* Interactor) override;
	virtual FText GetInteractionText(const APawn* Interactor) const override;

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Communicator")
	TObjectPtr<UStaticMeshComponent> Mesh;

	// 모니터의 불빛
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Communicator")
	TObjectPtr<UPointLightComponent> ScreenLight;
};
