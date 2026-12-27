#pragma once

#include "CoreMinimal.h"
#include "Core/RootDataAsset.h"
#include "Festival/RootFestival.h"
#include "Inventory/RootInventoryComponent.h"
#include "RootLetterData.generated.h"

class UTexture2D;

// 편지가 오게 되는 조건
UENUM(BlueprintType)
enum class ERootLetterTrigger : uint8
{
	Day UMETA(DisplayName = "정해진 날"),
	RestoredPower UMETA(DisplayName = "복구한 동력선 수"),
	SkyshipStage UMETA(DisplayName = "하늘선 단계"),
	Exhibits UMETA(DisplayName = "전시한 유물 수"),
	Festival UMETA(DisplayName = "다가오는 축제"),
	KeeperStory UMETA(DisplayName = "첫 관리인의 이야기를 모두 봄 (1)"),
	Friends UMETA(DisplayName = "하트 4칸 이상인 주민 수")
};

// 우체통으로 오는 편지 한 통
UCLASS(BlueprintType)
class ROOT_API URootLetterData : public URootDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Letter")
	FText SenderName;

	// 목록의 왼쪽에 보이는 얼굴
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Letter")
	TObjectPtr<UTexture2D> SenderFace;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Letter")
	FText Title;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Letter", meta = (MultiLine = "true"))
	FText Body;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Letter")
	ERootLetterTrigger Trigger = ERootLetterTrigger::Day;

	// 조건의 값이 이 수 이상이 된 다음 날 아침에 도착
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Letter", meta = (ClampMin = "1"))
	int32 RequiredValue = 1;

	// Trigger가 다가오는 축제일 때 초대하는 축제. 같은 축제가 열릴 때마다 다시 옴
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Letter", meta = (EditCondition = "Trigger == ERootLetterTrigger::Festival"))
	ERootFestival Festival = ERootFestival::None;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Gift", meta = (ClampMin = "0"))
	int32 GiftCoins = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Gift")
	TArray<FRootItemStack> GiftItems;

	bool HasGift() const { return GiftCoins > 0 || !GiftItems.IsEmpty(); }
};
