#include "UI/RootQuickSlotWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Combat/RootArmoryComponent.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Core/RootPlayerState.h"
#include "Inventory/RootItemData.h"
#include "UI/RootItemGridWidget.h"
#include "UI/RootUIMotion.h"

namespace
{
	constexpr float RootQuickSlotGap = 4.0f;
}

void URootQuickSlotWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	UHorizontalBox* Row = WidgetTree->ConstructWidget<UHorizontalBox>();
	WidgetTree->RootWidget = Row;
	for (int32 Index = 0; Index < URootArmoryComponent::QuickSlotCount; ++Index)
	{
		URootItemTileWidget* Tile = CreateWidget<URootItemTileWidget>(this, URootItemTileWidget::StaticClass());
		Tile->SetCornerText(FText::AsNumber(Index + 1));
		Tile->SetOnDropped([this, Index](const URootItemDragOperation& Operation)
		{
			if (URootArmoryComponent* Armory = GetArmory())
			{
				Armory->Equip(Index, Operation.Item);
			}
		});

		// 두 번 누르면 등록을 풂. 무기는 가방에 그대로 있음
		Tile->SetOnDoubleClicked([this, Index]()
		{
			if (URootArmoryComponent* Armory = GetArmory())
			{
				Armory->Unequip(Index);
			}
		});
		Row->AddChildToHorizontalBox(Tile)->SetPadding(FMargin(RootQuickSlotGap));
		Tiles.Add(Tile);
	}
}

void URootQuickSlotWidget::NativeConstruct()
{
	Super::NativeConstruct();

	if (URootArmoryComponent* Armory = GetArmory())
	{
		Armory->OnArmoryChanged.AddUObject(this, &URootQuickSlotWidget::Refresh);
	}
	Refresh();
}

void URootQuickSlotWidget::NativeDestruct()
{
	if (URootArmoryComponent* Armory = GetArmory())
	{
		Armory->OnArmoryChanged.RemoveAll(this);
	}

	Super::NativeDestruct();
}

URootArmoryComponent* URootQuickSlotWidget::GetArmory() const
{
	const ARootPlayerState* RootPlayerState = GetOwningPlayerState<ARootPlayerState>();
	return RootPlayerState ? RootPlayerState->GetArmory() : nullptr;
}

void URootQuickSlotWidget::Refresh()
{
	const URootArmoryComponent* Armory = GetArmory();
	if (!Armory)
	{
		return;
	}

	for (int32 Index = 0; Index < Tiles.Num(); ++Index)
	{
		FRootItemStack Stack;
		Stack.Item = Armory->GetSlotWeapon(Index);
		Stack.Count = Stack.Item ? 1 : 0;
		Tiles[Index]->SetStack(Stack);
		Tiles[Index]->SetHighlighted(Index == Armory->GetActiveSlot());
	}

	if (ShownSlot != INDEX_NONE && ShownSlot != Armory->GetActiveSlot() && Tiles.IsValidIndex(Armory->GetActiveSlot()))
	{
		URootUIMotion::Play(*Tiles[Armory->GetActiveSlot()], ERootMotion::Pop);
	}
	ShownSlot = Armory->GetActiveSlot();
}
