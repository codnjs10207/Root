#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Inventory/RootInventoryComponent.h"
#include "RootShopWidget.generated.h"

class ARootMerchant;
class ARootPlayerState;
class UPanelWidget;
class URootBuildableData;
class URootButton;
class URootItemGridWidget;
class URootPromptWidget;
class UScrollBox;
class UTextBlock;
class UTexture2D;
class UVerticalBox;
class UWidget;
enum class ERootMerchantGesture : uint8;

// 왼쪽에는 말을 거는 상인, 오른쪽에는 구매, 가구, 판매 탭이 있는 상점 창
UCLASS()
class ROOT_API URootShopWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	explicit URootShopWidget(const FObjectInitializer& ObjectInitializer);

	// 화면에 추가하기 전에 호출
	void SetMerchant(ARootMerchant* NewMerchant);

protected:
	virtual void NativeOnInitialized() override;
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;

private:
	enum class ETab : uint8
	{
		Buy,
		Furniture,
		Sell,
		Count
	};

	ARootPlayerState* GetCustomer() const;
	void Say(ERootMerchantGesture Gesture, const FText& Line);

	UWidget* CreateTitleRow();
	UWidget* CreateSellPanel();
	void ShowTab(ETab NewTab);

	// 지금 탭의 목록과 코인을 새로 그림
	void Refresh();
	void RefreshBuyList();
	void RefreshFurnitureList();
	void RefreshSellPanel();

	void AddListHeader(UScrollBox& List, const FText& Text);
	void AddGoods(const FText& Name, const FText& Note, UTexture2D* Icon, int32 Price, bool bAvailable, TFunction<void()> OnPressed);
	UPanelWidget* CreateRow(const FText& Name, const FText& Note, UTexture2D* Icon, int32 Price);

	// 가방에서 판매 리스트에 올린 것을 뺀 모습
	TArray<FRootItemStack> GetRemainingStacks() const;
	int32 GetListedCount() const;
	int32 GetListedPrice() const;
	void PickForSale(int32 SlotIndex);
	void AddToSellList(URootItemData* Item, int32 Count);
	void AskSellAll();
	void SellAll();

	UPROPERTY(Transient)
	TWeakObjectPtr<ARootMerchant> Merchant;

	UPROPERTY()
	TObjectPtr<UTexture2D> CoinTexture;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> KeeperText;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> LineText;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> TitleText;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> CoinText;

	// ETab 순서
	UPROPERTY(Transient)
	TArray<TObjectPtr<URootButton>> TabButtons;

	// 구매 탭과 가구 탭이 함께 쓰는 목록
	UPROPERTY(Transient)
	TObjectPtr<UScrollBox> GoodsList;

	UPROPERTY(Transient)
	TObjectPtr<UWidget> SellPanel;

	UPROPERTY(Transient)
	TObjectPtr<UScrollBox> SellRows;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> SellTotalText;

	UPROPERTY(Transient)
	TObjectPtr<URootButton> SellButton;

	UPROPERTY(Transient)
	TObjectPtr<URootItemGridWidget> BagGrid;

	UPROPERTY(Transient)
	TObjectPtr<URootPromptWidget> Prompt;

	// 판매 리스트. 확정하기 전까지 실제 가방에는 그대로 남아 있어, 창을 닫아도 잃지 않음
	UPROPERTY(Transient)
	TArray<FRootItemStack> SellList;

	ETab CurrentTab = ETab::Buy;
};
