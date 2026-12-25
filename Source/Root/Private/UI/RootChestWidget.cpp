#include "UI/RootChestWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Inventory/RootInventoryComponent.h"
#include "Inventory/RootItemData.h"
#include "Player/RootPlayerController.h"
#include "UI/RootButton.h"
#include "UI/RootItemGridWidget.h"
#include "UI/RootUIStyle.h"

#define LOCTEXT_NAMESPACE "RootChestWidget"

namespace
{
	constexpr int32 RootChestColumns = 5;
	constexpr float RootChestWindowGap = 50.0f;
}

void URootChestWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	UCanvasPanel* Canvas = WidgetTree->ConstructWidget<UCanvasPanel>();
	WidgetTree->RootWidget = Canvas;
	UHorizontalBox* Row = WidgetTree->ConstructWidget<UHorizontalBox>();
	UCanvasPanelSlot* RowSlot = Canvas->AddChildToCanvas(Row);
	RowSlot->SetAnchors(FAnchors(0.5f, 0.5f));
	RowSlot->SetAlignment(FVector2D(0.5, 0.5));
	RowSlot->SetAutoSize(true);

	UVerticalBox* ChestColumn = AddWindow(*Row, LOCTEXT("ChestHint", "두 번 누르면 가방으로 옮겨집니다"), ChestTitle);
	ChestGrid = AddGrid(*ChestColumn, [this](int32 SlotIndex) { MoveSlot(Chest.Get(), Bag.Get(), SlotIndex); });
	UHorizontalBox* ChestButtons = WidgetTree->ConstructWidget<UHorizontalBox>();
	ChestColumn->AddChildToVerticalBox(ChestButtons)->SetPadding(FMargin(0.0f, 16.0f, 0.0f, 0.0f));
	AddButton(*ChestButtons, LOCTEXT("Sort", "정리"), [this]() { SortChest(); });
	AddButton(*ChestButtons, LOCTEXT("TakeAll", "모두 꺼내기"), [this]() { TakeAll(); });

	UVerticalBox* BagColumn = AddWindow(*Row, LOCTEXT("BagHint", "두 번 누르면 상자로 옮겨집니다"), BagTitle);
	BagTitle->SetText(LOCTEXT("Bag", "내 가방"));
	BagGrid = AddGrid(*BagColumn, [this](int32 SlotIndex) { MoveSlot(Bag.Get(), Chest.Get(), SlotIndex); });
	UHorizontalBox* BagButtons = WidgetTree->ConstructWidget<UHorizontalBox>();
	BagColumn->AddChildToVerticalBox(BagButtons)->SetPadding(FMargin(0.0f, 16.0f, 0.0f, 0.0f));
	AddButton(*BagButtons, LOCTEXT("StoreMatching", "같은 물건 넣기"), [this]() { StoreMatching(); });
	AddButton(*BagButtons, LOCTEXT("Close", "닫기"), [this]()
	{
		if (ARootPlayerController* PlayerController = Cast<ARootPlayerController>(GetOwningPlayer()))
		{
			PlayerController->CloseModal();
		}
	});
}

void URootChestWidget::AddButton(UHorizontalBox& Buttons, const FText& Label, TFunction<void()> OnClicked)
{
	UHorizontalBoxSlot* ButtonSlot = Buttons.AddChildToHorizontalBox(URootButton::Create(*WidgetTree, Label, 18, MoveTemp(OnClicked)));
	ButtonSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
	ButtonSlot->SetPadding(FMargin(4.0f, 0.0f));
}

UVerticalBox* URootChestWidget::AddWindow(UHorizontalBox& Row, const FText& Hint, TObjectPtr<UTextBlock>& OutTitle)
{
	UVerticalBox* Column = WidgetTree->ConstructWidget<UVerticalBox>();
	UHorizontalBoxSlot* WindowSlot = Row.AddChildToHorizontalBox(URootUIStyle::CreateWindow(*WidgetTree, *Column));
	WindowSlot->SetPadding(FMargin(RootChestWindowGap * 0.5f, 0.0f));
	WindowSlot->SetVerticalAlignment(VAlign_Center);

	OutTitle = URootUIStyle::CreateText(*WidgetTree, FText::GetEmpty(), 26);
	URootUIStyle::ApplyTitle(*OutTitle);
	Column->AddChildToVerticalBox(OutTitle);
	Column->AddChildToVerticalBox(URootUIStyle::CreateText(*WidgetTree, Hint, 14))->SetPadding(FMargin(0.0f, 4.0f, 0.0f, 12.0f));
	return Column;
}

URootItemGridWidget* URootChestWidget::AddGrid(UVerticalBox& Column, TFunction<void(int32)> OnDoubleClicked)
{
	URootItemGridWidget* Grid = CreateWidget<URootItemGridWidget>(this, URootItemGridWidget::StaticClass());
	Grid->Setup(RootChestColumns, MoveTemp(OnDoubleClicked));
	Column.AddChildToVerticalBox(Grid);
	return Grid;
}

void URootChestWidget::SetContents(const FText& NewTitle, URootInventoryComponent& NewChest, URootInventoryComponent& NewBag)
{
	Title = NewTitle;
	Chest = &NewChest;
	Bag = &NewBag;
}

void URootChestWidget::NativeConstruct()
{
	Super::NativeConstruct();

	ChestTitle->SetText(Title);
	for (const TWeakObjectPtr<URootInventoryComponent>& Inventory : { Chest, Bag })
	{
		if (Inventory.IsValid())
		{
			Inventory->OnInventoryChanged.AddUniqueDynamic(this, &URootChestWidget::Refresh);
		}
	}
	Refresh();
}

void URootChestWidget::NativeDestruct()
{
	for (const TWeakObjectPtr<URootInventoryComponent>& Inventory : { Chest, Bag })
	{
		if (Inventory.IsValid())
		{
			Inventory->OnInventoryChanged.RemoveDynamic(this, &URootChestWidget::Refresh);
		}
	}

	Super::NativeDestruct();
}

void URootChestWidget::Refresh()
{
	if (Chest.IsValid() && Bag.IsValid())
	{
		ChestGrid->SetStacks(Chest->GetSlots());
		BagGrid->SetStacks(Bag->GetSlots());
	}
}

void URootChestWidget::MoveSlot(URootInventoryComponent* From, URootInventoryComponent* To, int32 SlotIndex)
{
	if (!From || !To || !From->GetSlots().IsValidIndex(SlotIndex))
	{
		return;
	}

	const FRootItemStack Stack = From->GetSlots()[SlotIndex];
	if (!Stack.IsEmpty())
	{
		From->TakeFromSlot(SlotIndex, To->AddItem(Stack.Item, Stack.Count));
	}
}

void URootChestWidget::TakeAll()
{
	if (!Chest.IsValid() || !Bag.IsValid())
	{
		return;
	}

	for (int32 Index = 0; Index < Chest->GetSlots().Num(); ++Index)
	{
		MoveSlot(Chest.Get(), Bag.Get(), Index);
	}
}

void URootChestWidget::StoreMatching()
{
	if (Chest.IsValid() && Bag.IsValid() && Bag->MoveMatchingTo(*Chest) == 0)
	{
		ARootPlayerController::ShowMessageTo(GetOwningPlayerPawn(), LOCTEXT("NothingToStore", "상자에 있는 것과 같은 물건이 없거나 상자가 가득 찼습니다"));
	}
}

void URootChestWidget::SortChest()
{
	if (Chest.IsValid())
	{
		Chest->Sort();
	}
}

#undef LOCTEXT_NAMESPACE
