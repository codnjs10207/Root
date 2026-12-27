#include "UI/RootBagWidget.h"

#include "Achievement/RootAchievements.h"
#include "Audio/RootAudioSubsystem.h"
#include "Blueprint/WidgetTree.h"
#include "Building/RootTreasureChest.h"
#include "Combat/RootArmoryComponent.h"
#include "Components/Border.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/Image.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Core/RootPlayerState.h"
#include "Engine/Texture2D.h"
#include "GameFramework/Pawn.h"
#include "Inventory/RootInventoryComponent.h"
#include "Inventory/RootItemData.h"
#include "Inventory/RootItemPickup.h"
#include "Player/RootPlayerController.h"
#include "UI/RootItemGridWidget.h"
#include "UI/RootQuickSlotWidget.h"
#include "UI/RootUIStyle.h"
#include "UObject/ConstructorHelpers.h"

#define LOCTEXT_NAMESPACE "RootBagWidget"

namespace
{
	constexpr int32 RootBagColumns = 5;
	constexpr float RootTrashWidth = 150.0f;
	constexpr float RootTrashIconSize = 96.0f;
	constexpr float RootBagQuickSlotBottom = 40.0f;

	// 여러 개를 떨어뜨리면 이만큼의 무더기로 나뉘어 흩어짐
	constexpr int32 RootMaxDropPiles = 4;

	const FLinearColor RootTrashFill = FLinearColor::FromSRGBColor(FColor(28, 24, 24, 200));
	const FLinearColor RootTrashReadyFill = FLinearColor::FromSRGBColor(FColor(110, 34, 26, 230));
	const FLinearColor RootTrashOutline = FLinearColor::FromSRGBColor(FColor(190, 140, 70));
	constexpr float RootTrashCorner = 6.0f;
}

URootTrashWidget::URootTrashWidget(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	static ConstructorHelpers::FObjectFinder<UTexture2D> TrashFinder(TEXT("/Game/Root/Art/Icons/T_Icon_Trash"));
	TrashTexture = TrashFinder.Object;
}

void URootTrashWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	UVerticalBox* Column = WidgetTree->ConstructWidget<UVerticalBox>();
	Column->AddChildToVerticalBox(URootUIStyle::CreateImage(*WidgetTree, TrashTexture, RootTrashIconSize))
		->SetHorizontalAlignment(HAlign_Center);
	UTextBlock* Label = URootUIStyle::CreateText(*WidgetTree, LOCTEXT("Trash", "버리기"), 18);
	URootUIStyle::ApplyTitle(*Label);
	Column->AddChildToVerticalBox(Label)->SetHorizontalAlignment(HAlign_Center);

	Panel = URootUIStyle::CreatePanel(*WidgetTree, *Column, RootTrashFill, RootTrashOutline, RootTrashCorner, FMargin(12.0f));
	Panel->SetVerticalAlignment(VAlign_Center);
	Panel->SetHorizontalAlignment(HAlign_Center);
	USizeBox* Box = WidgetTree->ConstructWidget<USizeBox>();
	Box->SetWidthOverride(RootTrashWidth);
	Box->SetContent(Panel);
	WidgetTree->RootWidget = Box;
	SetVisibility(ESlateVisibility::Visible);
}

void URootTrashWidget::SetReady(bool bReady)
{
	URootUIStyle::SetPanelColors(*Panel, bReady ? RootTrashReadyFill : RootTrashFill, RootTrashOutline, RootTrashCorner);
}

void URootTrashWidget::NativeOnDragEnter(const FGeometry& InGeometry, const FDragDropEvent& InDragDropEvent,
	UDragDropOperation* InOperation)
{
	SetReady(InOperation && InOperation->IsA<URootItemDragOperation>());
}

void URootTrashWidget::NativeOnDragLeave(const FDragDropEvent& InDragDropEvent, UDragDropOperation* InOperation)
{
	SetReady(false);
}

bool URootTrashWidget::NativeOnDrop(const FGeometry& InGeometry, const FDragDropEvent& InDragDropEvent,
	UDragDropOperation* InOperation)
{
	SetReady(false);
	const URootItemDragOperation* Operation = Cast<URootItemDragOperation>(InOperation);
	if (Operation && OnDropped)
	{
		OnDropped(*Operation);
	}
	return true;
}

void URootBagWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	UCanvasPanel* Canvas = WidgetTree->ConstructWidget<UCanvasPanel>();
	WidgetTree->RootWidget = Canvas;

	// 창 밖에 놓은 아이템도 받도록 화면 전체를 덮음
	UImage* Background = WidgetTree->ConstructWidget<UImage>();
	Background->SetColorAndOpacity(FLinearColor(0.0f, 0.0f, 0.0f, 0.2f));
	UCanvasPanelSlot* BackgroundSlot = Canvas->AddChildToCanvas(Background);
	BackgroundSlot->SetAnchors(FAnchors(0.0f, 0.0f, 1.0f, 1.0f));
	BackgroundSlot->SetOffsets(FMargin(0.0f));

	UVerticalBox* Column = WidgetTree->ConstructWidget<UVerticalBox>();
	UTextBlock* Title = URootUIStyle::CreateText(*WidgetTree, LOCTEXT("Title", "가방"), 26);
	URootUIStyle::ApplyTitle(*Title);
	Column->AddChildToVerticalBox(Title);
	Column->AddChildToVerticalBox(URootUIStyle::CreateText(*WidgetTree,
		LOCTEXT("Hint", "끌어서 옮기고, 창 밖에 놓으면 바닥에 떨어집니다"), 14))->SetPadding(FMargin(0.0f, 4.0f, 0.0f, 12.0f));

	UHorizontalBox* Row = WidgetTree->ConstructWidget<UHorizontalBox>();
	Column->AddChildToVerticalBox(Row);
	Grid = CreateWidget<URootItemGridWidget>(this, URootItemGridWidget::StaticClass());
	Grid->Setup(RootBagColumns, [this](int32 SlotIndex) { UseSlot(SlotIndex); });
	Grid->EnableDragging([this](int32 FromIndex, int32 ToIndex) { MoveSlot(FromIndex, ToIndex); });
	Row->AddChildToHorizontalBox(Grid);

	URootTrashWidget* Trash = CreateWidget<URootTrashWidget>(this, URootTrashWidget::StaticClass());
	Trash->SetOnDropped([this](const URootItemDragOperation& Operation) { ThrowAway(Operation.SlotIndex); });
	UHorizontalBoxSlot* TrashSlot = Row->AddChildToHorizontalBox(Trash);
	TrashSlot->SetPadding(FMargin(20.0f, 4.0f, 0.0f, 4.0f));
	TrashSlot->SetVerticalAlignment(VAlign_Fill);

	Window = URootUIStyle::CreateWindow(*WidgetTree, *Column);
	UCanvasPanelSlot* WindowSlot = Canvas->AddChildToCanvas(Window);
	WindowSlot->SetAnchors(FAnchors(0.5f, 0.45f));
	WindowSlot->SetAlignment(FVector2D(0.5, 0.5));
	WindowSlot->SetAutoSize(true);

	QuickSlots = CreateWidget<URootQuickSlotWidget>(this, URootQuickSlotWidget::StaticClass());
	UCanvasPanelSlot* QuickSlot = Canvas->AddChildToCanvas(QuickSlots);
	QuickSlot->SetAnchors(FAnchors(0.5f, 1.0f));
	QuickSlot->SetAlignment(FVector2D(0.5, 1.0));
	QuickSlot->SetPosition(FVector2D(0.0, -RootBagQuickSlotBottom));
	QuickSlot->SetAutoSize(true);
}

void URootBagWidget::NativeConstruct()
{
	Super::NativeConstruct();

	if (const ARootPlayerState* Holder = GetHolder())
	{
		Holder->GetInventory()->OnInventoryChanged.AddUniqueDynamic(this, &URootBagWidget::Refresh);
	}
	Refresh();
}

void URootBagWidget::NativeDestruct()
{
	if (const ARootPlayerState* Holder = GetHolder())
	{
		Holder->GetInventory()->OnInventoryChanged.RemoveDynamic(this, &URootBagWidget::Refresh);
	}

	Super::NativeDestruct();
}

bool URootBagWidget::NativeOnDrop(const FGeometry& InGeometry, const FDragDropEvent& InDragDropEvent, UDragDropOperation* InOperation)
{
	// 칸, 퀵슬롯, 쓰레기통이 받지 않은 것만 여기로 옴
	const URootItemDragOperation* Operation = Cast<URootItemDragOperation>(InOperation);
	if (!Operation)
	{
		return false;
	}

	// 창의 빈 곳에 놓은 것은 제자리로 돌아감
	const FVector2D Location = InDragDropEvent.GetScreenSpacePosition();
	if (!Window->GetCachedGeometry().IsUnderLocation(Location) && !QuickSlots->GetCachedGeometry().IsUnderLocation(Location))
	{
		DropOnGround(Operation->SlotIndex);
	}
	return true;
}

ARootPlayerState* URootBagWidget::GetHolder() const
{
	return GetOwningPlayerState<ARootPlayerState>();
}

void URootBagWidget::Refresh()
{
	if (const ARootPlayerState* Holder = GetHolder())
	{
		Grid->SetStacks(Holder->GetInventory()->GetSlots());
	}
}

void URootBagWidget::UseSlot(int32 SlotIndex)
{
	const ARootPlayerState* Holder = GetHolder();
	URootItemData* Item = Holder && Holder->GetInventory()->GetSlots().IsValidIndex(SlotIndex)
		? Holder->GetInventory()->GetSlots()[SlotIndex].Item.Get()
		: nullptr;
	if (!Item)
	{
		return;
	}

	if (Item->WeaponData)
	{
		Holder->GetArmory()->EquipAnywhere(Item);
	}
	else if (Item->ChestData && Holder->GetPawn())
	{
		// 여는 모습이 보이도록 가방을 먼저 닫음
		if (ARootPlayerController* PlayerController = Cast<ARootPlayerController>(GetOwningPlayer()))
		{
			PlayerController->CloseModal();
		}
		ARootTreasureChest::OpenFromBag(*Holder->GetPawn(), *Item);
	}
}

void URootBagWidget::MoveSlot(int32 FromIndex, int32 ToIndex)
{
	if (const ARootPlayerState* Holder = GetHolder())
	{
		Holder->GetInventory()->MoveSlot(FromIndex, ToIndex);
	}
}

void URootBagWidget::ThrowAway(int32 SlotIndex)
{
	const ARootPlayerState* Holder = GetHolder();
	if (Holder && Holder->GetInventory()->GetSlots().IsValidIndex(SlotIndex))
	{
		const int32 Count = Holder->GetInventory()->GetSlots()[SlotIndex].Count;
		Holder->GetInventory()->TakeFromSlot(SlotIndex, Count);
		URootAchievements::Report(*this, RootDeed::ThrowAway, Count);
		URootAudioSubsystem::Play(this, ERootSound::Button);
	}
}

void URootBagWidget::DropOnGround(int32 SlotIndex)
{
	const ARootPlayerState* Holder = GetHolder();
	const APawn* HolderPawn = Holder ? Holder->GetPawn() : nullptr;
	if (!HolderPawn || !Holder->GetInventory()->GetSlots().IsValidIndex(SlotIndex))
	{
		return;
	}

	const FRootItemStack Stack = Holder->GetInventory()->GetSlots()[SlotIndex];
	Holder->GetInventory()->TakeFromSlot(SlotIndex, Stack.Count);

	const int32 PileCount = FMath::Min(Stack.Count, RootMaxDropPiles);
	for (int32 Pile = 0; Pile < PileCount; ++Pile)
	{
		// 나누어떨어지지 않는 개수는 앞의 무더기부터 하나씩 더함
		FRootItemStack PileStack = Stack;
		PileStack.Count = Stack.Count / PileCount + (Pile < Stack.Count % PileCount ? 1 : 0);
		ARootItemPickup::SpawnDrop(HolderPawn, PileStack);
	}
}

#undef LOCTEXT_NAMESPACE
