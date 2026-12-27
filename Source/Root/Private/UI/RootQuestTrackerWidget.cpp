#include "UI/RootQuestTrackerWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/Image.h"
#include "Components/Overlay.h"
#include "Components/OverlaySlot.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Core/RootGameState.h"
#include "Core/RootKeys.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "Memory/RootMemoryComponent.h"
#include "Quest/RootGuideComponent.h"
#include "Quest/RootQuestComponent.h"
#include "UI/RootUIMotion.h"
#include "UI/RootUIStyle.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	constexpr float RootTrackerWidth = 264.0f;
	const FMargin RootTrackerPadding(18.0f, 10.0f, 18.0f, 14.0f);
	constexpr float RootTaskMarkSize = 18.0f;
	constexpr float RootTaskGap = 4.0f;

	const FLinearColor RootTaskBoxLine = FLinearColor::FromSRGBColor(FColor(185, 141, 76));
	const FLinearColor RootTaskDoneColor = FLinearColor::FromSRGBColor(FColor(150, 214, 120));

	constexpr float RootShortcutIconSize = 48.0f;

	// 새 퀘스트의 느낌표는 평소 그림보다 아주 살짝 큼
	constexpr float RootNewQuestIconSize = 54.0f;
	constexpr float RootShortcutGap = 14.0f;

	// 키 이름이 그림을 덜 가리도록 오른쪽 아래로 비켜 놓는 거리
	const FVector2D RootKeyCapOffset(6.0, 4.0);
	const FLinearColor RootKeyCapColor = FLinearColor::FromSRGBColor(FColor(27, 21, 16));
	const FLinearColor RootKeyCapLine = FLinearColor::FromSRGBColor(FColor(200, 150, 74));

	// 느낌표가 두 번 뛰고 쉬는 주기
	constexpr float RootQuestHopInterval = 2.4f;
	constexpr float RootQuestHopTime = 0.32f;
	constexpr float RootQuestHopHeight = 10.0f;
}

URootQuestTrackerWidget::URootQuestTrackerWidget(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	static ConstructorHelpers::FObjectFinder<UTexture2D> QuestFinder(TEXT("/Game/Root/Art/Icons/T_Icon_Quest"));
	static ConstructorHelpers::FObjectFinder<UTexture2D> NewQuestFinder(TEXT("/Game/Root/Art/Icons/T_Icon_QuestNew"));
	static ConstructorHelpers::FObjectFinder<UTexture2D> BondFinder(TEXT("/Game/Root/Art/Icons/T_Icon_Heart"));
	static ConstructorHelpers::FObjectFinder<UTexture2D> CheckFinder(TEXT("/Game/Root/Art/UI/T_UI_Check"));
	static ConstructorHelpers::FObjectFinder<UTexture2D> LineFinder(TEXT("/Game/Root/Art/UI/T_UI_HudLine"));
	QuestTexture = QuestFinder.Object;
	NewQuestTexture = NewQuestFinder.Object;
	BondTexture = BondFinder.Object;
	CheckTexture = CheckFinder.Object;
	LineTexture = LineFinder.Object;
}

void URootQuestTrackerWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	SetVisibility(ESlateVisibility::HitTestInvisible);
	UVerticalBox* Stack = WidgetTree->ConstructWidget<UVerticalBox>();
	WidgetTree->RootWidget = Stack;

	TitleText = URootUIStyle::CreateText(*WidgetTree, FText::GetEmpty(), 20);
	URootUIStyle::ApplyTitle(*TitleText);
	TitleText->SetAutoWrapText(true);
	UImage* Line = URootUIStyle::CreateImage(*WidgetTree, LineTexture, 2.0f);
	URootUIStyle::SetImageSize(*Line, FVector2D(RootTrackerWidth, 2.0));
	TaskRows = WidgetTree->ConstructWidget<UVerticalBox>();

	UVerticalBox* Content = WidgetTree->ConstructWidget<UVerticalBox>();
	Content->AddChildToVerticalBox(TitleText);
	Content->AddChildToVerticalBox(Line)->SetPadding(FMargin(0.0f, 3.0f, 0.0f, 3.0f));
	Content->AddChildToVerticalBox(TaskRows);
	USizeBox* ContentBox = WidgetTree->ConstructWidget<USizeBox>();
	ContentBox->SetWidthOverride(RootTrackerWidth);
	ContentBox->SetContent(Content);
	UBorder* PlateBorder = WidgetTree->ConstructWidget<UBorder>();
	URootUIStyle::ApplyPlate(*PlateBorder);
	PlateBorder->SetPadding(RootTrackerPadding);
	PlateBorder->SetContent(ContentBox);
	PlateBorder->SetVisibility(ESlateVisibility::Collapsed);
	Plate = PlateBorder;
	Stack->AddChildToVerticalBox(Plate)->SetHorizontalAlignment(HAlign_Right);

	// 할 일이 몇 줄이든 가리지 않도록 판의 바로 아래에 쌓음
	UHorizontalBox* Shortcuts = WidgetTree->ConstructWidget<UHorizontalBox>();
	Shortcuts->AddChildToHorizontalBox(&CreateShortcut(QuestTexture, QuestMark, QuestKeyText))
		->SetPadding(FMargin(0.0f, 0.0f, RootShortcutGap, 0.0f));
	Shortcuts->AddChildToHorizontalBox(&CreateShortcut(BondTexture, BondMark, BondKeyText));
	UVerticalBoxSlot* ShortcutSlot = Stack->AddChildToVerticalBox(Shortcuts);
	ShortcutSlot->SetHorizontalAlignment(HAlign_Right);
	ShortcutSlot->SetPadding(FMargin(0.0f, 10.0f, 8.0f, 0.0f));

	UpdateKeys();
}

void URootQuestTrackerWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	const ARootGameState* RootGameState = GetRootGameState();
	if (!RootGameState)
	{
		return;
	}

	// 확인하지 않은 새 퀘스트가 있으면 느낌표가 가끔 뜀
	QuestHopTime = RootGameState->GetQuests()->HasNewQuest() ? FMath::Fmod(QuestHopTime + InDeltaTime, RootQuestHopInterval) : 0.0f;
	const float Hops = QuestHopTime / RootQuestHopTime;
	const float Height = Hops < 2.0f ? FMath::Abs(FMath::Sin(Hops * UE_PI)) * (1.0f - Hops * 0.5f) : 0.0f;
	QuestMark->SetRenderTranslation(FVector2D(0.0, -RootQuestHopHeight * Height));
}

void URootQuestTrackerWidget::Refresh()
{
	const ARootGameState* RootGameState = GetRootGameState();
	if (!RootGameState)
	{
		return;
	}

	UpdateQuestMark();

	FText Title;
	TArray<FTask> Tasks;
	FindTasks(*RootGameState, Title, Tasks);
	if (!Tasks.IsEmpty())
	{
		ShowTasks(Title, Tasks);
	}
	URootUIMotion::Show(*Plate, !Tasks.IsEmpty());
}

void URootQuestTrackerWidget::UpdateKeys()
{
	QuestKeyText->SetText(FRootKeys::GetKeyName(ERootKey::Journal));
	BondKeyText->SetText(FRootKeys::GetKeyName(ERootKey::Bonds));
}

const ARootGameState* URootQuestTrackerWidget::GetRootGameState() const
{
	const UWorld* World = GetWorld();
	return World ? World->GetGameState<ARootGameState>() : nullptr;
}

void URootQuestTrackerWidget::FindTasks(const ARootGameState& RootGameState, FText& OutTitle, TArray<FTask>& OutTasks) const
{
	// 첫날의 퀘스트는 첫걸음 안내와 같은 일이라 한 곳에만 보여 줌
	const URootGuideComponent& Guide = *RootGameState.GetGuide();
	if (Guide.IsInChapter(ERootGuideChapter::Farm))
	{
		return;
	}

	const URootQuestComponent& Quests = *RootGameState.GetQuests();
	if (const URootQuestData* Quest = Quests.GetCurrentQuest())
	{
		OutTitle = Quest->Title;
		for (const FRootQuestObjective& Objective : Quest->Objectives)
		{
			OutTasks.Add({ Objective.Text, Quests.GetProgress(Objective), Objective.Count });
		}
		return;
	}

	// 퀘스트를 모두 마친 뒤에는 거신의 기억을 되찾는 일을 보여 줌. 첫 줄이 제목
	FString Title;
	FString Task;
	if (Guide.IsFinished() && RootGameState.GetMemories()->GetTaskText().ToString().Split(TEXT("\n"), &Title, &Task))
	{
		OutTitle = FText::FromString(Title);
		OutTasks.Add({ FText::FromString(Task) });
	}
}

void URootQuestTrackerWidget::ShowTasks(const FText& Title, const TArray<FTask>& Tasks)
{
	const bool bSameQuest = TitleText->GetText().EqualTo(Title) && ShownTasks.Num() == Tasks.Num();
	TitleText->SetText(Title);
	TaskRows->ClearChildren();
	for (int32 Index = 0; Index < Tasks.Num(); ++Index)
	{
		UWidget& Row = CreateTaskRow(Tasks[Index]);
		TaskRows->AddChildToVerticalBox(&Row)->SetPadding(FMargin(0.0f, RootTaskGap, 0.0f, 0.0f));
		if (bSameQuest && Tasks[Index].IsDone() && !ShownTasks[Index].IsDone())
		{
			URootUIMotion::Play(Row, ERootMotion::Pop);
		}
	}
	ShownTasks = Tasks;
}

UWidget& URootQuestTrackerWidget::CreateTaskRow(const FTask& Task) const
{
	const bool bDone = Task.IsDone();
	const FLinearColor Color = bDone ? RootTaskDoneColor : URootUIStyle::GetTextColor();

	// 마치기 전에는 빈 네모, 마치면 체크
	UImage* Mark = URootUIStyle::CreateImage(*WidgetTree, bDone ? CheckTexture.Get() : nullptr, RootTaskMarkSize);
	UBorder* MarkBox = URootUIStyle::CreatePanel(*WidgetTree, *Mark, FLinearColor::Transparent,
		bDone ? FLinearColor::Transparent : RootTaskBoxLine, 3.0f, FMargin(0.0f));
	UTextBlock* Label = URootUIStyle::CreateText(*WidgetTree, Task.Text, 15);
	Label->SetAutoWrapText(true);
	Label->SetColorAndOpacity(FSlateColor(Color));

	UHorizontalBox* Row = WidgetTree->ConstructWidget<UHorizontalBox>();
	UHorizontalBoxSlot* MarkSlot = Row->AddChildToHorizontalBox(MarkBox);
	MarkSlot->SetVerticalAlignment(VAlign_Center);
	MarkSlot->SetPadding(FMargin(0.0f, 0.0f, 9.0f, 0.0f));
	UHorizontalBoxSlot* LabelSlot = Row->AddChildToHorizontalBox(Label);
	LabelSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
	LabelSlot->SetVerticalAlignment(VAlign_Center);
	if (Task.Goal > 0)
	{
		UTextBlock* Count = URootUIStyle::CreateText(*WidgetTree,
			FText::Format(INVTEXT("{0}/{1}"), FText::AsNumber(Task.Progress), FText::AsNumber(Task.Goal)), 15);
		Count->SetColorAndOpacity(FSlateColor(Color));
		UHorizontalBoxSlot* CountSlot = Row->AddChildToHorizontalBox(Count);
		CountSlot->SetVerticalAlignment(VAlign_Center);
		CountSlot->SetPadding(FMargin(8.0f, 0.0f, 0.0f, 0.0f));
	}
	return *Row;
}

UWidget& URootQuestTrackerWidget::CreateShortcut(UTexture2D* Texture, TObjectPtr<UImage>& OutIcon,
	TObjectPtr<UTextBlock>& OutKeyText) const
{
	UOverlay* Shortcut = WidgetTree->ConstructWidget<UOverlay>();
	OutIcon = URootUIStyle::CreateImage(*WidgetTree, Texture, RootShortcutIconSize);
	UOverlaySlot* IconSlot = Shortcut->AddChildToOverlay(OutIcon);
	IconSlot->SetHorizontalAlignment(HAlign_Center);
	IconSlot->SetVerticalAlignment(VAlign_Center);

	OutKeyText = URootUIStyle::CreateText(*WidgetTree, FText::GetEmpty(), 11);
	UBorder* KeyCap = URootUIStyle::CreatePanel(*WidgetTree, *OutKeyText, RootKeyCapColor, RootKeyCapLine, 4.0f, FMargin(6.0f, 1.0f));
	KeyCap->SetRenderTranslation(RootKeyCapOffset);
	UOverlaySlot* KeySlot = Shortcut->AddChildToOverlay(KeyCap);
	KeySlot->SetHorizontalAlignment(HAlign_Right);
	KeySlot->SetVerticalAlignment(VAlign_Bottom);
	return *Shortcut;
}

void URootQuestTrackerWidget::UpdateQuestMark()
{
	const bool bNew = GetRootGameState()->GetQuests()->HasNewQuest();
	if (UTexture2D* Texture = bNew ? NewQuestTexture : QuestTexture)
	{
		QuestMark->SetBrushFromTexture(Texture);
		URootUIStyle::SetImageSize(*QuestMark, FVector2D(bNew ? RootNewQuestIconSize : RootShortcutIconSize));
	}
}
