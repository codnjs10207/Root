#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "RootChestDeposit.generated.h"

class URootHealthComponent;
class URootItemData;
class UStaticMeshComponent;

// 던전 바닥에 박혀 있는 낡은 보물 상자. 광석처럼 때려서 캐면 닫힌 상자째 떨어짐
UCLASS(NotPlaceable)
class ROOT_API ARootChestDeposit : public AActor
{
	GENERATED_BODY()

public:
	ARootChestDeposit();

	void SetItem(URootItemData* NewItem) { Item = NewItem; }

protected:
	virtual void BeginPlay() override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Chest")
	TObjectPtr<UStaticMeshComponent> Mesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Chest")
	TObjectPtr<UStaticMeshComponent> Lid;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Chest")
	TObjectPtr<URootHealthComponent> Health;

private:
	void HandleDepleted(AController* Miner);

	UPROPERTY(Transient)
	TObjectPtr<URootItemData> Item;
};
