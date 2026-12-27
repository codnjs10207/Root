#include "UI/RootMailWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/Image.h"
#include "Components/ScrollBox.h"
#include "Components/ScrollBoxSlot.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Core/RootGameState.h"
#include "Core/RootKeys.h"
#include "Core/RootPlayerState.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "Inventory/RootItemData.h"
#include "Mail/RootLetterData.h"
#include "Mail/RootMailComponent.h"
#include "Player/RootPlayerController.h"
#include "TimerManager.h"
#include "UI/RootButton.h"
#include "UI/RootUIMotion.h"
#include "UI/RootUIStyle.h"

#define LOCTEXT_NAMESPACE "RootMailWidget"

namespace
{
	const FVector2D RootMailSize(1120.0, 720.0);
	constexpr float RootMailListWidth = 390.0f;
	constexpr float RootMailFaceSize = 72.0f;
	constexpr float RootMailGiftSize = 64.0f;
	constexpr float RootReadOpacity = 0.55f;
	const FLinearColor RootPaperColor = FLinearColor::FromSRGBColor(FColor(232, 214, 178));
	const FLinearColor RootPaperLine = FLinearColor::FromSRGBColor(FColor(150, 112, 62));
	const FLinearColor RootInkColor = FLinearColor::FromSRGBColor(FColor(58, 38, 22));
	const FLinearColor RootFaintInkColor = FLinearColor::FromSRGBColor(FColor(120, 88, 54));
	const FLinearColor RootMailRowColor = FLinearColor::FromSRGBColor(FColor(30, 22, 14, 190));
	const FLinearColor RootMailRowLine = FLinearColor::FromSRGBColor(FColor(120, 86, 44));
	const FLinearColor RootMailOpenLine = FLinearColor::FromSRGBColor(FColor(255, 206, 96));

	UHorizontalBoxSlot* AddToMailRow(UHorizontalBox& Row, UWidget& Widget, float Gap)
	{
		UHorizontalBoxSlot* RowSlot = Row.AddChildToHorizontalBox(&Widget);
		RowSlot->SetPadding(FMargin(0.0f, 0.0f, Gap, 0.0f));
		RowSlot->SetVerticalAlignment(VAlign_Center);
		return RowSlot;
	}

	UTextBlock* CreateInkText(UWidgetTree& WidgetTree, const FText& Text, int32 FontSize, const FLinearColor& Color)
	{
		UTextBlock* TextBlock = URootUIStyle::CreateText(WidgetTree, Text, FontSize);
		TextBlock->SetColorAndOpacity(Color);
		TextBlock->SetShadowOffset(FVector2D::ZeroVector);
		TextBlock->SetAutoWrapText(true);
		return TextBlock;
	}
}

URootMailComponent* URootMailWidget::GetMail() const
{
	const ARootGameState* RootGameState = GetWorld()->GetGameState<ARootGameState>();
	return RootGameState ? RootGameState->GetMail() : nullptr;
}

void URootMailWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	UCanvasPanel* Canvas = WidgetTree->ConstructWidget<UCanvasPanel>();
	WidgetTree->RootWidget = Canvas;

	UVerticalBox* Column = WidgetTree->ConstructWidget<UVerticalBox>();
	Column->AddChildToVerticalBox(CreateTitleRow())->SetPadding(FMargin(0.0f, 0.0f, 0.0f, 16.0f));
	UHorizontalBox* Body = WidgetTree->ConstructWidget<UHorizontalBox>();
	Column->AddChildToVerticalBox(Body)->SetSize(FSlateChildSize(ESlateSizeRule::Fill));

	LetterList = WidgetTree->ConstructWidget<UScrollBox>();
	USizeBox* ListBox = WidgetTree->ConstructWidget<USizeBox>();
	ListBox->SetWidthOverride(RootMailListWidth);
	ListBox->AddChild(LetterList);
	Body->AddChildToHorizontalBox(ListBox)->SetPadding(FMargin(0.0f, 0.0f, 18.0f, 0.0f));

	Page = WidgetTree->ConstructWidget<UVerticalBox>();
	Body->AddChildToHorizontalBox(URootUIStyle::CreatePanel(*WidgetTree, *Page, RootPaperColor, RootPaperLine, 10.0f, FMargin(34.0f, 28.0f)))
		->SetSize(FSlateChildSize(ESlateSizeRule::Fill));

	UCanvasPanelSlot* WindowSlot = Canvas->AddChildToCanvas(URootUIStyle::CreateWindow(*WidgetTree, *Column));
	WindowSlot->SetAnchors(FAnchors(0.5f));
	WindowSlot->SetAlignment(FVector2D(0.5, 0.5));
	WindowSlot->SetSize(RootMailSize);
}

void URootMailWidget::NativeConstruct()
{
	Super::NativeConstruct();

	ShowEmptyPage();
	RefreshList();
}

UWidget* URootMailWidget::CreateTitleRow()
{
	UHorizontalBox* Row = WidgetTree->ConstructWidget<UHorizontalBox>();
	UTextBlock* Title = URootUIStyle::CreateText(*WidgetTree, LOCTEXT("Title", "우체통"), 28);
	URootUIStyle::ApplyTitle(*Title);
	AddToMailRow(*Row, *Title, 0.0f)->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
	AddToMailRow(*Row, *URootButton::Create(*WidgetTree, LOCTEXT("Close", "닫기"), 18, [this]()
	{
		if (ARootPlayerController* PlayerController = Cast<ARootPlayerController>(GetOwningPlayer()))
		{
			PlayerController->CloseModal();
		}
	}), 0.0f);
	return Row;
}

void URootMailWidget::RefreshList()
{
	const float ScrollOffset = LetterList->GetScrollOffset();
	LetterList->ClearChildren();
	const URootMailComponent* Mail = GetMail();
	for (int32 Index = Mail ? Mail->GetLetters().Num() - 1 : INDEX_NONE; Index >= 0; --Index)
	{
		CastChecked<UScrollBoxSlot>(LetterList->AddChild(CreateLetterRow(Index)))->SetPadding(FMargin(0.0f, 0.0f, 8.0f, 8.0f));
	}
	LetterList->SetScrollOffset(ScrollOffset);
}

UWidget* URootMailWidget::CreateLetterRow(int32 Index)
{
	const FRootLetter& Letter = GetMail()->GetLetters()[Index];
	UVerticalBox* Texts = WidgetTree->ConstructWidget<UVerticalBox>();
	UTextBlock* Title = URootUIStyle::CreateText(*WidgetTree, Letter.Data->Title, 18);
	Title->SetTextOverflowPolicy(ETextOverflowPolicy::Ellipsis);
	Texts->AddChildToVerticalBox(Title);
	const bool bGiftLeft = Letter.Data->HasGift() && !Letter.bGiftTaken;
	Texts->AddChildToVerticalBox(URootUIStyle::CreateText(*WidgetTree,
		FText::Format(bGiftLeft ? LOCTEXT("DayGift", "{0}일째, 선물이 들어 있음") : LOCTEXT("Day", "{0}일째"),
			FText::AsNumber(Letter.ArrivedDay)), 14))->SetPadding(FMargin(0.0f, 6.0f, 0.0f, 0.0f));
	Texts->SetRenderOpacity(Letter.bRead ? RootReadOpacity : 1.0f);

	UHorizontalBox* Row = WidgetTree->ConstructWidget<UHorizontalBox>();
	AddToMailRow(*Row, *URootUIStyle::CreateImage(*WidgetTree, Letter.Data->SenderFace, RootMailFaceSize), 14.0f);
	AddToMailRow(*Row, *Texts, 0.0f)->SetSize(FSlateChildSize(ESlateSizeRule::Fill));

	const bool bOpen = Index == OpenIndex;
	UBorder* Panel = URootUIStyle::CreatePanel(*WidgetTree, *Row, RootMailRowColor, bOpen ? RootMailOpenLine : RootMailRowLine, 10.0f,
		FMargin(12.0f, 10.0f));
	return URootButton::CreateWithContent(*WidgetTree, *Panel, FMargin(0.0f), [this, Index]() { ShowLetter(Index); });
}

void URootMailWidget::ShowEmptyPage()
{
	Page->ClearChildren();
	const URootMailComponent* Mail = GetMail();
	const bool bHasLetters = Mail && !Mail->GetLetters().IsEmpty();
	Page->AddChildToVerticalBox(CreateInkText(*WidgetTree,
		bHasLetters ? LOCTEXT("Choose", "읽을 편지를 골라 주세요.") : LOCTEXT("Empty", "아직 온 편지가 없습니다."), 20, RootFaintInkColor));
}

void URootMailWidget::ShowLetter(int32 Index)
{
	URootMailComponent* Mail = GetMail();
	if (!Mail || !Mail->GetLetters().IsValidIndex(Index))
	{
		return;
	}

	if (OpenIndex != Index)
	{
		bGiftFailed = false;
		URootUIMotion::Play(*Page, ERootMotion::Fade);
	}
	OpenIndex = Index;
	Mail->MarkRead(Index);

	const URootLetterData& Letter = *Mail->GetLetters()[Index].Data;
	Page->ClearChildren();
	Page->AddChildToVerticalBox(CreateInkText(*WidgetTree, Letter.Title, 25, RootInkColor))->SetPadding(FMargin(0.0f, 0.0f, 0.0f, 18.0f));

	UScrollBox* BodyScroll = WidgetTree->ConstructWidget<UScrollBox>();
	UTextBlock* BodyText = CreateInkText(*WidgetTree, FRootKeys::Describe(Letter.Body), 19, RootInkColor);
	BodyText->SetLineHeightPercentage(1.3f);
	BodyScroll->AddChild(BodyText);
	Page->AddChildToVerticalBox(BodyScroll)->SetSize(FSlateChildSize(ESlateSizeRule::Fill));

	UVerticalBoxSlot* SenderSlot = Page->AddChildToVerticalBox(CreateInkText(*WidgetTree,
		FText::Format(LOCTEXT("From", "{0} 보냄"), Letter.SenderName), 18, RootFaintInkColor));
	SenderSlot->SetHorizontalAlignment(HAlign_Right);
	SenderSlot->SetPadding(FMargin(0.0f, 14.0f, 0.0f, 0.0f));

	if (Letter.HasGift())
	{
		AddGift(Index);
	}

	// 누른 버튼이 자기 처리 도중에 지워지지 않도록 목록은 다음 틱에 다시 만듦
	GetWorld()->GetTimerManager().SetTimerForNextTick(this, &URootMailWidget::RefreshList);
}

void URootMailWidget::AddGift(int32 Index)
{
	const FRootLetter& Letter = GetMail()->GetLetters()[Index];
	UHorizontalBox* Row = WidgetTree->ConstructWidget<UHorizontalBox>();
	for (const FRootItemStack& Stack : Letter.Data->GiftItems)
	{
		if (!Stack.IsEmpty())
		{
			AddToMailRow(*Row, *URootUIStyle::CreateImage(*WidgetTree, Stack.Item->Icon, RootMailGiftSize), 6.0f);
			UTextBlock* Count = CreateInkText(*WidgetTree,
				FText::Format(LOCTEXT("GiftCount", "{0} {1}개"), Stack.Item->DisplayName, FText::AsNumber(Stack.Count)), 17, RootInkColor);
			Count->SetAutoWrapText(false);
			AddToMailRow(*Row, *Count, 18.0f);
		}
	}
	if (Letter.Data->GiftCoins > 0)
	{
		UTextBlock* Coins = CreateInkText(*WidgetTree,
			FText::Format(LOCTEXT("GiftCoins", "{0} 코인"), FText::AsNumber(Letter.Data->GiftCoins)), 17, RootInkColor);
		Coins->SetAutoWrapText(false);
		AddToMailRow(*Row, *Coins, 18.0f);
	}

	UTextBlock* Notice = CreateInkText(*WidgetTree,
		bGiftFailed ? LOCTEXT("BagFull", "가방에 자리가 모자랍니다.") : FText::GetEmpty(), 15, RootFaintInkColor);
	UHorizontalBoxSlot* NoticeSlot = AddToMailRow(*Row, *Notice, 10.0f);
	NoticeSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
	if (Letter.bGiftTaken)
	{
		UTextBlock* Taken = CreateInkText(*WidgetTree, LOCTEXT("Taken", "받음"), 17, RootFaintInkColor);
		Taken->SetAutoWrapText(false);
		AddToMailRow(*Row, *Taken, 0.0f);
	}
	else
	{
		AddToMailRow(*Row, *URootButton::Create(*WidgetTree, LOCTEXT("Take", "선물 받기"), 18, [this, Index]() { TakeGift(Index); }), 0.0f);
	}
	Page->AddChildToVerticalBox(Row)->SetPadding(FMargin(0.0f, 16.0f, 0.0f, 0.0f));
}

void URootMailWidget::TakeGift(int32 Index)
{
	ARootPlayerState* RootPlayerState = GetOwningPlayer()->GetPlayerState<ARootPlayerState>();
	URootMailComponent* Mail = GetMail();
	if (RootPlayerState && Mail)
	{
		bGiftFailed = !Mail->TakeGift(Index, *RootPlayerState);
		GetWorld()->GetTimerManager().SetTimerForNextTick(FTimerDelegate::CreateWeakLambda(this, [this, Index]() { ShowLetter(Index); }));
	}
}

#undef LOCTEXT_NAMESPACE
