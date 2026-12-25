#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "RootCommissionComponent.generated.h"

class ARootPlayerState;
class URootItemData;

// 중앙 관제소가 부탁할 수 있는 물건 하나
USTRUCT(BlueprintType)
struct FRootCommissionGoods
{
	GENERATED_BODY()

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Commission")
	TObjectPtr<URootItemData> Item;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Commission", meta = (ClampMin = "1"))
	int32 MinCount = 3;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Commission", meta = (ClampMin = "1"))
	int32 MaxCount = 8;
};

// 받은 의뢰 하나. 그대로 저장됨
USTRUCT()
struct FRootCommission
{
	GENERATED_BODY()

	UPROPERTY()
	TObjectPtr<URootItemData> Item;

	UPROPERTY()
	int32 Count = 0;

	UPROPERTY()
	int32 RewardCoins = 0;
};

// 의뢰 진행 상황. 그대로 저장됨
USTRUCT()
struct FRootCommissionState
{
	GENERATED_BODY()

	UPROPERTY()
	TArray<FRootCommission> Commissions;

	// 오늘 광장 게시판에 붙어 있는 의뢰. 받으면 Commissions로 옮겨짐
	UPROPERTY()
	TArray<FRootCommission> BoardOffers;

	// 게시판을 마지막으로 새로 붙인 날
	UPROPERTY()
	int32 BoardDay = 0;

	// 의뢰를 한 번이라도 받았는지 여부. 일지의 의뢰 탭은 이때부터 보임
	UPROPERTY()
	bool bReceivedAny = false;

	// 일지에서 의뢰 탭을 안내했는지 여부
	UPROPERTY()
	bool bGuideShown = false;
};

// 중앙 관제소에서 통신기로 보내오는 납품 의뢰. GameState에 붙음
UCLASS(ClassGroup = (Root))
class ROOT_API URootCommissionComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	URootCommissionComponent();

	void SetGoods(const TArray<FRootCommissionGoods>& NewGoods) { Goods = NewGoods; }

	// 날이 바뀔 때마다 GameMode가 호출. 정해진 날에만 새 의뢰가 들어옴
	void HandleNewDay(int32 Day);

	const TArray<FRootCommission>& GetCommissions() const { return State.Commissions; }

	// 광장 게시판에 붙은 오늘의 의뢰. 그날 처음 볼 때 새로 붙임
	const TArray<FRootCommission>& GetBoardOffers(int32 Day);

	// 받아 둘 수 있는 의뢰가 이미 가득하면 false
	bool CanAcceptOffer() const { return State.Commissions.Num() < MaxAcceptedCommissions; }
	bool AcceptOffer(int32 Index);

	bool HasReceivedAny() const { return State.bReceivedAny; }
	bool NeedsGuide() const { return State.bReceivedAny && !State.bGuideShown; }
	void MarkGuideShown() { State.bGuideShown = true; }

	const FRootCommissionState& GetState() const { return State; }
	void RestoreState(const FRootCommissionState& SavedState);

	static bool CanDeliver(const ARootPlayerState& Player, const FRootCommission& Commission);

	// 가방의 물건을 보내고 보상을 받음. 물건이 모자라면 false 반환
	bool Deliver(ARootPlayerState& Player, int32 Index);

protected:
	// 새 의뢰가 들어오는 간격(일)
	UPROPERTY(EditDefaultsOnly, Category = "Commission", meta = (ClampMin = "1"))
	int32 DayInterval = 2;

	UPROPERTY(EditDefaultsOnly, Category = "Commission", meta = (ClampMin = "1"))
	int32 MaxCommissions = 3;

	// 게시판에서 받은 것까지 함께 가지고 있을 수 있는 수
	UPROPERTY(EditDefaultsOnly, Category = "Commission", meta = (ClampMin = "1"))
	int32 MaxAcceptedCommissions = 6;

	// 게시판에 하루에 붙는 의뢰의 수
	UPROPERTY(EditDefaultsOnly, Category = "Commission", meta = (ClampMin = "1"))
	int32 BoardOfferCount = 3;

	// 상인에게 파는 값에 곱하는 비율
	UPROPERTY(EditDefaultsOnly, Category = "Commission", meta = (ClampMin = "1"))
	float RewardScale = 1.8f;

private:
	// 받은 의뢰나 게시판에 없는 물건으로 새 의뢰를 만듦. 부탁할 물건이 없으면 false
	bool MakeCommission(FRootCommission& OutCommission) const;

	UPROPERTY(Transient)
	TArray<FRootCommissionGoods> Goods;

	UPROPERTY(Transient)
	FRootCommissionState State;
};
