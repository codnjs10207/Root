#include "UI/RootJournalWidget.h"

#include "Achievement/RootAchievements.h"
#include "Blueprint/WidgetTree.h"
#include "Brushes/SlateNoResource.h"
#include "Components/Border.h"
#include "Components/ButtonSlot.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/Image.h"
#include "Components/Overlay.h"
#include "Components/OverlaySlot.h"
#include "Components/ProgressBar.h"
#include "Components/ScrollBox.h"
#include "Components/ScrollBoxSlot.h"
#include "Components/SizeBox.h"
#include "Components/Spacer.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Components/WrapBox.h"
#include "Core/RootGameState.h"
#include "Core/RootKeys.h"
#include "Core/RootPlayerState.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "Inventory/RootInventoryComponent.h"
#include "Inventory/RootItemData.h"
#include "Memory/RootMemoryComponent.h"
#include "Memory/RootTitanData.h"
#include "Player/RootPlayerController.h"
#include "Quest/RootCommissionComponent.h"
#include "Quest/RootErrandComponent.h"
#include "Quest/RootQuestComponent.h"
#include "UI/RootButton.h"
#include "UI/RootCollectionWidget.h"
#include "UI/RootUIMotion.h"
#include "UI/RootUIStyle.h"
#include "UObject/ConstructorHelpers.h"
#include "Weather/RootWeatherData.h"

#define LOCTEXT_NAMESPACE "RootJournalWidget"

namespace
{
	const FVector2D RootJournalSize(820.0, 700.0);

	// 창 안쪽의 왼쪽 위에서 탭까지. 모든 탭은 창의 테두리 바로 위에서 끝나 테두리의 선이 끊기지 않음
	const FVector2D RootTabOffset(10.0, -106.0);
	constexpr float RootSelectedTabHeight = 56.0f;
	constexpr float RootTabHeight = 47.0f;
	constexpr float RootTabDrop = 9.0f;
	constexpr float RootTabGap = 4.0f;
	constexpr float RootTabSidePadding = 26.0f;
	constexpr float RootTabTextTop = 14.0f;
	constexpr float RootSelectedTabTextTop = 17.0f;

	constexpr int32 RootJournalColumns = 2;
	constexpr float RootJournalGap = 10.0f;

	// 창의 폭에서 이 빈틈과 막대를 빼면 도감의 여섯 칸이 꼭 들어감
	constexpr float RootJournalScrollGap = 6.0f;
	constexpr float RootCommissionIconSize = 68.0f;
	const FLinearColor RootJournalNoteColor = FLinearColor::FromSRGBColor(FColor(190, 172, 140));
	const FLinearColor RootJournalReadyColor = FLinearColor::FromSRGBColor(FColor(150, 214, 120));
	const FLinearColor RootJournalRowColor = FLinearColor::FromSRGBColor(FColor(30, 22, 14, 170));
	const FLinearColor RootJournalRowLine = FLinearColor::FromSRGBColor(FColor(120, 86, 44));

	constexpr float RootAchievementHeight = 88.0f;
	constexpr float RootAchievementIconSize = 64.0f;
	constexpr float RootAchievementBarHeight = 20.0f;
	const FLinearColor RootAchievementDoneColor = FLinearColor::FromSRGBColor(FColor(58, 44, 22, 200));
	const FLinearColor RootAchievementDoneLine = FLinearColor::FromSRGBColor(FColor(200, 150, 74));
	const FLinearColor RootAchievementLine = FLinearColor::FromSRGBColor(FColor(120, 86, 44, 85));
	const FLinearColor RootAchievementLockedTint(0.34f, 0.34f, 0.34f);
	const FLinearColor RootAchievementBarColor = FLinearColor::FromSRGBColor(FColor(222, 168, 88));

	const FLinearColor RootMainQuestTagColor = FLinearColor::FromSRGBColor(FColor(208, 160, 80));
	const FLinearColor RootErrandTagColor = FLinearColor::FromSRGBColor(FColor(127, 166, 180));
	const FLinearColor RootTagTextColor = FLinearColor::FromSRGBColor(FColor(28, 20, 10));
	const FLinearColor RootObjectiveColor = FLinearColor::FromSRGBColor(FColor(12, 17, 25, 102));
	const FLinearColor RootObjectiveBoxLine = FLinearColor::FromSRGBColor(FColor(160, 122, 66));
	constexpr float RootObjectiveMarkSize = 22.0f;
	constexpr float RootHeaderArrowSize = 24.0f;
	constexpr float RootHeaderArrowGap = 8.0f;

	const FLinearColor RootGuideColor = FLinearColor::FromSRGBColor(FColor(66, 50, 20, 240));
	const FLinearColor RootGuideLine = FLinearColor::FromSRGBColor(FColor(255, 206, 74));

	void AddToRow(UHorizontalBox& Row, UWidget& Widget, float Gap, bool bFill = false)
	{
		UHorizontalBoxSlot* RowSlot = Row.AddChildToHorizontalBox(&Widget);
		RowSlot->SetPadding(FMargin(0.0f, 0.0f, Gap, 0.0f));
		RowSlot->SetVerticalAlignment(VAlign_Center);
		if (bFill)
		{
			RowSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
		}
	}

	// 한 줄에 Columns개씩 같은 폭으로 놓음
	void FillGrid(UWidgetTree& WidgetTree, UVerticalBox& Grid, const TArray<UWidget*>& Cells, int32 Columns)
	{
		for (int32 Start = 0; Start < Cells.Num(); Start += Columns)
		{
			UHorizontalBox* Row = WidgetTree.ConstructWidget<UHorizontalBox>();
			for (int32 Column = 0; Column < Columns; ++Column)
			{
				// 마지막 줄이 모자라면 빈칸을 채움
				UWidget* Cell = Cells.IsValidIndex(Start + Column) ? Cells[Start + Column] : WidgetTree.ConstructWidget<USpacer>();
				AddToRow(*Row, *Cell, Column < Columns - 1 ? RootJournalGap : 0.0f, true);
			}
			Grid.AddChildToVerticalBox(Row)->SetPadding(FMargin(0.0f, 0.0f, 0.0f, RootJournalGap));
		}
	}
}

URootJournalWidget::URootJournalWidget(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	static ConstructorHelpers::FObjectFinder<UTexture2D> LockFinder(TEXT("/Game/Root/Art/Icons/T_Icon_Lock"));
	static ConstructorHelpers::FObjectFinder<UTexture2D> CheckFinder(TEXT("/Game/Root/Art/UI/T_UI_Check"));
	static ConstructorHelpers::FObjectFinder<UTexture2D> ArrowFinder(TEXT("/Game/Root/Art/UI/T_UI_Arrow"));
	LockTexture = LockFinder.Object;
	ArrowTexture = ArrowFinder.Object;
	CheckTexture = CheckFinder.Object;
}

void URootJournalWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	UCanvasPanel* Canvas = WidgetTree->ConstructWidget<UCanvasPanel>();
	WidgetTree->RootWidget = Canvas;

	UVerticalBox* Column = WidgetTree->ConstructWidget<UVerticalBox>();
	USizeBox* Box = WidgetTree->ConstructWidget<USizeBox>();
	Box->SetWidthOverride(RootJournalSize.X);
	Box->SetHeightOverride(RootJournalSize.Y);
	UOverlay* Content = WidgetTree->ConstructWidget<UOverlay>();
	Box->SetContent(Content);
	UOverlaySlot* ColumnSlot = Content->AddChildToOverlay(Column);
	ColumnSlot->SetHorizontalAlignment(HAlign_Fill);
	ColumnSlot->SetVerticalAlignment(VAlign_Fill);
	UCanvasPanelSlot* WindowSlot = Canvas->AddChildToCanvas(URootUIStyle::CreateWindow(*WidgetTree, *Box));
	WindowSlot->SetAnchors(FAnchors(0.5f, 0.5f));
	WindowSlot->SetAlignment(FVector2D(0.5, 0.5));
	WindowSlot->SetPosition(FVector2D::ZeroVector);
	WindowSlot->SetAutoSize(true);

	UHorizontalBox* TitleRow = WidgetTree->ConstructWidget<UHorizontalBox>();
	Column->AddChildToVerticalBox(TitleRow)->SetPadding(FMargin(0.0f, 0.0f, 0.0f, 16.0f));
	TitleText = URootUIStyle::CreateText(*WidgetTree, FText::GetEmpty(), 30);
	URootUIStyle::ApplyTitle(*TitleText);
	AddToRow(*TitleRow, *TitleText, 24.0f);
	DayText = URootUIStyle::CreateText(*WidgetTree, FText::GetEmpty(), 16);
	DayText->SetColorAndOpacity(FSlateColor(RootJournalNoteColor));
	AddToRow(*TitleRow, *DayText, 12.0f, true);
	AddToRow(*TitleRow, *URootButton::Create(*WidgetTree, LOCTEXT("Close", "닫기"), 18, [this]()
	{
		if (ARootPlayerController* PlayerController = Cast<ARootPlayerController>(GetOwningPlayer()))
		{
			PlayerController->CloseModal();
		}
	}), 0.0f);

	Page = WidgetTree->ConstructWidget<UScrollBox>();
	URootUIStyle::ApplyScrollBar(*Page, RootJournalScrollGap);
	Column->AddChildToVerticalBox(Page)->SetSize(FSlateChildSize(ESlateSizeRule::Fill));

	UHorizontalBox* GuideRow = WidgetTree->ConstructWidget<UHorizontalBox>();
	GuideText = URootUIStyle::CreateText(*WidgetTree, FText::GetEmpty(), 18);
	GuideText->SetAutoWrapText(true);
	AddToRow(*GuideRow, *GuideText, 20.0f, true);
	GuideButton = URootButton::Create(*WidgetTree, FText::GetEmpty(), 18, [this]() { ShowGuideStep(GuideStep + 1); });
	AddToRow(*GuideRow, *GuideButton, 0.0f);
	GuidePanel = URootUIStyle::CreatePanel(*WidgetTree, *GuideRow, RootGuideColor, RootGuideLine, 6.0f, FMargin(20.0f, 14.0f));
	GuidePanel->SetVisibility(ESlateVisibility::Collapsed);
	Column->AddChildToVerticalBox(GuidePanel)->SetPadding(FMargin(0.0f, 14.0f, 0.0f, 0.0f));

	// 창이 움직일 때 함께 움직이도록 창 안에 두고, 테두리 밖으로 밀어 올림
	UHorizontalBox* TabRow = WidgetTree->ConstructWidget<UHorizontalBox>();
	TabRow->SetRenderTranslation(RootTabOffset);
	UOverlaySlot* TabRowSlot = Content->AddChildToOverlay(TabRow);
	TabRowSlot->SetHorizontalAlignment(HAlign_Left);
	TabRowSlot->SetVerticalAlignment(VAlign_Top);
	for (int32 Index = 0; Index < static_cast<int32>(ETab::Count); ++Index)
	{
		const ETab Tab = static_cast<ETab>(Index);
		URootButton* Button = URootButton::Create(*WidgetTree, GetTabName(Tab), 17, [this, Tab]() { ShowTab(Tab); });
		if (UButtonSlot* LabelSlot = Cast<UButtonSlot>(Button->GetContent()->Slot))
		{
			LabelSlot->SetVerticalAlignment(VAlign_Top);
		}

		URootUIStyle::ClearButtonPadding(*Button);

		// 마우스를 올려 커질 때 아래쪽이 창에서 떨어지지 않게 함
		Button->SetRenderTransformPivot(FVector2D(0.5, 1.0));
		TabButtons.Add(Button);

		USizeBox* TabBox = WidgetTree->ConstructWidget<USizeBox>();
		TabBox->SetContent(Button);
		UHorizontalBoxSlot* TabSlot = TabRow->AddChildToHorizontalBox(TabBox);
		TabSlot->SetVerticalAlignment(VAlign_Top);
		TabBoxes.Add(TabBox);
	}
}

void URootJournalWidget::NativeConstruct()
{
	Super::NativeConstruct();

	const ARootGameState* RootGameState = GetRootGameState();
	if (!RootGameState)
	{
		return;
	}

	const URootWeatherData* Weather = RootGameState->GetCurrentWeather();
	DayText->SetText(FText::Format(LOCTEXT("Today", "Day {0}, 오늘의 날씨: {1}"),
		FText::AsNumber(RootGameState->GetCurrentDay()), Weather ? Weather->DisplayName : LOCTEXT("Clear", "맑음")));

	// 의뢰 탭은 의뢰를 처음 받은 뒤에 나타남
	TabBoxes[static_cast<int32>(ETab::Commission)]->SetVisibility(
		RootGameState->GetCommissions()->HasReceivedAny() ? ESlateVisibility::SelfHitTestInvisible : ESlateVisibility::Collapsed);
	ShowTab(ETab::Quest);

	if (RootGameState->GetCommissions()->NeedsGuide())
	{
		RootGameState->GetCommissions()->MarkGuideShown();
		ShowGuideStep(0);
	}
}

void URootJournalWidget::ShowTab(ETab NewTab)
{
	for (int32 Index = 0; Index < TabButtons.Num(); ++Index)
	{
		const bool bSelected = Index == static_cast<int32>(NewTab);
		URootUIStyle::ApplyTab(*TabButtons[Index], bSelected);
		TabBoxes[Index]->SetHeightOverride(bSelected ? RootSelectedTabHeight : RootTabHeight);
		if (UHorizontalBoxSlot* TabSlot = Cast<UHorizontalBoxSlot>(TabBoxes[Index]->Slot))
		{
			TabSlot->SetPadding(FMargin(0.0f, bSelected ? 0.0f : RootTabDrop, RootTabGap, 0.0f));
		}
		if (UButtonSlot* LabelSlot = Cast<UButtonSlot>(TabButtons[Index]->GetContent()->Slot))
		{
			LabelSlot->SetPadding(FMargin(RootTabSidePadding, bSelected ? RootSelectedTabTextTop : RootTabTextTop, RootTabSidePadding, 0.0f));
		}
	}
	TitleText->SetText(GetTabName(NewTab));

	Page->ClearChildren();
	Page->ScrollToStart();
	URootUIMotion::Play(*Page, ERootMotion::Fade);
	switch (NewTab)
	{
	case ETab::Commission:
		ShowCommissions();
		break;
	case ETab::Collection:
		ShowCollection();
		break;
	case ETab::Achievement:
		URootAchievements::Report(*this, RootDeed::ReadAchievements);
		ShowAchievements();
		break;
	default:
		ShowQuests();
		break;
	}
}

FText URootJournalWidget::GetTabName(ETab Tab)
{
	switch (Tab)
	{
	case ETab::Commission:
		return LOCTEXT("CommissionTab", "의뢰");
	case ETab::Collection:
		return LOCTEXT("CollectionTab", "도감");
	case ETab::Achievement:
		return LOCTEXT("AchievementTab", "도전과제");
	default:
		return LOCTEXT("QuestTab", "퀘스트");
	}
}

void URootJournalWidget::ShowQuests()
{
	const ARootGameState* RootGameState = GetRootGameState();
	if (!RootGameState)
	{
		return;
	}

	URootQuestComponent* Quests = RootGameState->GetQuests();
	Quests->MarkSeen();

	const URootWeatherData* Weather = RootGameState->GetCurrentWeather();
	if (Weather && !Weather->Description.IsEmpty())
	{
		AddText(Weather->Description, RootJournalNoteColor);
	}

	if (const URootQuestData* Quest = Quests->GetCurrentQuest())
	{
		AddQuest(*Quest, LOCTEXT("MainQuest", "메인"), RootMainQuestTagColor);
	}
	else
	{
		AddHeader(LOCTEXT("NoQuest", "진행 중인 퀘스트가 없습니다"));
	}

	const URootErrandComponent& Errands = *RootGameState->GetErrands();
	ShowErrands(Errands);
	ShowMemories(*RootGameState->GetMemories());

	TArray<const URootQuestData*> CompletedQuests;
	for (const URootQuestData* Quest : Quests->GetQuests())
	{
		if (Quest && Quests->IsCompleted(Quest))
		{
			CompletedQuests.Add(Quest);
		}
	}
	CompletedQuests.Append(Errands.GetCompletedErrands());
	if (!CompletedQuests.IsEmpty())
	{
		AddCompletedQuests(CompletedQuests);
	}
	ShowSecrets(*Quests);
}

void URootJournalWidget::AddQuest(const URootQuestData& Quest, const FText& Tag, const FLinearColor& TagColor, const FText& ReturnText)
{
	const URootQuestComponent& Quests = *GetRootGameState()->GetQuests();
	UVerticalBox* Card = WidgetTree->ConstructWidget<UVerticalBox>();

	UHorizontalBox* TitleRow = WidgetTree->ConstructWidget<UHorizontalBox>();
	UTextBlock* TagText = URootUIStyle::CreateText(*WidgetTree, Tag, 13);
	TagText->SetColorAndOpacity(FSlateColor(RootTagTextColor));
	AddToRow(*TitleRow, *URootUIStyle::CreatePanel(*WidgetTree, *TagText, TagColor, TagColor, 3.0f, FMargin(10.0f, 2.0f)), 12.0f);
	UTextBlock* Title = URootUIStyle::CreateText(*WidgetTree, Quest.Title, 22);
	Title->SetAutoWrapText(true);
	URootUIStyle::ApplyTitle(*Title);
	AddToRow(*TitleRow, *Title, 12.0f, true);
	if (Quest.RewardCoins > 0)
	{
		UTextBlock* Reward = URootUIStyle::CreateText(*WidgetTree,
			FText::Format(LOCTEXT("CommissionReward", "보상 {0} 코인"), FText::AsNumber(Quest.RewardCoins)), 14);
		Reward->SetColorAndOpacity(FSlateColor(RootJournalNoteColor));
		AddToRow(*TitleRow, *Reward, 0.0f);
	}
	Card->AddChildToVerticalBox(TitleRow);

	UTextBlock* Description = URootUIStyle::CreateText(*WidgetTree, FRootKeys::Describe(Quest.Description), 16);
	Description->SetAutoWrapText(true);
	Card->AddChildToVerticalBox(Description)->SetPadding(FMargin(0.0f, 6.0f, 0.0f, 4.0f));
	for (const FRootQuestObjective& Objective : Quest.Objectives)
	{
		Card->AddChildToVerticalBox(&CreateObjective(Objective.Text, Quests.GetProgress(Objective), Objective.Count))
			->SetPadding(FMargin(0.0f, 6.0f, 0.0f, 0.0f));
	}

	const bool bReady = !ReturnText.IsEmpty();
	if (bReady)
	{
		UTextBlock* Return = URootUIStyle::CreateText(*WidgetTree, ReturnText, 16);
		Return->SetAutoWrapText(true);
		Return->SetColorAndOpacity(FSlateColor(RootJournalReadyColor));
		Card->AddChildToVerticalBox(Return)->SetPadding(FMargin(0.0f, 10.0f, 0.0f, 0.0f));
	}

	const bool bMain = !Quest.IsA<URootErrandData>();
	AddToPage(*URootUIStyle::CreatePanel(*WidgetTree, *Card, bMain ? RootAchievementDoneColor : RootJournalRowColor,
		bReady ? RootJournalReadyColor : bMain ? RootAchievementDoneLine : RootJournalRowLine, 5.0f, FMargin(18.0f, 14.0f)), 12.0f);
}

void URootJournalWidget::AddCompletedQuests(const TArray<const URootQuestData*>& CompletedQuests)
{
	CompletedArrow = URootUIStyle::CreateImage(*WidgetTree, ArrowTexture, RootHeaderArrowSize);
	UTextBlock* Title = URootUIStyle::CreateText(*WidgetTree, LOCTEXT("CompletedHeader", "완료한 퀘스트"), 22);
	URootUIStyle::ApplyTitle(*Title);
	UHorizontalBox* Header = WidgetTree->ConstructWidget<UHorizontalBox>();
	AddToRow(*Header, *CompletedArrow, RootHeaderArrowGap);
	AddToRow(*Header, *Title, 0.0f, true);

	// 다른 제목과 같아 보이도록 버튼의 그림은 모두 뺌
	URootButton* Button = URootButton::CreateWithContent(*WidgetTree, *Header, FMargin(0.0f), [this]()
	{
		bCompletedOpen = !bCompletedOpen;
		UpdateCompletedQuests();
	});
	FButtonStyle Style = Button->GetStyle();
	Style.SetNormal(FSlateNoResource());
	Style.SetHovered(FSlateNoResource());
	Style.SetPressed(FSlateNoResource());
	Style.SetNormalPadding(FMargin(0.0f));
	Style.SetPressedPadding(FMargin(0.0f));
	Button->SetStyle(Style);
	AddToPage(*Button, 10.0f);

	TArray<UWidget*> Cells;
	for (const URootQuestData* Quest : CompletedQuests)
	{
		Cells.Add(&CreateRecord(Quest->Title, RootJournalNoteColor, true));
	}
	CompletedList = WidgetTree->ConstructWidget<UVerticalBox>();
	FillGrid(*WidgetTree, *CompletedList, Cells, RootJournalColumns);
	AddToPage(*CompletedList, 4.0f);
	UpdateCompletedQuests();
}

void URootJournalWidget::UpdateCompletedQuests()
{
	CompletedArrow->SetRenderTransformAngle(bCompletedOpen ? 0.0f : -90.0f);
	CompletedList->SetVisibility(bCompletedOpen ? ESlateVisibility::SelfHitTestInvisible : ESlateVisibility::Collapsed);
}

UWidget& URootJournalWidget::CreateObjective(const FText& Text, int32 Progress, int32 Goal) const
{
	const bool bDone = Progress >= Goal;
	const FSlateColor Color(bDone ? RootJournalReadyColor : URootUIStyle::GetTextColor());

	// 마치기 전에는 빈 네모, 마치면 체크
	UImage* Mark = URootUIStyle::CreateImage(*WidgetTree, bDone ? CheckTexture.Get() : nullptr, RootObjectiveMarkSize);
	UBorder* MarkBox = URootUIStyle::CreatePanel(*WidgetTree, *Mark, FLinearColor::Transparent,
		bDone ? FLinearColor::Transparent : RootObjectiveBoxLine, 3.0f, FMargin(0.0f));
	UTextBlock* Label = URootUIStyle::CreateText(*WidgetTree, Text, 16);
	Label->SetAutoWrapText(true);
	Label->SetColorAndOpacity(Color);
	UTextBlock* Count = URootUIStyle::CreateText(*WidgetTree,
		FText::Format(INVTEXT("{0}/{1}"), FText::AsNumber(Progress), FText::AsNumber(Goal)), 16);
	Count->SetColorAndOpacity(Color);

	UHorizontalBox* Row = WidgetTree->ConstructWidget<UHorizontalBox>();
	AddToRow(*Row, *MarkBox, 10.0f);
	AddToRow(*Row, *Label, 12.0f, true);
	AddToRow(*Row, *Count, 0.0f);
	return *URootUIStyle::CreatePanel(*WidgetTree, *Row, RootObjectiveColor, FLinearColor::Transparent, 4.0f, FMargin(12.0f, 6.0f));
}

UWidget& URootJournalWidget::CreateRecord(const FText& Text, const FLinearColor& Color, bool bChecked) const
{
	UTextBlock* Label = URootUIStyle::CreateText(*WidgetTree, Text, 16);
	Label->SetAutoWrapText(true);
	Label->SetColorAndOpacity(FSlateColor(Color));

	UHorizontalBox* Row = WidgetTree->ConstructWidget<UHorizontalBox>();
	if (bChecked)
	{
		AddToRow(*Row, *URootUIStyle::CreateImage(*WidgetTree, CheckTexture, RootObjectiveMarkSize), 10.0f);
	}
	AddToRow(*Row, *Label, 0.0f, true);
	return *URootUIStyle::CreatePanel(*WidgetTree, *Row, RootJournalRowColor, RootAchievementLine, 4.0f, FMargin(14.0f, 9.0f));
}

void URootJournalWidget::AddGrid(const TArray<UWidget*>& Cells, int32 Columns)
{
	if (!Cells.IsEmpty())
	{
		UVerticalBox* Grid = WidgetTree->ConstructWidget<UVerticalBox>();
		FillGrid(*WidgetTree, *Grid, Cells, Columns);
		AddToPage(*Grid, 4.0f);
	}
}

void URootJournalWidget::ShowSecrets(const URootQuestComponent& Quests)
{
	const TPair<FName, FText> Secrets[] =
	{
		{ RootSecret::StarMerchant, LOCTEXT("StarMerchant", "별 조각 상인: 별이 떨어지는 밤, 광장에 잠깐 들른다") },
		{ RootSecret::StarFlower, LOCTEXT("StarFlower", "별꽃: 운석 조각을 밭에 심으면 피어난다") },
		{ RootSecret::Aurora, LOCTEXT("Aurora", "오로라: 이 밤을 지난 작물은 하룻밤 더 자란다") },
		{ RootSecret::ClockworkCat, LOCTEXT("ClockworkCat", "태엽 고양이: 모두와 친해진 사람에게 온다") },
		{ RootSecret::KeeperShadow, LOCTEXT("KeeperShadow", "관리인의 그림자: 안개 낀 밤에 만난 첫 관리인") }
	};

	AddHeader(LOCTEXT("SecretHeader", "숨은 이야기"));
	TArray<UWidget*> Cells;
	for (const TPair<FName, FText>& Secret : Secrets)
	{
		const bool bFound = Quests.HasRecord(ERootQuestGoal::SeeSecret, Secret.Key);
		Cells.Add(&CreateRecord(bFound ? Secret.Value : LOCTEXT("UnknownSecret", "???"),
			bFound ? URootUIStyle::GetTextColor() : RootJournalNoteColor));
	}
	AddGrid(Cells, 1);
}

void URootJournalWidget::ShowMemories(const URootMemoryComponent& Memories)
{
	if (!Memories.IsAwake())
	{
		return;
	}

	const TArray<FRootStory>& Stories = Memories.GetTitan()->Stories;
	AddHeader(FText::Format(LOCTEXT("MemoryHeader", "거신의 기억 {0}/{1}"),
		FText::AsNumber(Memories.GetToldCount()), FText::AsNumber(Stories.Num())));
	if (const FText Task = Memories.GetTaskText(); !Task.IsEmpty())
	{
		AddText(Task, URootUIStyle::GetTextColor());
	}
	else if (Memories.GetToldCount() < Stories.Num())
	{
		AddText(LOCTEXT("MemoryResting", "거신이 되찾은 기억을 천천히 되새기고 있습니다. 내일이면 다음 조각이 떨어질 듯합니다."), RootJournalNoteColor);
	}
	TArray<UWidget*> Cells;
	for (int32 Index = 0; Index < Stories.Num(); ++Index)
	{
		const bool bTold = Index < Memories.GetToldCount();
		Cells.Add(&CreateRecord(bTold ? Stories[Index].Title : LOCTEXT("UnknownMemory", "???"),
			bTold ? URootUIStyle::GetTextColor() : RootJournalNoteColor));
	}
	AddGrid(Cells, RootJournalColumns);
}

void URootJournalWidget::ShowErrands(const URootErrandComponent& Errands)
{
	for (const URootErrandData* Errand : Errands.GetActiveErrands())
	{
		const FText GiverName = Errand->Giver ? Errand->Giver->DisplayName : LOCTEXT("PlazaQuest", "광장");
		AddQuest(*Errand, GiverName, RootErrandTagColor, Errand->Giver && Errands.IsReady(*Errand)
			? FText::Format(LOCTEXT("ReturnToGiver", "모두 마쳤습니다. {0}에게 돌아가 말을 걸어 보세요."), GiverName)
			: FText::GetEmpty());
	}

	TArray<FText> GiverNames;
	for (const URootResidentData* Giver : Errands.GetWaitingGivers())
	{
		GiverNames.Add(Giver->DisplayName);
	}
	if (!GiverNames.IsEmpty())
	{
		AddText(FText::Format(LOCTEXT("WaitingGivers", "광장에서 도움을 기다리는 주민: {0}"),
			FText::Join(INVTEXT(", "), GiverNames)), RootJournalNoteColor);
	}
}

void URootJournalWidget::ShowCommissions()
{
	const ARootGameState* RootGameState = GetRootGameState();
	if (!RootGameState)
	{
		return;
	}

	const TArray<FRootCommission>& Commissions = RootGameState->GetCommissions()->GetCommissions();
	if (Commissions.IsEmpty())
	{
		AddHeader(LOCTEXT("NoCommission", "지금은 받은 의뢰가 없습니다"));
		AddText(LOCTEXT("NoCommissionNote", "중앙 관제소가 이틀에 한 번쯤 새 의뢰를 보내옵니다."), RootJournalNoteColor);
		return;
	}

	AddHeader(FText::Format(LOCTEXT("CommissionHeader", "받은 의뢰 {0}건"), FText::AsNumber(Commissions.Num())));
	for (const FRootCommission& Commission : Commissions)
	{
		AddCommission(Commission);
	}
	AddText(LOCTEXT("SendNote", "물건을 모으면 집에 있는 통신기에서 보낼 수 있습니다."), RootJournalNoteColor);
}

void URootJournalWidget::AddCommission(const FRootCommission& Commission)
{
	const ARootPlayerState* User = GetOwningPlayerState<ARootPlayerState>();
	const int32 OwnedCount = User ? User->GetInventory()->GetItemCount(Commission.Item) : 0;
	const bool bReady = OwnedCount >= Commission.Count;

	UVerticalBox* Texts = WidgetTree->ConstructWidget<UVerticalBox>();
	Texts->AddChildToVerticalBox(URootUIStyle::CreateText(*WidgetTree, FText::Format(LOCTEXT("CommissionName", "{0} {1}개"),
		Commission.Item->DisplayName, FText::AsNumber(Commission.Count)), 20));
	UTextBlock* Reward = URootUIStyle::CreateText(*WidgetTree,
		FText::Format(LOCTEXT("CommissionReward", "보상 {0} 코인"), FText::AsNumber(Commission.RewardCoins)), 16);
	Reward->SetColorAndOpacity(FSlateColor(RootJournalNoteColor));
	Texts->AddChildToVerticalBox(Reward);

	UTextBlock* Progress = URootUIStyle::CreateText(*WidgetTree, bReady
		? LOCTEXT("CommissionReady", "보낼 수 있음")
		: FText::Format(INVTEXT("{0} / {1}"), FText::AsNumber(OwnedCount), FText::AsNumber(Commission.Count)), 18);
	if (bReady)
	{
		Progress->SetColorAndOpacity(FSlateColor(RootJournalReadyColor));
	}

	UHorizontalBox* Row = WidgetTree->ConstructWidget<UHorizontalBox>();
	AddToRow(*Row, *URootUIStyle::CreateImage(*WidgetTree, Commission.Item->Icon, RootCommissionIconSize), 18.0f);
	AddToRow(*Row, *Texts, 18.0f, true);
	AddToRow(*Row, *Progress, 0.0f);
	AddToPage(*URootUIStyle::CreatePanel(*WidgetTree, *Row, RootJournalRowColor, bReady ? RootJournalReadyColor : RootJournalRowLine,
		4.0f, FMargin(18.0f, 12.0f)), 12.0f);
}

void URootJournalWidget::ShowCollection()
{
	if (!CollectionWidget)
	{
		CollectionWidget = CreateWidget<URootCollectionWidget>(this);
		CollectionWidget->SetViewport(*Page);
	}
	AddToPage(*CollectionWidget, 0.0f);
}

void URootJournalWidget::ShowAchievements()
{
	const URootAchievements& Achievements = URootAchievements::Get(*this);
	const FRootAchievementProgress Total = Achievements.CountUnlocked();

	UHorizontalBox* Summary = WidgetTree->ConstructWidget<UHorizontalBox>();
	AddToRow(*Summary, *URootUIStyle::CreateText(*WidgetTree, FText::Format(LOCTEXT("AchievementSummary", "이룬 도전과제 {0} / {1}"),
		FText::AsNumber(Total.Count), FText::AsNumber(Total.Goal)), 18), 18.0f);
	UProgressBar* Bar = WidgetTree->ConstructWidget<UProgressBar>();
	URootUIStyle::ApplyProgressBar(*Bar);
	Bar->SetFillColorAndOpacity(RootAchievementBarColor);
	Bar->SetPercent(static_cast<float>(Total.Count) / Total.Goal);
	USizeBox* BarBox = WidgetTree->ConstructWidget<USizeBox>();
	BarBox->SetHeightOverride(RootAchievementBarHeight);
	BarBox->SetContent(Bar);
	AddToRow(*Summary, *BarBox, 0.0f, true);
	AddToPage(*Summary, 14.0f);

	UWrapBox* GroupRow = WidgetTree->ConstructWidget<UWrapBox>();
	GroupRow->SetInnerSlotPadding(FVector2D(RootJournalGap, RootJournalGap));
	GroupButtons.Reset();
	for (int32 GroupIndex = 0; GroupIndex < static_cast<int32>(ERootAchievementGroup::Count); ++GroupIndex)
	{
		const ERootAchievementGroup Group = static_cast<ERootAchievementGroup>(GroupIndex);
		const FRootAchievementProgress Progress = Achievements.CountUnlocked(Group);
		URootButton* Button = URootButton::Create(*WidgetTree, FText::Format(INVTEXT("{0} {1}/{2}"), URootAchievements::GetGroupName(Group),
			FText::AsNumber(Progress.Count), FText::AsNumber(Progress.Goal)), 15, [this, Group]() { ShowAchievementGroup(Group); });
		URootUIStyle::ClearButtonPadding(*Button);
		GroupRow->AddChildToWrapBox(Button);
		GroupButtons.Add(Button);
	}
	AddToPage(*GroupRow, 14.0f);

	AchievementList = WidgetTree->ConstructWidget<UVerticalBox>();
	AddToPage(*AchievementList, 0.0f);
	ShowAchievementGroup(AchievementGroup);
}

void URootJournalWidget::ShowAchievementGroup(ERootAchievementGroup Group)
{
	AchievementGroup = Group;
	for (int32 Index = 0; Index < GroupButtons.Num(); ++Index)
	{
		GroupButtons[Index]->SetSelected(Index == static_cast<int32>(Group));
	}

	AchievementList->ClearChildren();
	TArray<UWidget*> Cells;
	for (const FRootAchievement& Achievement : URootAchievements::GetAll())
	{
		if (Achievement.Group == Group)
		{
			Cells.Add(&CreateAchievement(Achievement));
		}
	}
	FillGrid(*WidgetTree, *AchievementList, Cells, RootJournalColumns);
}

UWidget& URootJournalWidget::CreateAchievement(const FRootAchievement& Achievement) const
{
	const URootAchievements& Achievements = URootAchievements::Get(*this);
	const bool bUnlocked = Achievements.IsUnlocked(Achievement.Id);

	// 이루기 전에는 이름, 설명, 그림, 진행도를 모두 가림
	const FText Concealed = INVTEXT("???");
	UTextBlock* Title = URootUIStyle::CreateText(*WidgetTree, bUnlocked ? Achievement.Title : Concealed, 18);
	Title->SetColorAndOpacity(FSlateColor(bUnlocked ? URootUIStyle::GetTitleColor() : RootJournalNoteColor));

	UTextBlock* Description = URootUIStyle::CreateText(*WidgetTree, bUnlocked ? Achievement.Description : Concealed, 15);
	Description->SetColorAndOpacity(FSlateColor(bUnlocked ? URootUIStyle::GetTextColor() : RootJournalNoteColor));
	UVerticalBox* Texts = WidgetTree->ConstructWidget<UVerticalBox>();
	Texts->AddChildToVerticalBox(Title);
	Texts->AddChildToVerticalBox(Description);

	UImage* Icon = URootUIStyle::CreateImage(*WidgetTree,
		bUnlocked ? Achievements.GetIcon(Achievement) : LockTexture.Get(), RootAchievementIconSize);
	if (!bUnlocked)
	{
		Icon->SetColorAndOpacity(RootAchievementLockedTint);
	}

	UHorizontalBox* Content = WidgetTree->ConstructWidget<UHorizontalBox>();
	AddToRow(*Content, *Icon, 14.0f);
	AddToRow(*Content, *Texts, 0.0f, true);
	UBorder* Panel = URootUIStyle::CreatePanel(*WidgetTree, *Content, bUnlocked ? RootAchievementDoneColor : RootJournalRowColor,
		bUnlocked ? RootAchievementDoneLine : RootAchievementLine, 4.0f, FMargin(10.0f, 0.0f, 14.0f, 0.0f));
	Panel->SetVerticalAlignment(VAlign_Center);

	USizeBox* Box = WidgetTree->ConstructWidget<USizeBox>();
	Box->SetHeightOverride(RootAchievementHeight);
	Box->SetContent(Panel);
	return *Box;
}

void URootJournalWidget::ShowGuideStep(int32 Step)
{
	const FText Steps[] = {
		LOCTEXT("GuideTab", "이제부터 의뢰도 퀘스트 창에서 볼 수 있습니다. 창 위에 [의뢰] 탭이 새로 생겼습니다."),
		LOCTEXT("GuideList", "중앙 관제소가 부탁한 물건과 개수, 보상이 여기에 나옵니다. 오른쪽 숫자는 지금 가방에 있는 개수입니다."),
		LOCTEXT("GuideSend", "물건을 다 모으면 \"보낼 수 있음\"으로 바뀝니다. 그때 집에 있는 통신기의 [받은 의뢰]에서 보내면 보상을 받습니다.")
	};

	// 첫 단계에서는 새로 생긴 탭을 노란색으로 밝힘
	TabButtons[static_cast<int32>(ETab::Commission)]->SetBackgroundColor(Step == 0 ? RootGuideLine : FLinearColor::White);

	if (Step >= UE_ARRAY_COUNT(Steps))
	{
		URootUIMotion::Show(*GuidePanel, false);
		return;
	}

	GuideStep = Step;
	GuideText->SetText(Steps[Step]);
	GuideButton->SetText(Step + 1 < UE_ARRAY_COUNT(Steps) ? LOCTEXT("GuideNext", "다음") : LOCTEXT("GuideDone", "알겠습니다"));
	URootUIMotion::Show(*GuidePanel, true, ESlateVisibility::SelfHitTestInvisible);

	// 두 번째 단계부터는 의뢰 목록을 보며 설명
	if (Step == 1)
	{
		ShowTab(ETab::Commission);
	}
}

void URootJournalWidget::AddHeader(const FText& Text)
{
	UTextBlock* Header = URootUIStyle::CreateText(*WidgetTree, Text, 22);
	Header->SetAutoWrapText(true);
	URootUIStyle::ApplyTitle(*Header);
	AddToPage(*Header, 10.0f);
}

void URootJournalWidget::AddText(const FText& Text, const FLinearColor& Color)
{
	UTextBlock* TextBlock = URootUIStyle::CreateText(*WidgetTree, Text, 17);
	TextBlock->SetAutoWrapText(true);
	TextBlock->SetColorAndOpacity(FSlateColor(Color));
	AddToPage(*TextBlock, 12.0f);
}

void URootJournalWidget::AddToPage(UWidget& Widget, float BottomPadding)
{
	if (UScrollBoxSlot* PageSlot = Cast<UScrollBoxSlot>(Page->AddChild(&Widget)))
	{
		PageSlot->SetPadding(FMargin(0.0f, 0.0f, 0.0f, BottomPadding));
	}
}

ARootGameState* URootJournalWidget::GetRootGameState() const
{
	return GetWorld()->GetGameState<ARootGameState>();
}

#undef LOCTEXT_NAMESPACE
