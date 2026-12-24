#include "UI/RootInventoryWidget.h"

#include "Components/PanelWidget.h"
#include "Components/TextBlock.h"
#include "Components/UniformGridPanel.h"
#include "Core/RootPlayerState.h"
#include "GameFramework/PlayerController.h"
#include "Inventory/RootInventoryComponent.h"
#include "UI/RootInventorySlotWidget.h"
#include "UI/RootUIStyle.h"

void URootInventoryWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	URootUIStyle::ApplyWindow(*SlotGrid);

	// 격자 위의 글은 창 제목
	const UPanelWidget* Column = SlotGrid->GetParent();
	if (UTextBlock* Title = Column ? Cast<UTextBlock>(Column->GetChildAt(0)) : nullptr)
	{
		URootUIStyle::ApplyTitle(*Title);
	}
}

void URootInventoryWidget::NativeConstruct()
{
	Super::NativeConstruct();

	if (URootInventoryComponent* Inventory = GetInventory())
	{
		Inventory->OnInventoryChanged.AddUniqueDynamic(this, &URootInventoryWidget::HandleInventoryChanged);
	}
	HandleInventoryChanged();
}

void URootInventoryWidget::NativeDestruct()
{
	if (URootInventoryComponent* Inventory = GetInventory())
	{
		Inventory->OnInventoryChanged.RemoveDynamic(this, &URootInventoryWidget::HandleInventoryChanged);
	}

	Super::NativeDestruct();
}

URootInventoryComponent* URootInventoryWidget::GetInventory() const
{
	const APlayerController* PlayerController = GetOwningPlayer();
	const ARootPlayerState* RootPlayerState =
		PlayerController ? PlayerController->GetPlayerState<ARootPlayerState>() : nullptr;
	return RootPlayerState ? RootPlayerState->GetInventory() : nullptr;
}

void URootInventoryWidget::CreateSlotWidgets(int32 SlotCount)
{
	SlotGrid->ClearChildren();
	SlotWidgets.Reset();

	if (!SlotWidgetClass)
	{
		return;
	}

	for (int32 Index = 0; Index < SlotCount; ++Index)
	{
		URootInventorySlotWidget* SlotWidget = CreateWidget<URootInventorySlotWidget>(this, SlotWidgetClass);
		SlotGrid->AddChildToUniformGrid(SlotWidget, Index / ColumnCount, Index % ColumnCount);
		SlotWidgets.Add(SlotWidget);
	}
}

void URootInventoryWidget::HandleInventoryChanged()
{
	const URootInventoryComponent* Inventory = GetInventory();
	if (!Inventory)
	{
		return;
	}

	const TArray<FRootItemStack>& Stacks = Inventory->GetSlots();
	if (SlotWidgets.Num() != Stacks.Num())
	{
		CreateSlotWidgets(Stacks.Num());
	}

	for (int32 Index = 0; Index < SlotWidgets.Num(); ++Index)
	{
		SlotWidgets[Index]->SetStack(Stacks[Index]);
	}
}
