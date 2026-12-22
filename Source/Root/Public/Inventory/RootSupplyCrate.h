#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Interaction/RootInteractable.h"
#include "Inventory/RootInventoryComponent.h"
#include "RootSupplyCrate.generated.h"

class URootMapMarkerComponent;
class UStaticMeshComponent;

// 비행선이 남기고 간 보급 상자. 열면 내용물을 모두 받고 사라짐
UCLASS()
class ROOT_API ARootSupplyCrate : public AActor, public IRootInteractable
{
	GENERATED_BODY()

public:
	ARootSupplyCrate();

	virtual void Interact(APawn* Interactor) override;
	virtual FText GetInteractionText(const APawn* Interactor) const override;

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Crate")
	TObjectPtr<USceneComponent> SceneRoot;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Crate")
	TObjectPtr<UStaticMeshComponent> Mesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Map")
	TObjectPtr<URootMapMarkerComponent> MapMarker;

	UPROPERTY(EditAnywhere, Category = "Crate")
	TArray<FRootItemStack> Contents;
};
