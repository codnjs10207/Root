#include "UI/RootInventorySlotWidget.h"

#include "Components/Image.h"
#include "Components/TextBlock.h"
#include "Engine/Texture2D.h"
#include "Inventory/RootInventoryComponent.h"
#include "Inventory/RootItemData.h"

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
