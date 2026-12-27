#include "UI/RootProjectorWidget.h"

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
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "InputCoreTypes.h"
#include "Memory/RootMemoryComponent.h"
#include "Memory/RootTitanData.h"
#include "Player/RootPlayerController.h"
#include "Resident/RootAffinityComponent.h"
#include "UI/RootButton.h"
#include "UI/RootUIMotion.h"
#include "UI/RootUIStyle.h"

#define LOCTEXT_NAMESPACE "RootProjectorWidget"

namespace
{
	const FVector2D RootProjectorSize(1320.0, 780.0);
	const FVector2D RootProjectorFaceSize(336.0, 378.0);
	constexpr float RootProjectorListWidth = 360.0f;
	const FLinearColor RootScreenColor = FLinearColor::FromSRGBColor(FColor(56, 42, 26, 235));
	const FLinearColor RootProjectorLine = FLinearColor::FromSRGBColor(FColor(214, 170, 96));
	const FLinearColor RootProjectorFaintColor = FLinearColor::FromSRGBColor(FColor(190, 172, 140));

	// 오래된 필름처럼 얼굴에 누런 빛을 입힘
	const FLinearColor RootFilmTint(1.0f, 0.86f, 0.64f);
}

const URootAffinityComponent* URootProjectorWidget::GetAffinity() const
{
	const ARootGameState* RootGameState = GetWorld()->GetGameState<ARootGameState>();
	return RootGameState ? RootGameState->GetAffinity() : nullptr;
}

void URootProjectorWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	SetIsFocusable(true);

	UCanvasPanel* Canvas = WidgetTree->ConstructWidget<UCanvasPanel>();
	WidgetTree->RootWidget = Canvas;

	UVerticalBox* Column = WidgetTree->ConstructWidget<UVerticalBox>();
	Column->AddChildToVerticalBox(CreateTitleRow())->SetPadding(FMargin(0.0f, 0.0f, 0.0f, 16.0f));
	UHorizontalBox* Body = WidgetTree->ConstructWidget<UHorizontalBox>();
	Column->AddChildToVerticalBox(Body)->SetSize(FSlateChildSize(ESlateSizeRule::Fill));

	FilmList = WidgetTree->ConstructWidget<UScrollBox>();
	USizeBox* ListBox = WidgetTree->ConstructWidget<USizeBox>();
	ListBox->SetWidthOverride(RootProjectorListWidth);
	ListBox->AddChild(FilmList);
	Body->AddChildToHorizontalBox(ListBox)->SetPadding(FMargin(0.0f, 0.0f, 24.0f, 0.0f));
	Body->AddChildToHorizontalBox(CreateScreen())->SetSize(FSlateChildSize(ESlateSizeRule::Fill));

	UCanvasPanelSlot* WindowSlot = Canvas->AddChildToCanvas(URootUIStyle::CreateWindow(*WidgetTree, *Column));
	WindowSlot->SetAnchors(FAnchors(0.5f));
	WindowSlot->SetAlignment(FVector2D(0.5, 0.5));
	WindowSlot->SetSize(RootProjectorSize);
}

UWidget* URootProjectorWidget::CreateTitleRow()
{
	UHorizontalBox* Row = WidgetTree->ConstructWidget<UHorizontalBox>();
	UTextBlock* Title = URootUIStyle::CreateText(*WidgetTree, LOCTEXT("Title", "기억 영사기"), 28);
	URootUIStyle::ApplyTitle(*Title);
	Row->AddChildToHorizontalBox(Title)->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
	Row->AddChildToHorizontalBox(URootButton::Create(*WidgetTree, LOCTEXT("Close", "닫기"), 18, [this]()
	{
		if (ARootPlayerController* PlayerController = Cast<ARootPlayerController>(GetOwningPlayer()))
		{
			PlayerController->CloseModal();
		}
	}));
	return Row;
}

UWidget* URootProjectorWidget::CreateScreen()
{
	UVerticalBox* Column = WidgetTree->ConstructWidget<UVerticalBox>();
	StoryText = URootUIStyle::CreateText(*WidgetTree, FText::GetEmpty(), 18);
	StoryText->SetColorAndOpacity(FSlateColor(RootProjectorFaintColor));
	Column->AddChildToVerticalBox(StoryText)->SetHorizontalAlignment(HAlign_Center);

	FaceImage = WidgetTree->ConstructWidget<UImage>();
	FaceImage->SetColorAndOpacity(RootFilmTint);
	Column->AddChildToVerticalBox(FaceImage)->SetHorizontalAlignment(HAlign_Center);

	NameText = URootUIStyle::CreateText(*WidgetTree, FText::GetEmpty(), 22);
	URootUIStyle::ApplyTitle(*NameText);
	Column->AddChildToVerticalBox(NameText)->SetPadding(FMargin(0.0f, 8.0f));
	LineText = URootUIStyle::CreateText(*WidgetTree, FText::GetEmpty(), 21);
	LineText->SetAutoWrapText(true);
	Column->AddChildToVerticalBox(LineText)->SetSize(FSlateChildSize(ESlateSizeRule::Fill));

	UHorizontalBox* Buttons = WidgetTree->ConstructWidget<UHorizontalBox>();
	Buttons->AddChildToHorizontalBox(URootButton::Create(*WidgetTree, LOCTEXT("Previous", "이전"), 18, [this]() { Move(-1); }));
	CountText = URootUIStyle::CreateText(*WidgetTree, FText::GetEmpty(), 17);
	UHorizontalBoxSlot* CountSlot = Buttons->AddChildToHorizontalBox(CountText);
	CountSlot->SetPadding(FMargin(20.0f, 0.0f));
	CountSlot->SetVerticalAlignment(VAlign_Center);
	Buttons->AddChildToHorizontalBox(URootButton::Create(*WidgetTree, LOCTEXT("Next", "다음"), 18, [this]() { Move(1); }));
	ButtonRow = Buttons;
	Column->AddChildToVerticalBox(Buttons)->SetHorizontalAlignment(HAlign_Center);
	return URootUIStyle::CreatePanel(*WidgetTree, *Column, RootScreenColor, RootProjectorLine, 14.0f, FMargin(32.0f, 20.0f));
}

void URootProjectorWidget::NativeConstruct()
{
	Super::NativeConstruct();
	ShowFilms();
	ShowLine();
}

void URootProjectorWidget::ShowFilms()
{
	FilmList->ClearChildren();
	const URootAffinityComponent* Affinity = GetAffinity();
	if (!Affinity)
	{
		return;
	}

	for (URootResidentData* Resident : Affinity->GetResidents())
	{
		AddFilms(Resident, Affinity->FindBond(Resident));
	}
	const URootMemoryComponent* Memories = GetWorld()->GetGameState<ARootGameState>()->GetMemories();
	AddFilms(Memories->GetTitan(), &Memories->GetBond());
}

void URootProjectorWidget::AddFilms(URootResidentData* Resident, const FRootBond* Bond)
{
	const int32 FilmCount = Resident && Bond ? FMath::Min(Bond->SeenStories, Resident->Stories.Num()) : 0;
	if (FilmCount == 0)
	{
		return;
	}

	UTextBlock* Name = URootUIStyle::CreateText(*WidgetTree, Resident->DisplayName, 20);
	URootUIStyle::ApplyTitle(*Name);
	CastChecked<UScrollBoxSlot>(FilmList->AddChild(Name))->SetPadding(FMargin(0.0f, 10.0f, 0.0f, 6.0f));
	for (int32 Index = 0; Index < FilmCount; ++Index)
	{
		URootButton* Film = URootButton::Create(*WidgetTree, FText::Format(LOCTEXT("Film", "{0}. {1}"),
			FText::AsNumber(Index + 1), Resident->Stories[Index].Title), 17, [this, Watched = *Bond, Index]() { Play(Watched, Index); });
		CastChecked<UScrollBoxSlot>(FilmList->AddChild(Film))->SetPadding(FMargin(0.0f, 0.0f, 10.0f, 6.0f));
	}
}

TArray<FRootTalkLine> URootProjectorWidget::MakeFilm(const FRootBond& Bond, int32 StoryIndex)
{
	// 앞의 이야기에서 고른 대답을 건너뛴 자리부터 이 이야기의 대답
	const TArray<FRootStory>& Stories = Bond.Resident->Stories;
	int32 ChoiceIndex = 0;
	for (int32 Index = 0; Index < StoryIndex; ++Index)
	{
		ChoiceIndex += Stories[Index].Lines.FilterByPredicate(
			[](const FRootTalkLine& Line) { return !Line.Choices.IsEmpty(); }).Num();
	}

	TArray<FRootTalkLine> Film;
	for (const FRootTalkLine& Line : Stories[StoryIndex].Lines)
	{
		FRootTalkLine& Shown = Film.Add_GetRef(Line);
		Shown.Choices.Reset();
		if (Line.Choices.IsEmpty())
		{
			continue;
		}

		const int32 Picked = Bond.Choices.IsValidIndex(ChoiceIndex) ? Bond.Choices[ChoiceIndex] : INDEX_NONE;
		++ChoiceIndex;
		if (!Line.Choices.IsValidIndex(Picked))
		{
			continue;
		}

		const FRootTalkChoice& Choice = Line.Choices[Picked];
		FRootTalkLine& Answer = Film.AddDefaulted_GetRef();
		Answer.bNarration = true;
		Answer.Text = FText::Format(LOCTEXT("Answer", "나의 대답: {0}"), Choice.Text);
		if (!Choice.Reply.IsEmpty())
		{
			FRootTalkLine& Reply = Film.AddDefaulted_GetRef();
			Reply.Text = Choice.Reply;
			Reply.Face = Choice.ReplyFace;
		}
	}
	return Film;
}

void URootProjectorWidget::Play(const FRootBond& Bond, int32 StoryIndex)
{
	Star = Bond.Resident;
	Lines = MakeFilm(Bond, StoryIndex);
	LineIndex = 0;
	StoryText->SetText(Star->Stories[StoryIndex].Title);
	ShowLine();
}

void URootProjectorWidget::ShowLine()
{
	const bool bPlaying = Star && Lines.IsValidIndex(LineIndex);
	FaceImage->SetVisibility(bPlaying ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	ButtonRow->SetVisibility(bPlaying ? ESlateVisibility::SelfHitTestInvisible : ESlateVisibility::Collapsed);
	if (!bPlaying)
	{
		LineText->SetText(FilmList->HasAnyChildren()
			? LOCTEXT("Pick", "왼쪽에서 다시 보고 싶은 이야기를 고르세요.")
			: LOCTEXT("Empty", "아직 필름이 없습니다. 광장의 주민과 하트를 쌓아 이야기를 나누면 여기에 한 통씩 모입니다."));
		return;
	}

	// 설명글이 나오는 동안에는 바로 앞에서 말하던 표정을 유지함. 뒤로 넘겨도 맞도록 매번 거슬러 찾음
	const int32 Speaking = Lines.FindLastByPredicate([](const FRootTalkLine& Line) { return !Line.bNarration; }, LineIndex + 1);
	const FRootTalkLine& Line = Lines[LineIndex];
	URootUIStyle::SetImageRegion(*FaceImage, Star->FaceSheet,
		URootResidentData::GetFaceUV(Speaking == INDEX_NONE ? ERootFace::Normal : Lines[Speaking].Face), RootProjectorFaceSize);
	NameText->SetText(Line.bNarration ? FText::GetEmpty() : Star->DisplayName);
	LineText->SetText(Line.Text);
	URootUIMotion::Play(*LineText, ERootMotion::Fade);
	CountText->SetText(FText::Format(INVTEXT("{0} / {1}"), FText::AsNumber(LineIndex + 1), FText::AsNumber(Lines.Num())));
}

void URootProjectorWidget::Move(int32 Step)
{
	if (Lines.IsValidIndex(LineIndex + Step))
	{
		LineIndex += Step;
		ShowLine();
	}
}

FReply URootProjectorWidget::NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	if (InMouseEvent.GetEffectingButton() == EKeys::LeftMouseButton)
	{
		Move(1);
		return FReply::Handled();
	}
	return Super::NativeOnMouseButtonDown(InGeometry, InMouseEvent);
}

#undef LOCTEXT_NAMESPACE
