#include "UI/RootInventorySlotWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Components/Image.h"
#include "Components/OverlaySlot.h"
#include "Components/TextBlock.h"
#include "Engine/Texture2D.h"
#include "Inventory/RootInventoryComponent.h"
#include "Inventory/RootItemData.h"
#include "UI/RootUIStyle.h"

void URootInventorySlotWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	URootUIStyle::ApplyFonts(*WidgetTree);
	URootUIStyle::ApplySlot(*IconImage);
	NameText->SetColorAndOpacity(FSlateColor(URootUIStyle::GetTextColor()));
	CountText->SetColorAndOpacity(FSlateColor(URootUIStyle::GetTextColor()));

	// 개수가 칸의 테두리와 겹치지 않게 안쪽으로 옮김
	if (UOverlaySlot* CountSlot = Cast<UOverlaySlot>(CountText->Slot))
	{
		CountSlot->SetPadding(FMargin(0.0f, 0.0f, 9.0f, 5.0f));
	}
}

void URootInventorySlotWidget::SetStack(const FRootItemStack& Stack)
{
	const bool bEmpty = Stack.IsEmpty();
	const bool bHasIcon = !bEmpty && Stack.Item->Icon;

	if (bHasIcon)
	{
		IconImage->SetBrushFromTexture(Stack.Item->Icon);
	}
	IconImage->SetVisibility(bHasIcon ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Hidden);

	NameText->SetText(bEmpty || bHasIcon ? FText::GetEmpty() : Stack.Item->DisplayName);
	CountText->SetText(bEmpty ? FText::GetEmpty() : FText::AsNumber(Stack.Count));
}
