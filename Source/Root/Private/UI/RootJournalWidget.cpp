#include "UI/RootJournalWidget.h"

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
#include "Core/RootPlayerState.h"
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
#include "UI/RootUIStyle.h"
#include "Weather/RootWeatherData.h"

#define LOCTEXT_NAMESPACE "RootJournalWidget"

namespace
{
	const FVector2D RootJournalSize(820.0, 700.0);
	constexpr float RootCommissionIconSize = 68.0f;
	const FLinearColor RootJournalNoteColor = FLinearColor::FromSRGBColor(FColor(190, 172, 140));
	const FLinearColor RootJournalReadyColor = FLinearColor::FromSRGBColor(FColor(150, 214, 120));
	const FLinearColor RootJournalRowColor = FLinearColor::FromSRGBColor(FColor(30, 22, 14, 170));
	const FLinearColor RootJournalRowLine = FLinearColor::FromSRGBColor(FColor(120, 86, 44));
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
	Box->SetContent(Column);
	UCanvasPanelSlot* WindowSlot = Canvas->AddChildToCanvas(URootUIStyle::CreateWindow(*WidgetTree, *Box));
	WindowSlot->SetAnchors(FAnchors(0.5f, 0.5f));
	WindowSlot->SetAlignment(FVector2D(0.5, 0.5));
	WindowSlot->SetPosition(FVector2D::ZeroVector);
	WindowSlot->SetAutoSize(true);

	UHorizontalBox* TitleRow = WidgetTree->ConstructWidget<UHorizontalBox>();
	Column->AddChildToVerticalBox(TitleRow);
	UTextBlock* Title = URootUIStyle::CreateText(*WidgetTree, LOCTEXT("Title", "일지"), 30);
	URootUIStyle::ApplyTitle(*Title);
	AddToRow(*TitleRow, *Title, 24.0f);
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

	UHorizontalBox* TabRow = WidgetTree->ConstructWidget<UHorizontalBox>();
	Column->AddChildToVerticalBox(TabRow)->SetPadding(FMargin(0.0f, 14.0f));
	const FText TabNames[] = { LOCTEXT("QuestTab", "퀘스트"), LOCTEXT("CommissionTab", "의뢰") };
	static_assert(UE_ARRAY_COUNT(TabNames) == static_cast<int32>(ETab::Count));
	for (int32 Index = 0; Index < static_cast<int32>(ETab::Count); ++Index)
	{
		URootButton* Button = URootButton::Create(*WidgetTree, TabNames[Index], 20, [this, Index]()
		{
			ShowTab(static_cast<ETab>(Index));
		});
		AddToRow(*TabRow, *Button, 10.0f);
		TabButtons.Add(Button);
	}

	Page = WidgetTree->ConstructWidget<UScrollBox>();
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

	// 의뢰를 받기 전에는 탭이 하나뿐이므로 탭 줄을 모두 숨김
	for (URootButton* Button : TabButtons)
	{
		Button->SetVisibility(RootGameState->GetCommissions()->HasReceivedAny() ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
	}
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
		TabButtons[Index]->SetSelected(Index == static_cast<int32>(NewTab));
	}

	Page->ClearChildren();
	Page->ScrollToStart();
	if (NewTab == ETab::Quest)
	{
		ShowQuests();
	}
	else
	{
		ShowCommissions();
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
		AddHeader(FText::Format(LOCTEXT("CurrentHeader", "진행 중: {0}"), Quest->Title));
		AddText(Quest->Description, URootUIStyle::GetTextColor());
		AddText(Quests->DescribeObjectives(*Quest), URootUIStyle::GetTextColor());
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
		AddHeader(LOCTEXT("CompletedHeader", "완료한 퀘스트"));
	}
	for (const URootQuestData* Quest : CompletedQuests)
	{
		AddText(Quest->Title, RootJournalNoteColor);
	}
	ShowSecrets(*Quests);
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
	for (const TPair<FName, FText>& Secret : Secrets)
	{
		const bool bFound = Quests.HasRecord(ERootQuestGoal::SeeSecret, Secret.Key);
		AddText(bFound ? Secret.Value : LOCTEXT("UnknownSecret", "???"),
			bFound ? URootUIStyle::GetTextColor() : RootJournalNoteColor);
	}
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
	for (int32 Index = 0; Index < Stories.Num(); ++Index)
	{
		const bool bTold = Index < Memories.GetToldCount();
		AddText(bTold ? Stories[Index].Title : LOCTEXT("UnknownMemory", "???"),
			bTold ? URootUIStyle::GetTextColor() : RootJournalNoteColor);
	}
}

void URootJournalWidget::ShowErrands(const URootErrandComponent& Errands)
{
	for (const URootErrandData* Errand : Errands.GetActiveErrands())
	{
		AddHeader(FText::Format(LOCTEXT("ErrandHeader", "광장 퀘스트: {0}"), Errand->Title));
		AddText(Errand->Description, URootUIStyle::GetTextColor());
		AddText(Errands.Describe(*Errand), URootUIStyle::GetTextColor());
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

void URootJournalWidget::ShowGuideStep(int32 Step)
{
	const FText Steps[] = {
		LOCTEXT("GuideTab", "이제부터 의뢰도 퀘스트 창에서 볼 수 있습니다. 위쪽에 [의뢰] 탭이 새로 생겼습니다."),
		LOCTEXT("GuideList", "중앙 관제소가 부탁한 물건과 개수, 보상이 여기에 나옵니다. 오른쪽 숫자는 지금 가방에 있는 개수입니다."),
		LOCTEXT("GuideSend", "물건을 다 모으면 \"보낼 수 있음\"으로 바뀝니다. 그때 집에 있는 통신기의 [받은 의뢰]에서 보내면 보상을 받습니다.")
	};

	// 첫 단계에서는 새로 생긴 탭을 노란색으로 밝힘
	TabButtons[static_cast<int32>(ETab::Commission)]->SetBackgroundColor(Step == 0 ? RootGuideLine : FLinearColor::White);

	if (Step >= UE_ARRAY_COUNT(Steps))
	{
		GuidePanel->SetVisibility(ESlateVisibility::Collapsed);
		return;
	}

	GuideStep = Step;
	GuideText->SetText(Steps[Step]);
	GuideButton->SetText(Step + 1 < UE_ARRAY_COUNT(Steps) ? LOCTEXT("GuideNext", "다음") : LOCTEXT("GuideDone", "알겠습니다"));
	GuidePanel->SetVisibility(ESlateVisibility::SelfHitTestInvisible);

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
		PageSlot->SetPadding(FMargin(0.0f, 0.0f, 12.0f, BottomPadding));
	}
}

ARootGameState* URootJournalWidget::GetRootGameState() const
{
	return GetWorld()->GetGameState<ARootGameState>();
}

#undef LOCTEXT_NAMESPACE
