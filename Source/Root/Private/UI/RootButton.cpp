#include "UI/RootButton.h"

#include "Blueprint/WidgetTree.h"
#include "Components/ButtonSlot.h"
#include "Components/TextBlock.h"
#include "UI/RootUIStyle.h"

URootButton* URootButton::Create(UWidgetTree& WidgetTree, const FText& Text, int32 FontSize, TFunction<void()> OnPressed)
{
	UTextBlock* Label = URootUIStyle::CreateText(WidgetTree, Text, FontSize);
	URootButton* Button = CreateWithContent(WidgetTree, *Label, FMargin(16.0f, 8.0f), MoveTemp(OnPressed));
	Button->Label = Label;
	if (UButtonSlot* LabelSlot = Cast<UButtonSlot>(Label->Slot))
	{
		LabelSlot->SetHorizontalAlignment(HAlign_Center);
	}
	return Button;
}

URootButton* URootButton::CreateWithContent(UWidgetTree& WidgetTree, UWidget& Content, const FMargin& Padding,
	TFunction<void()> OnPressed)
{
	URootButton* Button = WidgetTree.ConstructWidget<URootButton>();
	Button->Action = MoveTemp(OnPressed);
	if (UButtonSlot* ContentSlot = Cast<UButtonSlot>(Button->AddChild(&Content)))
	{
		ContentSlot->SetPadding(Padding);
		ContentSlot->SetHorizontalAlignment(HAlign_Fill);
		ContentSlot->SetVerticalAlignment(VAlign_Center);
	}

	URootUIStyle::ApplyButton(*Button);
	Button->OnClicked.AddDynamic(Button, &URootButton::HandleClicked);
	return Button;
}

void URootButton::SetText(const FText& Text)
{
	if (Label)
	{
		Label->SetText(Text);
	}
}

void URootButton::SetSelected(bool bSelected)
{
	URootUIStyle::ApplyButton(*this, bSelected);
	if (Label)
	{
		Label->SetColorAndOpacity(FSlateColor(bSelected ? URootUIStyle::GetTitleColor() : URootUIStyle::GetTextColor()));
	}
}

void URootButton::HandleClicked()
{
	if (Action)
	{
		// 동작이 창을 지워도 끝까지 실행되도록 복사
		const TFunction<void()> ActionCopy = Action;
		ActionCopy();
	}
}
