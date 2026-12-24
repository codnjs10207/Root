#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "RootInventorySlotWidget.generated.h"

class UImage;
class UTextBlock;
struct FRootItemStack;

// 인벤토리 한 칸
UCLASS(Abstract)
class ROOT_API URootInventorySlotWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	void SetStack(const FRootItemStack& Stack);

protected:
	virtual void NativeOnInitialized() override;

	// 아이콘이 없는 아이템은 이름으로 표시
	UPROPERTY(BlueprintReadOnly, Category = "Inventory", meta = (BindWidget))
	TObjectPtr<UTextBlock> NameText;

	UPROPERTY(BlueprintReadOnly, Category = "Inventory", meta = (BindWidget))
	TObjectPtr<UTextBlock> CountText;

	UPROPERTY(BlueprintReadOnly, Category = "Inventory", meta = (BindWidget))
	TObjectPtr<UImage> IconImage;
};
