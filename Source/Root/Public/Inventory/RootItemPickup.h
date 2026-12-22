#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Interaction/RootInteractable.h"
#include "RootItemPickup.generated.h"

class URootItemData;
class UStaticMesh;
class UStaticMeshComponent;

// 바닥에 놓인 아이템. E키로 주우면 인벤토리에 들어감
UCLASS()
class ROOT_API ARootItemPickup : public AActor, public IRootInteractable
{
	GENERATED_BODY()

public:
	ARootItemPickup();

	virtual bool CanInteract(const APawn* Interactor) const override;
	virtual void Interact(APawn* Interactor) override;
	virtual FText GetInteractionText(const APawn* Interactor) const override;

protected:
	virtual void OnConstruction(const FTransform& Transform) override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Pickup")
	TObjectPtr<USceneComponent> SceneRoot;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Pickup")
	TObjectPtr<UStaticMeshComponent> Mesh;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pickup")
	TObjectPtr<URootItemData> Item;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pickup", meta = (ClampMin = "1"))
	int32 Count = 1;

private:
	UPROPERTY(Transient)
	TObjectPtr<UStaticMesh> PlaceholderMesh;
};
