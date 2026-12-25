#pragma once

#include "CoreMinimal.h"
#include "Leisure/RootActivitySpot.h"
#include "Leisure/RootLeisureComponent.h"
#include "RootTreatCounter.generated.h"

class URootMenuWidget;

// 찻집과 빵집의 계산대. 사면 손에 들고, 자리에 앉아서 먹거나 마심
UCLASS()
class ROOT_API ARootTreatCounter : public ARootActivitySpot
{
	GENERATED_BODY()

protected:
	virtual void Perform(ARootCharacter& Visitor) override;

	UPROPERTY(EditAnywhere, Category = "Treat")
	TArray<FRootTreat> Treats;

private:
	void BuildMenu(URootMenuWidget& Menu, ARootCharacter& Visitor);
	void Buy(ARootCharacter& Visitor, const FRootTreat& Treat);
};
