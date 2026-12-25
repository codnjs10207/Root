#pragma once

#include "CoreMinimal.h"
#include "Leisure/RootActivitySpot.h"
#include "RootCardTable.generated.h"

// 마술 극장의 카드 탁자. 엎어 놓은 카드 석 장 중 하나를 뽑음
UCLASS()
class ROOT_API ARootCardTable : public ARootActivitySpot
{
	GENERATED_BODY()

protected:
	virtual void Perform(ARootCharacter& Visitor) override;

	// 카드 석 장에 적힌 코인. 뽑기 전에 섞음
	UPROPERTY(EditAnywhere, Category = "Card")
	TArray<int32> CardCoins = {150, 40, 0};

private:
	void Draw(ARootCharacter& Visitor, int32 Index);

	TArray<int32> Shuffled;
};
