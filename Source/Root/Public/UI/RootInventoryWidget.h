#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "RootInventoryWidget.generated.h"

class URootInventoryComponent;
class URootInventorySlotWidget;
class UUniformGridPanel;

// I키로 여닫는 인벤토리 창
UCLASS(Abstract)
class ROOT_API URootInventoryWidget : public UUserWidget
{
	GENERATED_BODY()

protected:
	virtual void NativeOnInitialized() override;
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;

	// 칸 위젯이 채워지는 격자
	UPROPERTY(BlueprintReadOnly, Category = "Inventory", meta = (BindWidget))
	TObjectPtr<UUniformGridPanel> SlotGrid;

	UPROPERTY(EditDefaultsOnly, Category = "Inventory")
	TSubclassOf<URootInventorySlotWidget> SlotWidgetClass;

	UPROPERTY(EditDefaultsOnly, Category = "Inventory", meta = (ClampMin = "1"))
	int32 ColumnCount = 5;

private:
	URootInventoryComponent* GetInventory() const;
	void CreateSlotWidgets(int32 SlotCount);

	UFUNCTION()
	void HandleInventoryChanged();

	UPROPERTY(Transient)
	TArray<TObjectPtr<URootInventorySlotWidget>> SlotWidgets;
};
