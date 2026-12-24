#include "UI/RootMenuWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Components/Button.h"
#include "Components/ButtonSlot.h"
#include "Components/PanelWidget.h"
#include "Components/TextBlock.h"
#include "Player/RootPlayerController.h"
#include "UI/RootMenuEntryWidget.h"
#include "UI/RootUIStyle.h"

DEFINE_LOG_CATEGORY_STATIC(LogRootMenu, Log, All);

void URootMenuWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	CloseButton->OnClicked.AddDynamic(this, &URootMenuWidget::HandleCloseClicked);

	URootUIStyle::ApplyFonts(*WidgetTree);
	URootUIStyle::ApplyWindow(*EntryList);
	URootUIStyle::ApplyTitle(*TitleText);
	URootUIStyle::ApplyButton(*CloseButton);

	// 글자만 한 버튼은 테두리가 눌리므로 안쪽을 넓힘
	UWidget* CloseLabel = CloseButton->GetContent();
	if (UButtonSlot* CloseLabelSlot = CloseLabel ? Cast<UButtonSlot>(CloseLabel->Slot) : nullptr)
	{
		CloseLabelSlot->SetPadding(FMargin(6.0f, 7.0f));
	}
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
	Header->SetAutoWrapText(true);
	URootUIStyle::ApplyTitle(*Header);
	EntryList->AddChild(Header);
}

void URootMenuWidget::AddText(const FText& Text)
{
	UTextBlock* TextBlock = WidgetTree->ConstructWidget<UTextBlock>();
	TextBlock->SetText(Text);
	TextBlock->SetAutoWrapText(true);
	TextBlock->SetColorAndOpacity(FSlateColor(URootUIStyle::GetTextColor()));

	FSlateFontInfo Font = TextBlock->GetFont();
	Font.Size = TextFontSize;
	TextBlock->SetFont(Font);
	URootUIStyle::ApplyText(*TextBlock);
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
