#include "UI/RootMenuWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Components/Button.h"
#include "Components/PanelWidget.h"
#include "Components/TextBlock.h"
#include "Player/RootPlayerController.h"
#include "UI/RootMenuEntryWidget.h"

DEFINE_LOG_CATEGORY_STATIC(LogRootMenu, Log, All);

void URootMenuWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	CloseButton->OnClicked.AddDynamic(this, &URootMenuWidget::HandleCloseClicked);
}

void URootMenuWidget::NativeConstruct()
{
	Super::NativeConstruct();

	Refresh();
}

void URootMenuWidget::SetContent(const FText& NewTitle, FBuildContent NewBuildContent)
{
	MenuTitle = NewTitle;
	BuildContent = MoveTemp(NewBuildContent);
}

void URootMenuWidget::Refresh()
{
	TitleText->SetText(MenuTitle);
	EntryList->ClearChildren();

	if (BuildContent)
	{
		BuildContent(*this);
	}
}

void URootMenuWidget::AddHeader(const FText& Text)
{
	UTextBlock* Header = WidgetTree->ConstructWidget<UTextBlock>();
	Header->SetText(Text);
	EntryList->AddChild(Header);
}

void URootMenuWidget::AddText(const FText& Text)
{
	UTextBlock* TextBlock = WidgetTree->ConstructWidget<UTextBlock>();
	TextBlock->SetText(Text);
	TextBlock->SetAutoWrapText(true);

	FSlateFontInfo Font = TextBlock->GetFont();
	Font.Size = TextFontSize;
	TextBlock->SetFont(Font);
	EntryList->AddChild(TextBlock);
}

void URootMenuWidget::AddEntry(const FText& Name, const FText& Detail, bool bAvailable, TFunction<void()> OnClicked,
	const FText& Description, UTexture2D* Icon)
{
	if (!EntryWidgetClass)
	{
		UE_LOG(LogRootMenu, Warning, TEXT("EntryWidgetClass is not set on %s."), *GetClass()->GetName());
		return;
	}

	URootMenuEntryWidget* Entry = CreateWidget<URootMenuEntryWidget>(this, EntryWidgetClass);
	Entry->SetEntry(Name, Detail, Description, Icon, bAvailable, [this, Action = MoveTemp(OnClicked)]()
	{
		Action();

		// 동작이 창을 닫았으면 새로 채우지 않음
		if (IsInViewport())
		{
			Refresh();
		}
	});
	EntryList->AddChild(Entry);
}

void URootMenuWidget::HandleCloseClicked()
{
	if (ARootPlayerController* PlayerController = Cast<ARootPlayerController>(GetOwningPlayer()))
	{
		PlayerController->CloseModal();
	}
}
