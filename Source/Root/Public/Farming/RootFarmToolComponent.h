#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Inventory/RootInventoryComponent.h"
#include "RootFarmToolComponent.generated.h"

class ARootPlayerState;

// 농사 도구 강화 한 단계
USTRUCT(BlueprintType)
struct FRootFarmToolTier
{
	GENERATED_BODY()

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Farming")
	FText DisplayName;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Farming")
	TArray<FRootItemStack> Cost;

	// 바라보는 칸에서 이만큼 떨어진 칸까지 함께 작업. 1이면 3 x 3칸
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Farming", meta = (ClampMin = "0", ClampMax = "5"))
	int32 WorkRange = 1;
};

// 농사 도구의 강화 단계와 작업 범위. 현재 단계는 PlayerState에 저장
UCLASS(ClassGroup = (Root), meta = (BlueprintSpawnableComponent))
class ROOT_API URootFarmToolComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	URootFarmToolComponent();

	int32 GetWorkRange() const;

	// 더 강화할 수 없으면 nullptr
	const FRootFarmToolTier* GetNextTier() const;
	void Upgrade();

protected:
	// 강화 순서대로 등록
	UPROPERTY(EditDefaultsOnly, Category = "Farming")
	TArray<FRootFarmToolTier> Tiers;

private:
	ARootPlayerState* GetRootPlayerState() const;
};
