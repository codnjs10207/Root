#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerState.h"
#include "RootPlayerState.generated.h"

class URootInventoryComponent;

UCLASS()
class ROOT_API ARootPlayerState : public APlayerState
{
	GENERATED_BODY()

public:
	ARootPlayerState();

	UFUNCTION(BlueprintPure, Category = "Inventory")
	URootInventoryComponent* GetInventory() const { return Inventory; }

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Inventory")
	TObjectPtr<URootInventoryComponent> Inventory;
};
