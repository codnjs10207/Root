#pragma once

#include "CoreMinimal.h"
#include "Blueprint/DragDropOperation.h"
#include "Blueprint/UserWidget.h"
#include "Inventory/RootInventoryComponent.h"
#include "RootItemGridWidget.generated.h"

class UDragDropOperation;
class UImage;
class UTextBlock;
class URootItemData;
class UUniformGridPanel;

// 가방에서 끌고 있는 아이템. 놓은 곳에서 SlotIndex의 칸을 옮기거나 비움
UCLASS()
class ROOT_API URootItemDragOperation : public UDragDropOperation
{
	GENERATED_BODY()

public:
	UPROPERTY(Transient)
	TObjectPtr<URootItemData> Item;

	int32 SlotIndex = INDEX_NONE;
};

// 두 번 눌러 옮길 수 있는 아이템 한 칸. 커서를 대면 이름과 설명이 뜸
UCLASS()
class ROOT_API URootItemTileWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	void SetStack(const FRootItemStack& NewStack);
	void SetOnDoubleClicked(TFunction<void()> NewOnDoubleClicked) { OnDoubleClicked = MoveTemp(NewOnDoubleClicked); }

	// 이 번호를 달고 끌 수 있게 함. 정하지 않으면 끌 수 없음
	void SetDragIndex(int32 NewDragIndex) { DragIndex = NewDragIndex; }

	// 끌어 온 아이템을 이 칸에 놓았을 때. 정하지 않으면 뒤의 창이 받음
	void SetOnDropped(TFunction<void(const URootItemDragOperation&)> NewOnDropped) { OnDropped = MoveTemp(NewOnDropped); }

	// 왼쪽 위의 작은 글. 퀵슬롯의 번호에 사용
	void SetCornerText(const FText& Text);

	// 고른 칸을 밝게 표시
	void SetHighlighted(bool bHighlighted);

protected:
	virtual void NativeOnInitialized() override;
	virtual FReply NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;
	virtual FReply NativeOnMouseButtonDoubleClick(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;
	virtual void NativeOnDragDetected(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent, UDragDropOperation*& OutOperation) override;
	virtual bool NativeOnDrop(const FGeometry& InGeometry, const FDragDropEvent& InDragDropEvent, UDragDropOperation* InOperation) override;

private:
	UPROPERTY(Transient)
	TObjectPtr<UImage> IconImage;

	// 아이콘이 없는 아이템의 이름
	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> NameText;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> CountText;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> CornerText;

	UPROPERTY(Transient)
	FRootItemStack Stack;

	TFunction<void()> OnDoubleClicked;
	TFunction<void(const URootItemDragOperation&)> OnDropped;
	int32 DragIndex = INDEX_NONE;
};

// 가방이나 상자의 내용을 칸으로 늘어놓은 판
UCLASS()
class ROOT_API URootItemGridWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	// 화면에 추가하기 전에 한 번 호출
	void Setup(int32 NewColumnCount, TFunction<void(int32)> NewOnDoubleClicked);

	// 칸을 끌 수 있게 하고, 다른 칸에 놓으면 알려 줌(끌어 온 칸, 놓은 칸). 화면에 추가하기 전에 호출
	void EnableDragging(TFunction<void(int32, int32)> NewOnMoved) { OnMoved = MoveTemp(NewOnMoved); }

	void SetStacks(const TArray<FRootItemStack>& Stacks);

protected:
	virtual void NativeOnInitialized() override;

private:
	UPROPERTY(Transient)
	TObjectPtr<UUniformGridPanel> Grid;

	UPROPERTY(Transient)
	TArray<TObjectPtr<URootItemTileWidget>> Tiles;

	// 누른 칸의 번호를 넘겨줌
	TFunction<void(int32)> OnDoubleClicked;
	TFunction<void(int32, int32)> OnMoved;
	int32 ColumnCount = 5;
};
