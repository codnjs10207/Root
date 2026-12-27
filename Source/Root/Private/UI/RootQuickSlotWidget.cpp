#include "UI/RootQuickSlotWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Combat/RootArmoryComponent.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Core/RootKeys.h"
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
	FRootKeys::OnChanged().AddUObject(this, &URootQuickSlotWidget::RefreshKeys);
	RefreshKeys();
	Refresh();
}

void URootQuickSlotWidget::NativeDestruct()
{
	if (URootArmoryComponent* Armory = GetArmory())
	{
		Armory->OnArmoryChanged.RemoveAll(this);
	}
	FRootKeys::OnChanged().RemoveAll(this);

	Super::NativeDestruct();
}

URootArmoryComponent* URootQuickSlotWidget::GetArmory() const
{
	const ARootPlayerState* RootPlayerState = GetOwningPlayerState<ARootPlayerState>();
	return RootPlayerState ? RootPlayerState->GetArmory() : nullptr;
}

void URootQuickSlotWidget::RefreshKeys()
{
	for (int32 Index = 0; Index < Tiles.Num(); ++Index)
	{
		const ERootKey Key = static_cast<ERootKey>(static_cast<int32>(ERootKey::Slot1) + Index);
		Tiles[Index]->SetCornerText(FRootKeys::GetKeyName(Key));
	}
}

void URootQuickSlotWidget::Refresh()
{
	const URootArmoryComponent* Armory = GetArmory();
	if (!Armory)
	{
		return;
	}

	const int32 ActiveSlot = Armory->IsPutAway() ? INDEX_NONE : Armory->GetActiveSlot();
	for (int32 Index = 0; Index < Tiles.Num(); ++Index)
	{
		FRootItemStack Stack;
		Stack.Item = Armory->GetSlotWeapon(Index);
		Stack.Count = Stack.Item ? 1 : 0;
		Tiles[Index]->SetStack(Stack);
		Tiles[Index]->SetHighlighted(Index == ActiveSlot);
	}

	if (ShownSlot.IsSet() && *ShownSlot != ActiveSlot && Tiles.IsValidIndex(ActiveSlot))
	{
		URootUIMotion::Play(*Tiles[ActiveSlot], ERootMotion::Pop);
	}
	ShownSlot = ActiveSlot;
}
