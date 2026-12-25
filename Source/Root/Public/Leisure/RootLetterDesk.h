#pragma once

#include "CoreMinimal.h"
#include "Leisure/RootActivitySpot.h"
#include "RootLetterDesk.generated.h"

class URootMenuWidget;

// 우체국의 분류 탁자. 겉봉에 적힌 곳을 읽고 편지를 세 상자에 나눠 담음
UCLASS()
class ROOT_API ARootLetterDesk : public ARootActivitySpot
{
	GENERATED_BODY()

protected:
	virtual void Perform(ARootCharacter& Visitor) override;

	// 하루에 나눠 담는 편지의 수
	UPROPERTY(EditAnywhere, Category = "Letter", meta = (ClampMin = "1"))
	int32 LetterCount = 5;

	UPROPERTY(EditAnywhere, Category = "Letter", meta = (ClampMin = "0"))
	int32 CoinsPerLetter = 10;

	// 모두 맞히면 더 받는 코인
	UPROPERTY(EditAnywhere, Category = "Letter", meta = (ClampMin = "0"))
	int32 PerfectCoins = 30;

private:
	void BuildMenu(URootMenuWidget& Menu, ARootCharacter& Visitor);
	void PutInBox(ARootCharacter& Visitor, int32 Box);

	// 오늘 나눌 편지의 번호
	TArray<int32> Letters;
	int32 Current = 0;
	int32 Correct = 0;
	bool bLastCorrect = false;
};
