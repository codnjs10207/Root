#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "RootChestWidget.generated.h"

class UHorizontalBox;
class URootInventoryComponent;
class URootItemGridWidget;
class UTextBlock;
class UVerticalBox;

// 왼쪽에 상자, 오른쪽에 내 가방을 놓고 두 번 눌러 물건을 옮기는 창
UCLASS()
class ROOT_API URootChestWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	// 화면에 추가하기 전에 호출
	void SetContents(const FText& NewTitle, URootInventoryComponent& NewChest, URootInventoryComponent& NewBag);

protected:
	virtual void NativeOnInitialized() override;
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;

private:
	UVerticalBox* AddWindow(UHorizontalBox& Row, const FText& Hint, TObjectPtr<UTextBlock>& OutTitle);
	void AddButton(UHorizontalBox& Buttons, const FText& Label, TFunction<void()> OnClicked);
	URootItemGridWidget* AddGrid(UVerticalBox& Column, TFunction<void(int32)> OnDoubleClicked);

	// From의 한 칸을 들어가는 만큼 옮김
	void MoveSlot(URootInventoryComponent* From, URootInventoryComponent* To, int32 SlotIndex);
	void TakeAll();
	void StoreMatching();
	void SortChest();

	UFUNCTION()
	void Refresh();

	TWeakObjectPtr<URootInventoryComponent> Chest;
	TWeakObjectPtr<URootInventoryComponent> Bag;
	FText Title;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> ChestTitle;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> BagTitle;

	UPROPERTY(Transient)
	TObjectPtr<URootItemGridWidget> ChestGrid;

	UPROPERTY(Transient)
	TObjectPtr<URootItemGridWidget> BagGrid;
};
