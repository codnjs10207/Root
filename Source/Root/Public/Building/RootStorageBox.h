#pragma once

#include "CoreMinimal.h"
#include "Building/RootBuilding.h"
#include "Interaction/RootInteractable.h"
#include "TimerManager.h"
#include "RootStorageBox.generated.h"

class UBoxComponent;

// 옆에 떨어진 아이템을 빨아들여 보관하는 상자. 컨베이어 끝에 놓음
UCLASS()
class ROOT_API ARootStorageBox : public ARootBuilding, public IRootInteractable
{
	GENERATED_BODY()

public:
	ARootStorageBox();

	virtual void Interact(APawn* Interactor) override;
	virtual FText GetInteractionText(const APawn* Interactor) const override;

	virtual TArray<FRootItemStack> GetStoredItems() const override;
	virtual void RestoreStoredItems(const TArray<FRootItemStack>& Items) override;

protected:
	virtual void BeginPlay() override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Storage")
	TObjectPtr<UBoxComponent> CollectArea;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Storage")
	TObjectPtr<URootInventoryComponent> Storage;

private:
	void CollectItems();

	FTimerHandle CollectTimerHandle;
};
