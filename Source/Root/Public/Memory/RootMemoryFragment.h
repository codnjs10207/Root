#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Interaction/RootInteractable.h"
#include "RootMemoryFragment.generated.h"

class UBoxComponent;
class UPointLightComponent;
class URootMapMarkerComponent;
class UStaticMeshComponent;

// 거신에게서 떨어져 나온 기억 조각. 바닥에 닿은 자리에 놓으면 그 위에 떠서 천천히 돎
UCLASS()
class ROOT_API ARootMemoryFragment : public AActor, public IRootInteractable
{
	GENERATED_BODY()

public:
	ARootMemoryFragment();

	virtual void Tick(float DeltaSeconds) override;
	virtual void Interact(APawn* Interactor) override;
	virtual FText GetInteractionText(const APawn* Interactor) const override;

	// 하루가 지나도 찾지 못하면 지도에 표시
	void SetOnMap(bool bOnMap);

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Memory")
	TObjectPtr<UBoxComponent> Trigger;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Memory")
	TObjectPtr<UStaticMeshComponent> Shard;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Memory")
	TObjectPtr<UPointLightComponent> Glow;

private:
	UPROPERTY(Transient)
	TObjectPtr<URootMapMarkerComponent> MapMarker;
};
