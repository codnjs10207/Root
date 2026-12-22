#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Interaction/RootInteractable.h"
#include "RootBed.generated.h"

class URootMapMarkerComponent;
class URootSleepComponent;
class UStaticMeshComponent;

// E키로 하루를 마치는 충전 침대
UCLASS()
class ROOT_API ARootBed : public AActor, public IRootInteractable
{
	GENERATED_BODY()

public:
	ARootBed();

	virtual bool CanInteract(const APawn* Interactor) const override;
	virtual void Interact(APawn* Interactor) override;
	virtual FText GetInteractionText(const APawn* Interactor) const override;

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Bed")
	TObjectPtr<USceneComponent> SceneRoot;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Bed")
	TObjectPtr<UStaticMeshComponent> Mesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Map")
	TObjectPtr<URootMapMarkerComponent> MapMarker;

private:
	static URootSleepComponent* GetSleepComponent(const APawn* Interactor);
};
