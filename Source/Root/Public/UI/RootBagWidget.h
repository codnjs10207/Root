#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "RootBagWidget.generated.h"

class ARootPlayerState;
class UBorder;
class URootItemDragOperation;
class URootItemGridWidget;
class UTexture2D;
class UWidget;

// 끌어 온 아이템을 놓으면 버리는 쓰레기통
UCLASS()
class ROOT_API URootTrashWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	explicit URootTrashWidget(const FObjectInitializer& ObjectInitializer);

	void SetOnDropped(TFunction<void(const URootItemDragOperation&)> NewOnDropped) { OnDropped = MoveTemp(NewOnDropped); }

protected:
	virtual void NativeOnInitialized() override;
	virtual void NativeOnDragEnter(const FGeometry& InGeometry, const FDragDropEvent& InDragDropEvent, UDragDropOperation* InOperation) override;
	virtual void NativeOnDragLeave(const FDragDropEvent& InDragDropEvent, UDragDropOperation* InOperation) override;
	virtual bool NativeOnDrop(const FGeometry& InGeometry, const FDragDropEvent& InDragDropEvent, UDragDropOperation* InOperation) override;

private:
	// 아이템을 가져다 대면 밝게 표시
	void SetReady(bool bReady);

	UPROPERTY()
	TObjectPtr<UTexture2D> TrashTexture;

	UPROPERTY(Transient)
	TObjectPtr<UBorder> Panel;

	TFunction<void(const URootItemDragOperation&)> OnDropped;
};

// I 키로 여는 가방. 끌어서 칸을 옮기거나 퀵슬롯에 장착하고, 창 밖에 놓으면 바닥에 떨어뜨림
UCLASS()
class ROOT_API URootBagWidget : public UUserWidget
{
	GENERATED_BODY()

protected:
	virtual void NativeOnInitialized() override;
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;
	virtual bool NativeOnDrop(const FGeometry& InGeometry, const FDragDropEvent& InDragDropEvent, UDragDropOperation* InOperation) override;

private:
	ARootPlayerState* GetHolder() const;

	UFUNCTION()
	void Refresh();

	// 무기는 장착하고, 보물 상자는 창을 닫고 엶
	void UseSlot(int32 SlotIndex);
	void MoveSlot(int32 FromIndex, int32 ToIndex);
	void ThrowAway(int32 SlotIndex);
	void DropOnGround(int32 SlotIndex);

	UPROPERTY(Transient)
	TObjectPtr<UWidget> Window;

	UPROPERTY(Transient)
	TObjectPtr<UWidget> QuickSlots;

	UPROPERTY(Transient)
	TObjectPtr<URootItemGridWidget> Grid;
};
