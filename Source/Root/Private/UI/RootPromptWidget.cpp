#include "UI/RootPromptWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/Image.h"
#include "Components/Overlay.h"
#include "Components/OverlaySlot.h"
#include "Components/ProgressBar.h"
#include "Components/SizeBox.h"
#include "Components/Slider.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Engine/Texture2D.h"
#include "Inventory/RootItemData.h"
#include "UI/RootButton.h"
#include "UI/RootUIMotion.h"
#include "UI/RootUIStyle.h"

#define LOCTEXT_NAMESPACE "RootPromptWidget"

namespace
{
	constexpr float RootPromptWidth = 460.0f;
	constexpr float RootAmountWidth = 90.0f;
	const FLinearColor RootPromptShade(0.0f, 0.0f, 0.0f, 0.55f);
}

void URootPromptWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	// 뒤의 창을 누르지 못하게 화면을 덮음
	UBorder* Shade = WidgetTree->ConstructWidget<UBorder>();
	Shade->SetBrushColor(RootPromptShade);
	Shade->SetHorizontalAlignment(HAlign_Center);
	Shade->SetVerticalAlignment(VAlign_Center);
	WidgetTree->RootWidget = Shade;

	UVerticalBox* Column = WidgetTree->ConstructWidget<UVerticalBox>();
	USizeBox* Box = WidgetTree->ConstructWidget<USizeBox>();
	Box->SetWidthOverride(RootPromptWidth);
	Box->SetContent(Column);
	Shade->SetContent(URootUIStyle::CreateWindow(*WidgetTree, *Box));

	TitleText = URootUIStyle::CreateText(*WidgetTree, FText::GetEmpty(), 22);
	URootUIStyle::ApplyTitle(*TitleText);
	TitleText->SetAutoWrapText(true);
	TitleText->SetJustification(ETextJustify::Center);
	Column->AddChildToVerticalBox(TitleText);

	UVerticalBox* AmountColumn = WidgetTree->ConstructWidget<UVerticalBox>();
	AmountPanel = AmountColumn;
	Column->AddChildToVerticalBox(AmountColumn)->SetPadding(FMargin(0.0f, 18.0f, 0.0f, 0.0f));

	UHorizontalBox* AmountRow = WidgetTree->ConstructWidget<UHorizontalBox>();
	AmountColumn->AddChildToVerticalBox(AmountRow)->SetHorizontalAlignment(HAlign_Center);
	const auto AddToRow = [AmountRow](UWidget* Widget)
	{
		UHorizontalBoxSlot* RowSlot = AmountRow->AddChildToHorizontalBox(Widget);
		RowSlot->SetPadding(FMargin(4.0f, 0.0f));
		RowSlot->SetVerticalAlignment(VAlign_Center);
	};

	ItemImage = WidgetTree->ConstructWidget<UImage>();
	URootUIStyle::SetImageSize(*ItemImage, FVector2D(64.0));
	AddToRow(URootUIStyle::CreateSlot(*WidgetTree, *ItemImage));
	AddToRow(URootButton::Create(*WidgetTree, INVTEXT("-"), 20, [this]() { SetAmount(Amount - 1); }));

	AmountText = URootUIStyle::CreateText(*WidgetTree, FText::GetEmpty(), 24);
	AmountText->SetJustification(ETextJustify::Center);
	USizeBox* AmountBox = WidgetTree->ConstructWidget<USizeBox>();
	AmountBox->SetWidthOverride(RootAmountWidth);
	AmountBox->SetContent(AmountText);
	AddToRow(AmountBox);

	AddToRow(URootButton::Create(*WidgetTree, INVTEXT("+"), 20, [this]() { SetAmount(Amount + 1); }));
	AddToRow(URootButton::Create(*WidgetTree, LOCTEXT("All", "전부"), 16, [this]() { SetAmount(MaxAmount); }));

	UOverlay* SliderLayers = WidgetTree->ConstructWidget<UOverlay>();
	AmountColumn->AddChildToVerticalBox(SliderLayers)->SetPadding(FMargin(20.0f, 14.0f, 20.0f, 0.0f));
	AmountBar = WidgetTree->ConstructWidget<UProgressBar>();
	URootUIStyle::ApplyProgressBar(*AmountBar);
	UOverlaySlot* BarSlot = SliderLayers->AddChildToOverlay(AmountBar);
	BarSlot->SetHorizontalAlignment(HAlign_Fill);
	BarSlot->SetVerticalAlignment(VAlign_Fill);
	BarSlot->SetPadding(FMargin(0.0f, 6.0f));
	AmountSlider = WidgetTree->ConstructWidget<USlider>();
	URootUIStyle::ApplySlider(*AmountSlider);
	AmountSlider->OnValueChanged.AddDynamic(this, &URootPromptWidget::HandleSliderChanged);
	UOverlaySlot* SliderSlot = SliderLayers->AddChildToOverlay(AmountSlider);
	SliderSlot->SetHorizontalAlignment(HAlign_Fill);
	SliderSlot->SetVerticalAlignment(VAlign_Fill);

	DetailText = URootUIStyle::CreateText(*WidgetTree, FText::GetEmpty(), 16);
	DetailText->SetAutoWrapText(true);
	DetailText->SetJustification(ETextJustify::Center);
	Column->AddChildToVerticalBox(DetailText)->SetPadding(FMargin(0.0f, 14.0f, 0.0f, 0.0f));

	UHorizontalBox* ButtonRow = WidgetTree->ConstructWidget<UHorizontalBox>();
	Column->AddChildToVerticalBox(ButtonRow)->SetPadding(FMargin(0.0f, 24.0f, 0.0f, 0.0f));
	ConfirmButton = URootButton::Create(*WidgetTree, FText::GetEmpty(), 18, [this]() { Confirm(); });
	ConfirmButton->SetSelected(true);
	CancelButton = URootButton::Create(*WidgetTree, LOCTEXT("Cancel", "취소"), 18, [this]() { Cancel(); });
	const TArray<URootButton*> Buttons = { ConfirmButton.Get(), CancelButton.Get() };
	for (URootButton* Button : Buttons)
	{
		UHorizontalBoxSlot* ButtonSlot = ButtonRow->AddChildToHorizontalBox(Button);
		ButtonSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
		ButtonSlot->SetPadding(FMargin(8.0f, 0.0f));
	}

	SetVisibility(ESlateVisibility::Collapsed);
}

void URootPromptWidget::Open(const FText& Title, const FText& ConfirmLabel)
{
	TitleText->SetText(Title);
	ConfirmButton->SetText(ConfirmLabel);
	CancelButton->SetVisibility(ESlateVisibility::Visible);
	AmountPanel->SetVisibility(bAskingAmount ? ESlateVisibility::SelfHitTestInvisible : ESlateVisibility::Collapsed);
	if (!URootUIMotion::Show(*this, true, ESlateVisibility::Visible))
	{
		SetVisibility(ESlateVisibility::Visible);
	}
	URootUIMotion::OpenWindows(*this);
}

void URootPromptWidget::Ask(const FText& Title, const FText& Detail, const FText& ConfirmLabel, TFunction<void()> OnConfirmed,
	TFunction<void()> OnCancelled)
{
	bAskingAmount = false;
	ConfirmAction = [Action = MoveTemp(OnConfirmed)](int32) { Action(); };
	CancelAction = MoveTemp(OnCancelled);
	DetailText->SetText(Detail);
	Open(Title, ConfirmLabel);
}

void URootPromptWidget::Notify(const FText& Title, const FText& Detail, const FText& ConfirmLabel, TFunction<void()> OnConfirmed)
{
	Ask(Title, Detail, ConfirmLabel, MoveTemp(OnConfirmed));
	CancelButton->SetVisibility(ESlateVisibility::Collapsed);
}

void URootPromptWidget::AskAmount(const URootItemData& Item, const FText& Title, int32 NewMaxAmount, int32 NewUnitPrice,
	const FText& ConfirmLabel, TFunction<void(int32)> OnConfirmed)
{
	bAskingAmount = true;
	ConfirmAction = MoveTemp(OnConfirmed);
	CancelAction = nullptr;
	MaxAmount = FMath::Max(NewMaxAmount, 1);
	UnitPrice = NewUnitPrice;

	ItemImage->SetVisibility(Item.Icon ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Hidden);
	if (Item.Icon)
	{
		ItemImage->SetBrushFromTexture(Item.Icon);
	}
	SetAmount(MaxAmount);
	Open(Title, ConfirmLabel);
}

void URootPromptWidget::SetAmount(int32 NewAmount)
{
	Amount = FMath::Clamp(NewAmount, 1, MaxAmount);
	AmountText->SetText(FText::AsNumber(Amount));

	const float Ratio = MaxAmount > 1 ? static_cast<float>(Amount - 1) / (MaxAmount - 1) : 1.0f;
	AmountSlider->SetValue(Ratio);
	AmountBar->SetPercent(Ratio);
	DetailText->SetText(UnitPrice > 0
		? FText::Format(LOCTEXT("AmountPrice", "가진 개수 {0}개, {1} 코인"), FText::AsNumber(MaxAmount), FText::AsNumber(Amount * UnitPrice))
		: FText::Format(LOCTEXT("AmountOnly", "가진 개수 {0}개"), FText::AsNumber(MaxAmount)));
}

void URootPromptWidget::HandleSliderChanged(float Value)
{
	// SetAmount가 슬라이더를 다시 옮길 때는 개수가 같으므로 멈춤
	const int32 NewAmount = 1 + FMath::RoundToInt32(Value * (MaxAmount - 1));
	if (NewAmount != Amount)
	{
		SetAmount(NewAmount);
	}
}

void URootPromptWidget::Confirm()
{
	URootUIMotion::Show(*this, false);
	const TFunction<void(int32)> Action = MoveTemp(ConfirmAction);
	ConfirmAction = nullptr;
	if (Action)
	{
		Action(Amount);
	}
}

void URootPromptWidget::Cancel()
{
	URootUIMotion::Show(*this, false);
	const TFunction<void()> Action = MoveTemp(CancelAction);
	CancelAction = nullptr;
	if (Action)
	{
		Action();
	}
}

#undef LOCTEXT_NAMESPACE
