#pragma once

#include "CoreMinimal.h"
#include "Festival/RootFestivalSpot.h"
#include "RootHarvestContest.generated.h"

class URootBuildableData;

// 함께 겨루는 주민의 출품작
USTRUCT(BlueprintType)
struct FRootContestRival
{
	GENERATED_BODY()

	// 이름과 출품작 (예: 세라의 커다란 호박)
	UPROPERTY(EditAnywhere, Category = "Contest")
	FText Name;

	// 점수의 가장 낮은 값과 높은 값. 대회마다 그 사이에서 정해짐
	UPROPERTY(EditAnywhere, Category = "Contest")
	FIntPoint Score = FIntPoint(100, 200);
};

// 수확 대회의 심사대. 가방의 작물을 내고 주민들과 순위를 겨룸
UCLASS()
class ROOT_API ARootHarvestContest : public ARootFestivalSpot
{
	GENERATED_BODY()

protected:
	virtual void Perform(ARootCharacter& Visitor) override;
	virtual void BuildMenu(URootMenuWidget& Menu, ARootCharacter& Visitor) override;

	UPROPERTY(EditAnywhere, Category = "Contest")
	TArray<FRootContestRival> Rivals;

	// 낼 수 있는 작물의 종류와, 종류마다의 개수
	UPROPERTY(EditAnywhere, Category = "Contest", meta = (ClampMin = "1"))
	int32 MaxKinds = 3;

	UPROPERTY(EditAnywhere, Category = "Contest", meta = (ClampMin = "1"))
	int32 MaxCount = 5;

	// 종류가 하나 늘 때마다 점수에 더해지는 비율
	UPROPERTY(EditAnywhere, Category = "Contest", meta = (ClampMin = "0"))
	float VarietyBonus = 0.2f;

	UPROPERTY(EditAnywhere, Category = "Contest")
	TArray<int32> RankCoins = {400, 200, 120, 60};

	// 1등이 받는 장식
	UPROPERTY(EditAnywhere, Category = "Contest")
	TObjectPtr<URootBuildableData> Trophy;

private:
	void Toggle(ARootCharacter& Visitor, URootItemData& Crop);
	void Judge(ARootCharacter& Visitor);
	int32 GetScore() const;

	// 심사대에 올려 둔 작물. 심사를 받을 때 가방에서 빠짐
	UPROPERTY(Transient)
	TArray<FRootItemStack> Entries;
};
