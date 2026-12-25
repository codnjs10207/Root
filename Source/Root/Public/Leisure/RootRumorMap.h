#pragma once

#include "CoreMinimal.h"
#include "Leisure/RootActivitySpot.h"
#include "RootRumorMap.generated.h"

// 탐사대 본부의 벽 지도. 오늘 던전에 있는 것을 알려 줌
UCLASS()
class ROOT_API ARootRumorMap : public ARootActivitySpot
{
	GENERATED_BODY()

protected:
	virtual void Perform(ARootCharacter& Visitor) override;

private:
	// 지금 던전에 실제로 놓인 보물 상자와 광석을 말로 풀어 씀
	FText DescribeDungeon() const;
};
