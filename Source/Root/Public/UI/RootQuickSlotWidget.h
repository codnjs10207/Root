#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "RootQuickSlotWidget.generated.h"

class URootArmoryComponent;
class URootItemTileWidget;

// 무기 바꾸기 키로 고르는 무기 퀵슬롯. 화면 아래와 가방 창에서 함께 씀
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
	void RefreshKeys();
	void Refresh();

	UPROPERTY(Transient)
	TArray<TObjectPtr<URootItemTileWidget>> Tiles;

	// 켜진 칸. 무기를 넣었으면 INDEX_NONE
	TOptional<int32> ShownSlot;
};
