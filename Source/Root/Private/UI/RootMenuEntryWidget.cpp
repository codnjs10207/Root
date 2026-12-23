#include "UI/RootMenuEntryWidget.h"

#include "Components/Button.h"
#include "Components/TextBlock.h"

void URootMenuEntryWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	EntryButton->OnClicked.AddDynamic(this, &URootMenuEntryWidget::HandleClicked);
}

void URootMenuEntryWidget::SetEntry(const FText& Name, const FText& Detail, const FText& Description, bool bAvailable,
	TFunction<void()> NewOnClicked)
{
	NameText->SetText(Name);
	DetailText->SetText(Detail);
	if (DescriptionText)
	{
		DescriptionText->SetText(Description);
		DescriptionText->SetVisibility(Description.IsEmpty() ? ESlateVisibility::Collapsed : ESlateVisibility::HitTestInvisible);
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
