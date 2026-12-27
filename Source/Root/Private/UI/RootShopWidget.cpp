#include "UI/RootShopWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Building/RootBuildableData.h"
#include "Components/Border.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/Image.h"
#include "Components/ScrollBox.h"
#include "Components/ScrollBoxSlot.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Core/RootKeys.h"
#include "Core/RootPlayerState.h"
#include "Engine/Texture2D.h"
#include "Inventory/RootItemData.h"
#include "Player/RootPlayerController.h"
#include "Shop/RootMerchant.h"
#include "UI/RootButton.h"
#include "UI/RootItemGridWidget.h"
#include "UI/RootPromptWidget.h"
#include "UI/RootUIMotion.h"
#include "UI/RootUIStyle.h"
#include "UObject/ConstructorHelpers.h"

#define LOCTEXT_NAMESPACE "RootShopWidget"

namespace
{
	constexpr int32 RootShopBagColumns = 8;
	constexpr float RootGoodsIconSize = 64.0f;
	constexpr float RootShopCoinSize = 26.0f;

	const FLinearColor RootSpeechColor = FLinearColor::FromSRGBColor(FColor(24, 17, 12, 205));
	const FLinearColor RootSpeechOutline = FLinearColor::FromSRGBColor(FColor(190, 140, 70));
	const FLinearColor RootIconPlateColor = FLinearColor::FromSRGBColor(FColor(104, 116, 126));
	const FLinearColor RootNoteColor = FLinearColor::FromSRGBColor(FColor(190, 172, 140));

	void PlaceInRow(UHorizontalBox& Row, UWidget* Widget, float Gap, bool bFill = false)
	{
		UHorizontalBoxSlot* RowSlot = Row.AddChildToHorizontalBox(Widget);
		RowSlot->SetPadding(FMargin(0.0f, 0.0f, Gap, 0.0f));
		RowSlot->SetVerticalAlignment(VAlign_Center);
		if (bFill)
		{
			RowSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
		}
	}

	// 물건 그림이 어두운 줄에 묻히지 않도록 밝은 칸에 담음
	UWidget* CreateGoodsIcon(UWidgetTree& WidgetTree, UTexture2D* Icon)
	{
		return URootUIStyle::CreatePanel(WidgetTree, *URootUIStyle::CreateImage(WidgetTree, Icon, RootGoodsIconSize),
			RootIconPlateColor, RootSpeechOutline, 8.0f, FMargin(4.0f));
	}

	void AddListRow(UScrollBox& List, UWidget* Row)
	{
		if (UScrollBoxSlot* RowSlot = Cast<UScrollBoxSlot>(List.AddChild(Row)))
		{
			RowSlot->SetPadding(FMargin(0.0f, 3.0f, 10.0f, 3.0f));
		}
	}
}

URootShopWidget::URootShopWidget(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	static ConstructorHelpers::FObjectFinder<UTexture2D> CoinFinder(TEXT("/Game/Root/Art/Icons/T_Icon_Coin"));
	CoinTexture = CoinFinder.Object;
}

void URootShopWidget::SetMerchant(ARootMerchant* NewMerchant)
{
	Merchant = NewMerchant;
}

void URootShopWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	UCanvasPanel* Canvas = WidgetTree->ConstructWidget<UCanvasPanel>();
	WidgetTree->RootWidget = Canvas;

	// 상점 창이 있는 오른쪽 절반만 어둡게 함
	UImage* Shade = WidgetTree->ConstructWidget<UImage>();
	Shade->SetColorAndOpacity(FLinearColor(0.004f, 0.004f, 0.006f, 0.55f));
	UCanvasPanelSlot* ShadeSlot = Canvas->AddChildToCanvas(Shade);
	ShadeSlot->SetAnchors(FAnchors(0.5f, 0.0f, 1.0f, 1.0f));
	ShadeSlot->SetOffsets(FMargin(0.0f));

	// 상인의 말
	LineText = URootUIStyle::CreateText(*WidgetTree, FText::GetEmpty(), 22);
	LineText->SetAutoWrapText(true);
	UBorder* Speech = URootUIStyle::CreatePanel(*WidgetTree, *LineText, RootSpeechColor, RootSpeechOutline, 2.0f,
		FMargin(36.0f, 42.0f, 36.0f, 24.0f));
	UCanvasPanelSlot* SpeechSlot = Canvas->AddChildToCanvas(Speech);
	SpeechSlot->SetAnchors(FAnchors(0.0f, 1.0f, 0.5f, 1.0f));
	SpeechSlot->SetOffsets(FMargin(70.0f, -260.0f, 70.0f, 190.0f));

	KeeperText = URootUIStyle::CreateText(*WidgetTree, FText::GetEmpty(), 20);
	URootUIStyle::ApplyTitle(*KeeperText);
	UBorder* KeeperPlate = WidgetTree->ConstructWidget<UBorder>();
	KeeperPlate->SetContent(KeeperText);
	URootUIStyle::ApplyPlate(*KeeperPlate);
	UCanvasPanelSlot* KeeperSlot = Canvas->AddChildToCanvas(KeeperPlate);
	KeeperSlot->SetAnchors(FAnchors(0.0f, 1.0f));
	KeeperSlot->SetPosition(FVector2D(100.0, -290.0));
	KeeperSlot->SetAutoSize(true);

	// 상점 창
	UVerticalBox* Column = WidgetTree->ConstructWidget<UVerticalBox>();
	UCanvasPanelSlot* WindowSlot = Canvas->AddChildToCanvas(URootUIStyle::CreateWindow(*WidgetTree, *Column));
	WindowSlot->SetAnchors(FAnchors(0.5f, 0.0f, 1.0f, 1.0f));
	WindowSlot->SetOffsets(FMargin(16.0f, 60.0f, 16.0f, 60.0f));
	Column->AddChildToVerticalBox(CreateTitleRow());

	UHorizontalBox* TabRow = WidgetTree->ConstructWidget<UHorizontalBox>();
	Column->AddChildToVerticalBox(TabRow)->SetPadding(FMargin(0.0f, 14.0f));
	const FText TabNames[] = { LOCTEXT("BuyTab", "구매"), LOCTEXT("FurnitureTab", "가구"), LOCTEXT("SellTab", "판매") };
	static_assert(UE_ARRAY_COUNT(TabNames) == static_cast<int32>(ETab::Count));
	for (int32 Index = 0; Index < static_cast<int32>(ETab::Count); ++Index)
	{
		URootButton* Button = URootButton::Create(*WidgetTree, TabNames[Index], 20, [this, Index]()
		{
			ShowTab(static_cast<ETab>(Index));
		});
		PlaceInRow(*TabRow, Button, 10.0f);
		TabButtons.Add(Button);
	}

	GoodsList = WidgetTree->ConstructWidget<UScrollBox>();
	Column->AddChildToVerticalBox(GoodsList)->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
	SellPanel = CreateSellPanel();
	Column->AddChildToVerticalBox(SellPanel)->SetSize(FSlateChildSize(ESlateSizeRule::Fill));

	Prompt = CreateWidget<URootPromptWidget>(this, URootPromptWidget::StaticClass());
	UCanvasPanelSlot* PromptSlot = Canvas->AddChildToCanvas(Prompt);
	PromptSlot->SetAnchors(FAnchors(0.5f, 0.0f, 1.0f, 1.0f));
	PromptSlot->SetOffsets(FMargin(0.0f));
}

UWidget* URootShopWidget::CreateTitleRow()
{
	UHorizontalBox* Row = WidgetTree->ConstructWidget<UHorizontalBox>();
	TitleText = URootUIStyle::CreateText(*WidgetTree, FText::GetEmpty(), 28);
	URootUIStyle::ApplyTitle(*TitleText);
	PlaceInRow(*Row, TitleText, 12.0f, true);

	UHorizontalBox* CoinRow = WidgetTree->ConstructWidget<UHorizontalBox>();
	PlaceInRow(*CoinRow, URootUIStyle::CreateImage(*WidgetTree, CoinTexture, RootShopCoinSize), 10.0f);
	CoinText = URootUIStyle::CreateText(*WidgetTree, FText::GetEmpty(), 20);
	PlaceInRow(*CoinRow, CoinText, 0.0f);
	UBorder* CoinPlate = WidgetTree->ConstructWidget<UBorder>();
	CoinPlate->SetContent(CoinRow);
	URootUIStyle::ApplyPlate(*CoinPlate);
	PlaceInRow(*Row, CoinPlate, 12.0f);

	PlaceInRow(*Row, URootButton::Create(*WidgetTree, LOCTEXT("Close", "닫기"), 18, [this]()
	{
		if (ARootPlayerController* PlayerController = Cast<ARootPlayerController>(GetOwningPlayer()))
		{
			PlayerController->CloseModal();
		}
	}), 0.0f);
	return Row;
}

UWidget* URootShopWidget::CreateSellPanel()
{
	UVerticalBox* Column = WidgetTree->ConstructWidget<UVerticalBox>();
	UTextBlock* ListTitle = URootUIStyle::CreateText(*WidgetTree, LOCTEXT("SellList", "판매 리스트"), 18);
	URootUIStyle::ApplyTitle(*ListTitle);
	Column->AddChildToVerticalBox(ListTitle);

	SellRows = WidgetTree->ConstructWidget<UScrollBox>();
	Column->AddChildToVerticalBox(SellRows)->SetSize(FSlateChildSize(ESlateSizeRule::Fill));

	UHorizontalBox* TotalRow = WidgetTree->ConstructWidget<UHorizontalBox>();
	Column->AddChildToVerticalBox(TotalRow)->SetPadding(FMargin(0.0f, 10.0f));
	SellTotalText = URootUIStyle::CreateText(*WidgetTree, FText::GetEmpty(), 18);
	PlaceInRow(*TotalRow, SellTotalText, 10.0f, true);
	SellButton = URootButton::Create(*WidgetTree, LOCTEXT("SellAll", "일괄 판매"), 20, [this]() { AskSellAll(); });
	PlaceInRow(*TotalRow, SellButton, 0.0f);

	UHorizontalBox* BagTitleRow = WidgetTree->ConstructWidget<UHorizontalBox>();
	Column->AddChildToVerticalBox(BagTitleRow)->SetPadding(FMargin(0.0f, 4.0f));
	UTextBlock* BagTitle = URootUIStyle::CreateText(*WidgetTree, LOCTEXT("Bag", "내 가방"), 18);
	URootUIStyle::ApplyTitle(*BagTitle);
	PlaceInRow(*BagTitleRow, BagTitle, 16.0f);
	UTextBlock* BagHint = URootUIStyle::CreateText(*WidgetTree, LOCTEXT("BagHint", "두 번 누르면 리스트로 옮겨집니다"), 14);
	BagHint->SetColorAndOpacity(FSlateColor(RootNoteColor));
	PlaceInRow(*BagTitleRow, BagHint, 0.0f);

	BagGrid = CreateWidget<URootItemGridWidget>(this, URootItemGridWidget::StaticClass());
	BagGrid->Setup(RootShopBagColumns, [this](int32 SlotIndex) { PickForSale(SlotIndex); });
	Column->AddChildToVerticalBox(BagGrid)->SetHorizontalAlignment(HAlign_Left);
	return Column;
}

void URootShopWidget::NativeConstruct()
{
	Super::NativeConstruct();

	if (!Merchant.IsValid())
	{
		return;
	}

	Merchant->StartTalk(GetOwningPlayer());
	TitleText->SetText(Merchant->GetShopName());
	KeeperText->SetText(Merchant->GetKeeperName());

	const bool bSellsFurniture = !Merchant->GetFurniture().IsEmpty();
	TabButtons[static_cast<int32>(ETab::Furniture)]->SetVisibility(
		bSellsFurniture ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);

	// 가구만 파는 가게는 빈 구매 탭 대신 가구부터 보여 줌
	const bool bSellsGoods = !bSellsFurniture || Merchant->GetRareItem() || !Merchant->GetStock().IsEmpty();
	TabButtons[static_cast<int32>(ETab::Buy)]->SetVisibility(
		bSellsGoods ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
	ShowTab(bSellsGoods ? ETab::Buy : ETab::Furniture);
	if (!bSellsGoods && !Merchant->GetGreeting().IsEmpty())
	{
		Say(ERootMerchantGesture::Greet, Merchant->GetGreeting());
	}
}

void URootShopWidget::NativeDestruct()
{
	if (Merchant.IsValid())
	{
		Merchant->EndTalk(GetOwningPlayer());
	}

	Super::NativeDestruct();
}

ARootPlayerState* URootShopWidget::GetCustomer() const
{
	const APlayerController* PlayerController = GetOwningPlayer();
	return PlayerController ? PlayerController->GetPlayerState<ARootPlayerState>() : nullptr;
}

void URootShopWidget::Say(ERootMerchantGesture Gesture, const FText& Line)
{
	LineText->SetText(Line);
	if (Merchant.IsValid())
	{
		Merchant->PlayGesture(Gesture);
	}
}

void URootShopWidget::ShowTab(ETab NewTab)
{
	CurrentTab = NewTab;
	for (int32 Index = 0; Index < TabButtons.Num(); ++Index)
	{
		TabButtons[Index]->SetSelected(Index == static_cast<int32>(CurrentTab));
	}

	switch (CurrentTab)
	{
	case ETab::Buy:
		if (const URootItemData* RareItem = Merchant.IsValid() ? Merchant->GetRareItem() : nullptr)
		{
			Say(ERootMerchantGesture::Show, FText::Format(
				LOCTEXT("RareLine", "쉿, 오늘은 아주 귀한 걸 구해 왔다네.\n{0}, 딱 하나뿐이야!"), RareItem->DisplayName));
		}
		else
		{
			const bool bHasGreeting = Merchant.IsValid() && !Merchant->GetGreeting().IsEmpty();
			Say(ERootMerchantGesture::Greet, bHasGreeting ? Merchant->GetGreeting()
				: LOCTEXT("GreetLine", "어서 오게나, 관리자!\n씨앗부터 배터리까지, 처음에 필요한 건 다 있지."));
		}
		break;
	case ETab::Furniture:
		Say(ERootMerchantGesture::Show, FRootKeys::Describe(LOCTEXT("FurnitureLine", "집이 허전하다고? 이것들을 들여놓아 보게.\n산 물건은 건축 메뉴({Build})의 내 가구에서 꺼내면 되네.")));
		break;
	default:
		Say(ERootMerchantGesture::Think, LOCTEXT("SellLine", "오, 팔 물건이 있나?\n두 번 눌러서 골라 보게. 값은 후하게 쳐 주지!"));
		break;
	}

	const bool bSelling = CurrentTab == ETab::Sell;
	GoodsList->SetVisibility(bSelling ? ESlateVisibility::Collapsed : ESlateVisibility::Visible);
	SellPanel->SetVisibility(bSelling ? ESlateVisibility::SelfHitTestInvisible : ESlateVisibility::Collapsed);
	GoodsList->ScrollToStart();
	if (bSelling)
	{
		URootUIMotion::Play(*SellPanel, ERootMotion::Fade);
	}
	else
	{
		URootUIMotion::Play(*GoodsList, ERootMotion::Fade);
	}
	Refresh();
}

void URootShopWidget::Refresh()
{
	const ARootPlayerState* Customer = GetCustomer();
	if (!Customer || !Merchant.IsValid())
	{
		return;
	}

	CoinText->SetText(FText::AsNumber(Customer->GetCoins()));
	switch (CurrentTab)
	{
	case ETab::Buy:
		RefreshBuyList();
		break;
	case ETab::Furniture:
		RefreshFurnitureList();
		break;
	default:
		RefreshSellPanel();
		break;
	}
}

UPanelWidget* URootShopWidget::CreateRow(const FText& Name, const FText& Note, UTexture2D* Icon, int32 Price)
{
	UHorizontalBox* Row = WidgetTree->ConstructWidget<UHorizontalBox>();
	PlaceInRow(*Row, CreateGoodsIcon(*WidgetTree, Icon), 14.0f);
	PlaceInRow(*Row, URootUIStyle::CreateText(*WidgetTree, Name, 20), 14.0f);

	UTextBlock* NoteText = URootUIStyle::CreateText(*WidgetTree, Note, 14);
	NoteText->SetColorAndOpacity(FSlateColor(RootNoteColor));
	NoteText->SetTextOverflowPolicy(ETextOverflowPolicy::Ellipsis);
	NoteText->SetClipping(EWidgetClipping::ClipToBounds);
	PlaceInRow(*Row, NoteText, 14.0f, true);

	PlaceInRow(*Row, URootUIStyle::CreateImage(*WidgetTree, CoinTexture, RootShopCoinSize), 8.0f);
	UTextBlock* PriceText = URootUIStyle::CreateText(*WidgetTree, FText::AsNumber(Price), 20);
	URootUIStyle::ApplyTitle(*PriceText);
	// 거친 붓으로는 작은 숫자가 읽히지 않음
	URootUIStyle::ApplyText(*PriceText);
	PlaceInRow(*Row, PriceText, 6.0f);
	return Row;
}

void URootShopWidget::AddListHeader(UScrollBox& List, const FText& Text)
{
	UTextBlock* Header = URootUIStyle::CreateText(*WidgetTree, Text, 18);
	URootUIStyle::ApplyTitle(*Header);
	AddListRow(List, Header);
}

void URootShopWidget::AddGoods(const FText& Name, const FText& Note, UTexture2D* Icon, int32 Price, bool bAvailable,
	TFunction<void()> OnPressed)
{
	URootButton* Button = URootButton::CreateWithContent(*WidgetTree, *CreateRow(Name, Note, Icon, Price), FMargin(8.0f, 6.0f, 14.0f, 6.0f),
		MoveTemp(OnPressed));
	Button->SetIsEnabled(bAvailable);
	AddListRow(*GoodsList, Button);
}

void URootShopWidget::RefreshBuyList()
{
	const ARootPlayerState* Customer = GetCustomer();
	GoodsList->ClearChildren();

	// 드물게 가져온 물건을 맨 위에 보여 줌
	TArray<URootItemData*> Goods;
	URootItemData* RareItem = Merchant->GetRareItem();
	if (RareItem)
	{
		AddListHeader(*GoodsList, LOCTEXT("RareHeader", "오늘만 있는 귀한 물건"));
		Goods.Add(RareItem);
	}
	for (URootItemData* Item : Merchant->GetStock())
	{
		Goods.AddUnique(Item);
	}

	for (URootItemData* Item : Goods)
	{
		if (!Item || Item->BuyPrice <= 0)
		{
			continue;
		}

		const int32 OwnedCount = Customer->GetInventory()->GetItemCount(Item);
		const FText Description = FRootKeys::Describe(Item->Description);
		const FText Note = OwnedCount > 0
			? FText::Format(LOCTEXT("OwnedNote", "보유 {0}   {1}"), FText::AsNumber(OwnedCount), Description)
			: Description;
		AddGoods(Item->DisplayName, Note, Item->Icon, Item->BuyPrice, ARootMerchant::CanBuy(*Customer, *Item), [this, Item]()
		{
			if (Merchant.IsValid() && Merchant->Buy(GetCustomer(), Item))
			{
				Say(ERootMerchantGesture::Give, FText::Format(LOCTEXT("BoughtLine", "{0}, 여기 있네!\n아껴 쓰게나."), Item->DisplayName));
			}
			Refresh();
		});
	}
}

void URootShopWidget::RefreshFurnitureList()
{
	const ARootPlayerState* Customer = GetCustomer();
	GoodsList->ClearChildren();

	const auto GetGroupName = [](const URootBuildableData& Furniture)
	{
		if (!Furniture.Category.IsEmpty())
		{
			return Furniture.Category;
		}
		switch (Furniture.Placement)
		{
		case ERootPlacement::Outdoor:
			return LOCTEXT("OutdoorHeader", "농장 장식");
		case ERootPlacement::Anywhere:
			return LOCTEXT("AnywhereHeader", "어디에나 놓는 것");
		case ERootPlacement::Wall:
			return LOCTEXT("WallHeader", "벽 장식");
		default:
			return LOCTEXT("IndoorHeader", "집 가구");
		}
	};

	// 묶음은 상인의 목록에 먼저 나온 순서대로 보여 줌
	TArray<TPair<FText, TArray<URootBuildableData*>>> Groups;
	for (URootBuildableData* Furniture : Merchant->GetFurniture())
	{
		if (!Furniture || Furniture->BuyPrice <= 0)
		{
			continue;
		}

		const FText GroupName = GetGroupName(*Furniture);
		TPair<FText, TArray<URootBuildableData*>>* Group = Groups.FindByPredicate(
			[&GroupName](const TPair<FText, TArray<URootBuildableData*>>& Other) { return Other.Key.EqualTo(GroupName); });
		if (!Group)
		{
			Group = &Groups.Emplace_GetRef(GroupName, TArray<URootBuildableData*>());
		}
		Group->Value.Add(Furniture);
	}

	for (const TPair<FText, TArray<URootBuildableData*>>& Group : Groups)
	{
		AddListHeader(*GoodsList, Group.Key);
		for (URootBuildableData* Furniture : Group.Value)
		{
			const int32 OwnedCount = Customer->GetFurnitureCount(Furniture);
			const FText Description = FRootKeys::Describe(Furniture->Description);
			const FText Note = OwnedCount > 0
				? FText::Format(LOCTEXT("OwnedNote", "보유 {0}   {1}"), FText::AsNumber(OwnedCount), Description)
				: Description;
			AddGoods(Furniture->DisplayName, Note, Furniture->GetIcon(), Furniture->BuyPrice, Customer->GetCoins() >= Furniture->BuyPrice,
				[this, Furniture]()
				{
					if (Merchant.IsValid() && Merchant->BuyFurniture(GetCustomer(), Furniture))
					{
						Say(ERootMerchantGesture::Give, FText::Format(LOCTEXT("FurnitureBoughtLine", "{0}, 안목이 있구먼!\nB 메뉴의 내 가구에 넣어 두었네."),
							Furniture->DisplayName));
					}
					Refresh();
				});
		}
	}
}

void URootShopWidget::RefreshSellPanel()
{
	SellRows->ClearChildren();
	for (int32 Index = 0; Index < SellList.Num(); ++Index)
	{
		const FRootItemStack& Stack = SellList[Index];
		UPanelWidget* Row = CreateRow(Stack.Item->DisplayName,
			FText::Format(LOCTEXT("Count", "{0}개"), FText::AsNumber(Stack.Count)), Stack.Item->Icon, Stack.Item->SellPrice * Stack.Count);
		URootButton* CancelButton = URootButton::Create(*WidgetTree, LOCTEXT("Cancel", "취소"), 16, [this, Index]()
		{
			SellList.RemoveAt(Index);
			Refresh();
		});
		PlaceInRow(*CastChecked<UHorizontalBox>(Row), CancelButton, 0.0f);

		UBorder* Plate = WidgetTree->ConstructWidget<UBorder>();
		Plate->SetContent(Row);
		URootUIStyle::ApplyKeyPlate(*Plate);
		AddListRow(*SellRows, Plate);
	}

	const bool bEmpty = SellList.IsEmpty();
	if (bEmpty)
	{
		UTextBlock* EmptyText = URootUIStyle::CreateText(*WidgetTree, LOCTEXT("EmptyList", "리스트가 비어 있습니다"), 18);
		EmptyText->SetColorAndOpacity(FSlateColor(RootNoteColor));
		AddListRow(*SellRows, EmptyText);
	}

	SellTotalText->SetText(bEmpty ? FText::GetEmpty()
		: FText::Format(LOCTEXT("Total", "합계 {0}개, {1} 코인"), FText::AsNumber(GetListedCount()), FText::AsNumber(GetListedPrice())));
	SellButton->SetIsEnabled(!bEmpty);
	SellButton->SetSelected(!bEmpty);
	BagGrid->SetStacks(GetRemainingStacks());
}

TArray<FRootItemStack> URootShopWidget::GetRemainingStacks() const
{
	const ARootPlayerState* Customer = GetCustomer();
	if (!Customer)
	{
		return {};
	}

	// 실제로 팔 때와 같게 뒤쪽 칸부터 뺌
	TArray<FRootItemStack> Stacks = Customer->GetInventory()->GetSlots();
	for (const FRootItemStack& Listed : SellList)
	{
		int32 Remaining = Listed.Count;
		for (int32 Index = Stacks.Num() - 1; Index >= 0 && Remaining > 0; --Index)
		{
			if (Stacks[Index].Item == Listed.Item)
			{
				const int32 Removed = FMath::Min(Remaining, Stacks[Index].Count);
				Stacks[Index].Count -= Removed;
				Remaining -= Removed;
			}
		}
	}
	return Stacks;
}

int32 URootShopWidget::GetListedCount() const
{
	int32 Total = 0;
	for (const FRootItemStack& Stack : SellList)
	{
		Total += Stack.Count;
	}
	return Total;
}

int32 URootShopWidget::GetListedPrice() const
{
	int32 Total = 0;
	for (const FRootItemStack& Stack : SellList)
	{
		Total += Stack.Item->SellPrice * Stack.Count;
	}
	return Total;
}

void URootShopWidget::PickForSale(int32 SlotIndex)
{
	const TArray<FRootItemStack> Stacks = GetRemainingStacks();
	if (!Stacks.IsValidIndex(SlotIndex) || Stacks[SlotIndex].IsEmpty())
	{
		return;
	}

	URootItemData* Item = Stacks[SlotIndex].Item;
	if (Item->SellPrice <= 0)
	{
		Say(ERootMerchantGesture::Refuse, FText::Format(LOCTEXT("RefuseLine", "{0}? 그건 내가 살 수 없는 물건이라네."), Item->DisplayName));
		return;
	}

	int32 Count = 0;
	for (const FRootItemStack& Stack : Stacks)
	{
		Count += Stack.Item == Item ? Stack.Count : 0;
	}
	if (Count == 1)
	{
		AddToSellList(Item, 1);
		return;
	}

	Prompt->AskAmount(*Item, FText::Format(LOCTEXT("HowMany", "{0}, 몇 개 올릴까요?"), Item->DisplayName), Count, Item->SellPrice,
		LOCTEXT("PutUp", "올리기"), [this, Item](int32 Amount)
		{
			AddToSellList(Item, Amount);
		});
}

void URootShopWidget::AddToSellList(URootItemData* Item, int32 Count)
{
	FRootItemStack* Listed = SellList.FindByPredicate([Item](const FRootItemStack& Stack) { return Stack.Item == Item; });
	if (!Listed)
	{
		Listed = &SellList.AddDefaulted_GetRef();
		Listed->Item = Item;
	}
	Listed->Count += Count;
	Refresh();
}

void URootShopWidget::AskSellAll()
{
	if (SellList.IsEmpty())
	{
		return;
	}

	Say(ERootMerchantGesture::Think, LOCTEXT("ConfirmLine", "이걸 전부 넘기겠다고?\n마음이 바뀌기 전에 얼른 정하게나!"));
	Prompt->Ask(
		FText::Format(LOCTEXT("ConfirmTitle", "{0}개를 {1} 코인에 판매할까요?"),
			FText::AsNumber(GetListedCount()), FText::AsNumber(GetListedPrice())),
		LOCTEXT("ConfirmDetail", "판매한 물건은 되돌릴 수 없습니다"), LOCTEXT("Confirm", "확인"),
		[this]() { SellAll(); },
		[this]() { Say(ERootMerchantGesture::Nod, LOCTEXT("CancelLine", "그래, 천천히 생각해 보게.\n나는 어디 안 가니까.")); });
}

void URootShopWidget::SellAll()
{
	if (Merchant.IsValid())
	{
		Merchant->Sell(GetCustomer(), SellList);
	}
	SellList.Reset();
	Say(ERootMerchantGesture::Laugh, LOCTEXT("SoldLine", "하하, 좋은 거래였네!\n다음에도 꼭 나를 찾아 주게."));
	Refresh();
}

#undef LOCTEXT_NAMESPACE
