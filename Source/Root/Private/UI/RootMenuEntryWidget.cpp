#include "UI/RootMenuEntryWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Components/Button.h"
#include "Components/ButtonSlot.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/Image.h"
#include "Components/TextBlock.h"
#include "Engine/Texture2D.h"
#include "UI/RootUIStyle.h"

void URootMenuEntryWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	EntryButton->OnClicked.AddDynamic(this, &URootMenuEntryWidget::HandleClicked);
	CreateIconImage();

	URootUIStyle::ApplyFonts(*WidgetTree);
	URootUIStyle::ApplyButton(*EntryButton);
	NameText->SetColorAndOpacity(FSlateColor(URootUIStyle::GetTextColor()));
	DetailText->SetColorAndOpacity(FSlateColor(URootUIStyle::GetTitleColor()));
	if (DescriptionText)
	{
		// 글꼴이 줄의 아래쪽에 그려져서 설명의 마지막 줄이 테두리에 닿지 않게 띄움
		DescriptionText->SetMargin(FMargin(0.0f, 0.0f, 0.0f, 6.0f));
	}
}

void URootMenuEntryWidget::CreateIconImage()
{
	UWidget* Content = EntryButton->GetContent();
	const UButtonSlot* ContentSlot = Content ? Cast<UButtonSlot>(Content->Slot) : nullptr;
	if (!ContentSlot)
	{
		return;
	}

	// 옮기면 슬롯이 새로 만들어지므로 디자이너에서 정한 값을 먼저 기억
	const FMargin ContentPadding = ContentSlot->GetPadding();
	const EHorizontalAlignment HorizontalAlignment = ContentSlot->GetHorizontalAlignment();
	const EVerticalAlignment VerticalAlignment = ContentSlot->GetVerticalAlignment();

	UHorizontalBox* Row = WidgetTree->ConstructWidget<UHorizontalBox>();

	IconImage = WidgetTree->ConstructWidget<UImage>();
	URootUIStyle::SetImageSize(*IconImage, FVector2D(IconSize));
	IconImage->SetVisibility(ESlateVisibility::Collapsed);
	UHorizontalBoxSlot* IconSlot = Row->AddChildToHorizontalBox(IconImage);
	IconSlot->SetPadding(FMargin(0.0f, 0.0f, 12.0f, 0.0f));
	IconSlot->SetVerticalAlignment(VAlign_Center);

	Content->RemoveFromParent();
	UHorizontalBoxSlot* TextSlot = Row->AddChildToHorizontalBox(Content);
	TextSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
	TextSlot->SetHorizontalAlignment(HorizontalAlignment);
	TextSlot->SetVerticalAlignment(VerticalAlignment);

	if (UButtonSlot* RowSlot = Cast<UButtonSlot>(EntryButton->SetContent(Row)))
	{
		RowSlot->SetPadding(ContentPadding);
		RowSlot->SetHorizontalAlignment(HAlign_Fill);
		RowSlot->SetVerticalAlignment(VAlign_Fill);
	}
}

void URootMenuEntryWidget::SetEntry(const FText& Name, const FText& Detail, const FText& Description, UTexture2D* Icon,
	bool bAvailable, TFunction<void()> NewOnClicked)
{
	NameText->SetText(Name);
	DetailText->SetText(Detail);
	if (DescriptionText)
	{
		DescriptionText->SetText(Description);
		DescriptionText->SetVisibility(Description.IsEmpty() ? ESlateVisibility::Collapsed : ESlateVisibility::HitTestInvisible);
	}
	if (IconImage)
	{
		if (Icon)
		{
			IconImage->SetBrushFromTexture(Icon);
		}
		IconImage->SetVisibility(Icon ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	}
	EntryButton->SetIsEnabled(bAvailable);
	OnClicked = MoveTemp(NewOnClicked);
}

void URootMenuEntryWidget::HandleClicked()
{
	if (OnClicked)
	{
		OnClicked();
	}
}
