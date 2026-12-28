#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "RootChestSpawner.generated.h"

class ARootChestDeposit;
class URootItemData;

// 던전의 정해진 자리 중 한 곳에 가끔 보물 상자를 놓음. 던전 바닥의 한가운데에 하나만 놓고 사용
UCLASS()
class ROOT_API ARootChestSpawner : public AActor
{
	GENERATED_BODY()

public:
	ARootChestSpawner();

	// 지금 놓인 상자의 자리. 없으면 false. 그대로 저장됨
	bool GetChestLocation(FVector& OutLocation) const;
	void PlaceChest(const FVector& Location);

	// 저장된 자리에 다시 놓음. 그 자리가 막혔으면 다른 빈자리로 옮김
	void RestoreChest(const FVector& SavedLocation);

protected:
	virtual void BeginPlay() override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Chest")
	TObjectPtr<USceneComponent> SceneRoot;

	UPROPERTY(EditAnywhere, Category = "Chest")
	TObjectPtr<URootItemData> ChestItem;

	// 하루가 지날 때마다 나타날 확률. 0.15면 날마다 15%
	UPROPERTY(EditAnywhere, Category = "Chest", meta = (ClampMin = "0", ClampMax = "1"))
	float DailyChance = 0.15f;

private:
	UFUNCTION()
	void HandleDayChanged(int32 NewDay);

	UPROPERTY(Transient)
	TObjectPtr<ARootChestDeposit> Deposit;
};
