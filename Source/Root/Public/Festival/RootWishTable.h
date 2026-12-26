#pragma once

#include "CoreMinimal.h"
#include "Festival/RootFestivalSpot.h"
#include "RootWishTable.generated.h"

class UStaticMesh;

// 등에 적는 소원 하나
USTRUCT(BlueprintType)
struct FRootWish
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Category = "Wish")
	FText Name;

	UPROPERTY(EditAnywhere, Category = "Wish")
	FText Description;

	// 등을 띄운 뒤의 글
	UPROPERTY(EditAnywhere, Category = "Wish", meta = (MultiLine = "true"))
	FText Result;

	UPROPERTY(EditAnywhere, Category = "Wish")
	TArray<FRootItemStack> Items;

	// 만난 적이 있는 주민 모두와 친해지는 만큼
	UPROPERTY(EditAnywhere, Category = "Wish", meta = (ClampMin = "0"))
	int32 BondPoints = 0;

	UPROPERTY(EditAnywhere, Category = "Wish")
	TObjectPtr<UStaticMesh> Lantern;
};

// 등불 축제의 소원 탁자. 소원 하나를 골라 등을 하늘로 띄움
UCLASS()
class ROOT_API ARootWishTable : public ARootFestivalSpot
{
	GENERATED_BODY()

protected:
	virtual void BuildMenu(URootMenuWidget& Menu, ARootCharacter& Visitor) override;

	UPROPERTY(EditAnywhere, Category = "Wish")
	TArray<FRootWish> Wishes;

private:
	void MakeWish(ARootCharacter& Visitor, int32 Index);
};
