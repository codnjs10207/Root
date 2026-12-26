#pragma once

#include "CoreMinimal.h"
#include "Inventory/RootInventoryComponent.h"
#include "Resident/RootResidentData.h"
#include "RootTitanData.generated.h"

class URootBuildableData;

// 기억 조각이 떨어져 있는 곳
UENUM(BlueprintType)
enum class ERootMemoryPlace : uint8
{
	Farm UMETA(DisplayName = "농장"),
	Dungeon UMETA(DisplayName = "던전"),
	Heart UMETA(DisplayName = "심장 엔진의 방")
};

// 조각 하나를 찾는 곳과, 거신이 이야기를 들려준 뒤 주는 선물
USTRUCT(BlueprintType)
struct FRootMemory
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Memory")
	ERootMemoryPlace Place = ERootMemoryPlace::Farm;

	// 조각이 어디쯤 있는지 알려 주는 글
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Memory", meta = (MultiLine = "true"))
	FText Hint;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Gift")
	TArray<FRootItemStack> GiftItems;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Gift")
	TObjectPtr<URootBuildableData> GiftFurniture;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Gift", meta = (ClampMin = "0"))
	int32 GiftCoins = 0;
};

// 깨어난 거신의 얼굴과 말. Stories가 되찾는 기억이고, 일상 대화의 MinHearts는 되찾은 기억의 수
// BP_RootGameMode의 Titan에 등록
UCLASS(BlueprintType)
class ROOT_API URootTitanData : public URootResidentData
{
	GENERATED_BODY()

public:
	// Stories와 같은 순서, 같은 수
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Memory")
	TArray<FRootMemory> Memories;

	// 거신이 재채기를 하면 귀에서 굴러 나오는 물건
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Sneeze")
	FRootItemStack SneezeGift;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Sneeze", meta = (ClampMin = "1"))
	int32 SneezeDays = 3;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Sneeze")
	TArray<FRootTalkLine> SneezeLines;
};
