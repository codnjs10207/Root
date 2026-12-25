#pragma once

#include "CoreMinimal.h"
#include "Leisure/RootActivitySpot.h"
#include "RootRadioDesk.generated.h"

class URootMenuWidget;

// 관제소의 무전기. 잡음 사이에서 신호가 오는 주파수를 찾음
UCLASS()
class ROOT_API ARootRadioDesk : public ARootActivitySpot
{
	GENERATED_BODY()

protected:
	virtual void Perform(ARootCharacter& Visitor) override;

	// 고를 수 있는 주파수의 수
	UPROPERTY(EditAnywhere, Category = "Radio", meta = (ClampMin = "2"))
	int32 ChannelCount = 9;

	UPROPERTY(EditAnywhere, Category = "Radio", meta = (ClampMin = "1"))
	int32 MaxTries = 3;

	UPROPERTY(EditAnywhere, Category = "Radio", meta = (ClampMin = "0"))
	int32 FoundCoins = 60;

	// 신호를 찾으면 들리는 말. 하나를 골라 들려줌
	UPROPERTY(EditAnywhere, Category = "Radio", meta = (MultiLine = "true"))
	TArray<FText> Messages;

private:
	void BuildMenu(URootMenuWidget& Menu, ARootCharacter& Visitor);
	void Tune(ARootCharacter& Visitor, int32 Channel);

	TSet<int32> Tried;
	int32 Target = 0;
	int32 LastChannel = INDEX_NONE;
};
