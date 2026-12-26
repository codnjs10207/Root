#pragma once

#include "CoreMinimal.h"
#include "Festival/RootFestivalSpot.h"
#include "Leisure/RootLeisureComponent.h"
#include "RootFestivalStall.generated.h"

class URootBuildableData;

// 축제의 노점. 먹거리는 사면 그 자리에서 먹고, 장식은 축제 날에만 살 수 있음
UCLASS()
class ROOT_API ARootFestivalStall : public ARootFestivalSpot
{
	GENERATED_BODY()

public:
	ARootFestivalStall();

protected:
	virtual void BuildMenu(URootMenuWidget& Menu, ARootCharacter& Visitor) override;

	UPROPERTY(EditAnywhere, Category = "Stall")
	TArray<FRootTreat> Treats;

	UPROPERTY(EditAnywhere, Category = "Stall")
	TArray<TObjectPtr<URootBuildableData>> Decorations;

private:
	void Eat(ARootCharacter& Visitor, const FRootTreat& Treat);
	void BuyDecoration(ARootCharacter& Visitor, URootBuildableData& Decoration);

	TWeakObjectPtr<const URootMenuWidget> NoticeMenu;
	FText Notice;
};
