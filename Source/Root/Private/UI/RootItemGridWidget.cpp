#include "UI/RootItemGridWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/Image.h"
#include "Components/Overlay.h"
#include "Components/OverlaySlot.h"
#include "Components/ScaleBox.h"
#include "Components/ScaleBoxSlot.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Components/UniformGridPanel.h"
#include "Core/RootKeys.h"
#include "Core/RootPlayerState.h"
#include "Engine/Texture2D.h"
#include "InputCoreTypes.h"
#include "Inventory/RootItemData.h"
#include "UI/RootUIStyle.h"
#include "UI/RootWeaponToolTip.h"

namespace
{
	constexpr float RootTileSize = 92.0f;
	constexpr float RootTileGap = 4.0f;
}

void URootItemTileWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	UOverlay* Layers = WidgetTree->ConstructWidget<UOverlay>();
	USizeBox* Box = WidgetTree->ConstructWidget<USizeBox>();
	Box->SetWidthOverride(RootTileSize);
	Box->SetHeightOverride(RootTileSize);
	Box->SetContent(URootUIStyle::CreateSlot(*WidgetTree, *Layers));
	WidgetTree->RootWidget = Box;

	IconImage = WidgetTree->ConstructWidget<UImage>();
	UOverlaySlot* IconSlot = Layers->AddChildToOverlay(IconImage);
	IconSlot->SetHorizontalAlignment(HAlign_Fill);
	IconSlot->SetVerticalAlignment(VAlign_Fill);
	IconSlot->SetPadding(FMargin(6.0f));

	NameText = URootUIStyle::CreateText(*WidgetTree, FText::GetEmpty(), 13);
	NameText->SetAutoWrapText(true);
	NameText->SetJustification(ETextJustify::Center);
	UOverlaySlot* NameSlot = Layers->AddChildToOverlay(NameText);
	NameSlot->SetHorizontalAlignment(HAlign_Fill);
	NameSlot->SetVerticalAlignment(VAlign_Center);

	CountText = URootUIStyle::CreateText(*WidgetTree, FText::GetEmpty(), 14);
	CountText->SetShadowOffset(FVector2D(1.0, 1.0));
	CountText->SetShadowColorAndOpacity(FLinearColor(0.0f, 0.0f, 0.0f, 0.9f));
	UOverlaySlot* CountSlot = Layers->AddChildToOverlay(CountText);
	CountSlot->SetHorizontalAlignment(HAlign_Right);
	CountSlot->SetVerticalAlignment(VAlign_Bottom);
	CountSlot->SetPadding(FMargin(0.0f, 0.0f, 9.0f, 5.0f));

	CornerText = URootUIStyle::CreateText(*WidgetTree, FText::GetEmpty(), 14);
	URootUIStyle::ApplyTitle(*CornerText);
	// 거친 붓으로는 작은 숫자가 읽히지 않음
	URootUIStyle::ApplyText(*CornerText);

	// '오른쪽 화살표'처럼 긴 키 이름은 칸에 맞게 줄임
	UScaleBox* CornerBox = WidgetTree->ConstructWidget<UScaleBox>();
	CornerBox->SetStretch(EStretch::ScaleToFitX);
	CornerBox->SetStretchDirection(EStretchDirection::DownOnly);
	CastChecked<UScaleBoxSlot>(CornerBox->AddChild(CornerText))->SetHorizontalAlignment(HAlign_Left);
	UOverlaySlot* CornerSlot = Layers->AddChildToOverlay(CornerBox);
	CornerSlot->SetHorizontalAlignment(HAlign_Fill);
	CornerSlot->SetVerticalAlignment(VAlign_Top);
	CornerSlot->SetPadding(FMargin(9.0f, 5.0f, 9.0f, 0.0f));

	SetVisibility(ESlateVisibility::Visible);
	SetStack(FRootItemStack());
}

void URootItemTileWidget::SetStack(const FRootItemStack& NewStack)
{
	const bool bSameItem = Stack.Item == NewStack.Item && Stack.IsEmpty() == NewStack.IsEmpty();
	Stack = NewStack;

	const bool bEmpty = Stack.IsEmpty();
	const bool bHasIcon = !bEmpty && Stack.Item->Icon;
	if (bHasIcon)
	{
		IconImage->SetBrushFromTexture(Stack.Item->Icon);
	}
	IconImage->SetVisibility(bHasIcon ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Hidden);
	NameText->SetText(bEmpty || bHasIcon ? FText::GetEmpty() : Stack.Item->DisplayName);
	CountText->SetText(bEmpty || Stack.Count == 1 ? FText::GetEmpty() : FText::AsNumber(Stack.Count));

	// 무기의 설명은 강화와 스킬에 따라 달라지므로 매번 새로 만듦
	const bool bWeapon = !bEmpty && Stack.Item->WeaponData;
	if (bWeapon)
	{
		SetToolTip(RootWeaponToolTip::Create(*WidgetTree, *Stack.Item, GetOwningPlayerState<ARootPlayerState>()));
	}
	else if (!bSameItem)
	{
		SetToolTip(bEmpty ? nullptr : URootUIStyle::CreateToolTip(*WidgetTree, Stack.Item->DisplayName, FRootKeys::Describe(Stack.Item->Description)));
	}
}

FReply URootItemTileWidget::NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	// 넘기면 게임 화면이 마우스를 붙잡아 두 번째 누름이 오지 않음
	const bool bCanDrag = DragIndex != INDEX_NONE && !Stack.IsEmpty() && InMouseEvent.GetEffectingButton() == EKeys::LeftMouseButton;
	return bCanDrag ? FReply::Handled().DetectDrag(TakeWidget(), EKeys::LeftMouseButton) : FReply::Handled();
}

void URootItemTileWidget::NativeOnDragDetected(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent,
	UDragDropOperation*& OutOperation)
{
	if (DragIndex == INDEX_NONE || Stack.IsEmpty())
	{
		return;
	}

	URootItemDragOperation* Operation = NewObject<URootItemDragOperation>(this);
	Operation->Item = Stack.Item;
	Operation->SlotIndex = DragIndex;
	Operation->DefaultDragVisual = URootUIStyle::CreateImage(*WidgetTree, Stack.Item->Icon, RootTileSize * 0.8f);
	Operation->Pivot = EDragPivot::CenterCenter;
	OutOperation = Operation;
}

bool URootItemTileWidget::NativeOnDrop(const FGeometry& InGeometry, const FDragDropEvent& InDragDropEvent,
	UDragDropOperation* InOperation)
{
	const URootItemDragOperation* Operation = Cast<URootItemDragOperation>(InOperation);
	if (!Operation || !OnDropped)
	{
		return false;
	}

	const TFunction<void(const URootItemDragOperation&)> Action = OnDropped;
	Action(*Operation);
	return true;
}

void URootItemTileWidget::SetCornerText(const FText& Text)
{
	CornerText->SetText(Text);
}

void URootItemTileWidget::SetHighlighted(bool bHighlighted)
{
	// 1보다 밝은 색은 화면에서 잘리므로, 고르지 않은 칸을 어둡게 함
	SetColorAndOpacity(bHighlighted ? FLinearColor::White : FLinearColor(0.45f, 0.45f, 0.5f));
}

FReply URootItemTileWidget::NativeOnMouseButtonDoubleClick(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	if (InMouseEvent.GetEffectingButton() == EKeys::LeftMouseButton && !Stack.IsEmpty() && OnDoubleClicked)
	{
		// 옮기는 동안 칸이 새로 만들어져도 끝까지 실행되도록 복사
		const TFunction<void()> Action = OnDoubleClicked;
		Action();
	}
	return FReply::Handled();
}

void URootItemGridWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	Grid = WidgetTree->ConstructWidget<UUniformGridPanel>();
	Grid->SetSlotPadding(FMargin(RootTileGap));
	WidgetTree->RootWidget = Grid;
}

void URootItemGridWidget::Setup(int32 NewColumnCount, TFunction<void(int32)> NewOnDoubleClicked)
{
	ColumnCount = FMath::Max(NewColumnCount, 1);
	OnDoubleClicked = MoveTemp(NewOnDoubleClicked);
}

void URootItemGridWidget::SetStacks(const TArray<FRootItemStack>& Stacks)
{
	if (Tiles.Num() != Stacks.Num())
	{
		Grid->ClearChildren();
		Tiles.Reset();
		for (int32 Index = 0; Index < Stacks.Num(); ++Index)
		{
			URootItemTileWidget* Tile = CreateWidget<URootItemTileWidget>(this, URootItemTileWidget::StaticClass());
			Tile->SetOnDoubleClicked([this, Index]()
			{
				if (OnDoubleClicked)
				{
					OnDoubleClicked(Index);
				}
			});
			if (OnMoved)
			{
				Tile->SetDragIndex(Index);
				Tile->SetOnDropped([this, Index](const URootItemDragOperation& Operation)
				{
					OnMoved(Operation.SlotIndex, Index);
				});
			}
			Grid->AddChildToUniformGrid(Tile, Index / ColumnCount, Index % ColumnCount);
			Tiles.Add(Tile);
		}
	}

	for (int32 Index = 0; Index < Stacks.Num(); ++Index)
	{
		Tiles[Index]->SetStack(Stacks[Index]);
	}
}
