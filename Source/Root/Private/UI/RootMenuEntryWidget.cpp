#include "UI/RootMenuEntryWidget.h"

#include "Components/Button.h"
#include "Components/TextBlock.h"

void URootMenuEntryWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	EntryButton->OnClicked.AddDynamic(this, &URootMenuEntryWidget::HandleClicked);
}

void URootMenuEntryWidget::SetEntry(const FText& Name, const FText& Detail, bool bAvailable, TFunction<void()> NewOnClicked)
{
	NameText->SetText(Name);
	DetailText->SetText(Detail);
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
