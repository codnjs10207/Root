#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "RootQuickSlotWidget.generated.h"

class URootArmoryComponent;
class URootItemTileWidget;

// 1~4 키로 고르는 무기 퀵슬롯. 화면 아래와 가방 창에서 함께 씀
UCLASS()
class ROOT_API URootQuickSlotWidget : public UUserWidget
{
	GENERATED_BODY()

protected:
	virtual void NativeOnInitialized() override;
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;

private:
	URootArmoryComponent* GetArmory() const;
	void Refresh();

	UPROPERTY(Transient)
	TArray<TObjectPtr<URootItemTileWidget>> Tiles;

	int32 ShownSlot = INDEX_NONE;
};
