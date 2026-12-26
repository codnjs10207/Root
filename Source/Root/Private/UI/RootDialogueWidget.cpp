#include "UI/RootDialogueWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/Image.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Core/RootGameState.h"
#include "Core/RootPlayerState.h"
#include "Dungeon/RootTitan.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "InputCoreTypes.h"
#include "Inventory/RootInventoryComponent.h"
#include "Inventory/RootItemData.h"
#include "Player/RootCharacter.h"
#include "Player/RootPlayerController.h"
#include "Player/RootTalkCameraComponent.h"
#include "Quest/RootErrandComponent.h"
#include "Resident/RootAffinityComponent.h"
#include "Resident/RootResident.h"
#include "UI/RootButton.h"
#include "UI/RootItemGridWidget.h"
#include "UI/RootUIStyle.h"

#define LOCTEXT_NAMESPACE "RootDialogueWidget"

namespace
{
	const FVector2D RootSpeechSize(1240.0, 260.0);
	const FVector2D RootSpeechFaceSize(304.0, 342.0);
	constexpr float RootSpeechBottom = 40.0f;

	// 얼굴이 차지하는 왼쪽 자리만큼 글을 오른쪽으로 밀어 둠
	constexpr float RootSpeechTextLeft = 300.0f;
	constexpr int32 RootGiftBagColumns = 10;

	void PlaceAtBottom(UCanvasPanel& Canvas, UWidget& Widget, const FVector2D& Position, const FVector2D& Size)
	{
		UCanvasPanelSlot* CanvasSlot = Canvas.AddChildToCanvas(&Widget);
		CanvasSlot->SetAnchors(FAnchors(0.5f, 1.0f));
		CanvasSlot->SetAlignment(FVector2D(0.5, 1.0));
		CanvasSlot->SetPosition(Position);
		CanvasSlot->SetSize(Size);
	}
}

void URootDialogueWidget::SetResident(ARootResident* NewResident)
{
	Resident = NewResident;
}

void URootDialogueWidget::SetTitan(ARootTitan& NewTitan, URootResidentData& NewTitanData)
{
	Titan = &NewTitan;
	TitanData = &NewTitanData;

	FaceImage->SetVisibility(ESlateVisibility::Collapsed);
	FMargin WindowPadding = SpeechWindow->GetPadding();
	WindowPadding.Left = WindowPadding.Right;
	SpeechWindow->SetPadding(WindowPadding);
}

void URootDialogueWidget::SetScene(const TArray<FRootTalkLine>& NewLines, TFunction<void()> NewOnFinished)
{
	Lines = NewLines;
	OnSceneFinished = MoveTemp(NewOnFinished);
}

URootResidentData* URootDialogueWidget::GetData() const
{
	return Resident.IsValid() ? Resident->GetData() : TitanData.Get();
}

URootAffinityComponent* URootDialogueWidget::GetAffinity() const
{
	const ARootGameState* RootGameState = GetWorld()->GetGameState<ARootGameState>();
	return RootGameState ? RootGameState->GetAffinity() : nullptr;
}

ARootPlayerState* URootDialogueWidget::GetVisitor() const
{
	const APlayerController* PlayerController = GetOwningPlayer();
	return PlayerController ? PlayerController->GetPlayerState<ARootPlayerState>() : nullptr;
}

void URootDialogueWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	SetIsFocusable(true);

	UCanvasPanel* Canvas = WidgetTree->ConstructWidget<UCanvasPanel>();
	WidgetTree->RootWidget = Canvas;
	SpeechPanel = CreateSpeech();
	PlaceAtBottom(*Canvas, *SpeechPanel, FVector2D(0.0, -RootSpeechBottom),
		FVector2D(RootSpeechSize.X, RootSpeechFaceSize.Y + 20.0));

	GiftPanel = CreateGiftPanel();
	UCanvasPanelSlot* GiftSlot = Canvas->AddChildToCanvas(GiftPanel);
	GiftSlot->SetAnchors(FAnchors(0.5f, 1.0f));
	GiftSlot->SetAlignment(FVector2D(0.5, 1.0));
	GiftSlot->SetPosition(FVector2D(0.0, -RootSpeechBottom));
	GiftSlot->SetAutoSize(true);
}

UWidget* URootDialogueWidget::CreateSpeech()
{
	UCanvasPanel* Panel = WidgetTree->ConstructWidget<UCanvasPanel>();

	UVerticalBox* Column = WidgetTree->ConstructWidget<UVerticalBox>();
	NameText = URootUIStyle::CreateText(*WidgetTree, FText::GetEmpty(), 24);
	URootUIStyle::ApplyTitle(*NameText);
	UHorizontalBox* NameRow = WidgetTree->ConstructWidget<UHorizontalBox>();
	NameRow->AddChildToHorizontalBox(NameText);
	MoodText = URootUIStyle::CreateText(*WidgetTree, FText::GetEmpty(), 17);
	UHorizontalBoxSlot* MoodSlot = NameRow->AddChildToHorizontalBox(MoodText);
	MoodSlot->SetPadding(FMargin(16.0f, 0.0f, 0.0f, 0.0f));
	MoodSlot->SetVerticalAlignment(VAlign_Center);
	Column->AddChildToVerticalBox(NameRow)->SetPadding(FMargin(0.0f, 0.0f, 0.0f, 10.0f));
	LineText = URootUIStyle::CreateText(*WidgetTree, FText::GetEmpty(), 22);
	LineText->SetAutoWrapText(true);
	Column->AddChildToVerticalBox(LineText)->SetSize(FSlateChildSize(ESlateSizeRule::Fill));

	MenuRow = WidgetTree->ConstructWidget<UHorizontalBox>();
	const auto AddMenuButton = [this](URootButton* Button)
	{
		MenuRow->AddChildToHorizontalBox(Button)->SetPadding(FMargin(0.0f, 0.0f, 12.0f, 0.0f));
	};
	AddMenuButton(URootButton::Create(*WidgetTree, LOCTEXT("Talk", "말 걸기"), 20, [this]()
	{
		if (URootAffinityComponent* Affinity = GetAffinity(); Affinity && GetData() && GetVisitor())
		{
			StartLines(Affinity->Talk(*GetData(), *GetVisitor()));
		}
	}));
	GiftButton = URootButton::Create(*WidgetTree, LOCTEXT("Gift", "선물하기"), 20, [this]() { ShowGift(); });
	AddMenuButton(GiftButton);
	AddMenuButton(URootButton::Create(*WidgetTree, LOCTEXT("Leave", "그만하기"), 20, [this]() { Close(); }));
	Column->AddChildToVerticalBox(MenuRow)->SetHorizontalAlignment(HAlign_Right);

	ChoiceRow = WidgetTree->ConstructWidget<UHorizontalBox>();
	Column->AddChildToVerticalBox(ChoiceRow)->SetHorizontalAlignment(HAlign_Right);

	NextText = URootUIStyle::CreateText(*WidgetTree, LOCTEXT("Next", "E  다음"), 17);
	URootUIStyle::ApplyTitle(*NextText);
	Column->AddChildToVerticalBox(NextText)->SetHorizontalAlignment(HAlign_Right);

	SpeechWindow = URootUIStyle::CreateWindow(*WidgetTree, *Column);
	FMargin WindowPadding = SpeechWindow->GetPadding();
	WindowPadding.Left = RootSpeechTextLeft;
	SpeechWindow->SetPadding(WindowPadding);
	UCanvasPanelSlot* WindowSlot = Panel->AddChildToCanvas(SpeechWindow);
	WindowSlot->SetAnchors(FAnchors(0.0f, 1.0f, 1.0f, 1.0f));
	WindowSlot->SetOffsets(FMargin(0.0f, -RootSpeechSize.Y, 0.0f, RootSpeechSize.Y));

	// 창의 위로 솟은 얼굴. 아래쪽은 창틀 안쪽에 맞닿게 함
	FaceImage = WidgetTree->ConstructWidget<UImage>();
	UCanvasPanelSlot* FaceSlot = Panel->AddChildToCanvas(FaceImage);
	FaceSlot->SetAnchors(FAnchors(0.0f, 1.0f));
	FaceSlot->SetAlignment(FVector2D(0.0, 1.0));
	FaceSlot->SetPosition(FVector2D(16.0, -18.0));
	FaceSlot->SetSize(RootSpeechFaceSize);
	return Panel;
}

UWidget* URootDialogueWidget::CreateGiftPanel()
{
	UVerticalBox* Column = WidgetTree->ConstructWidget<UVerticalBox>();
	GiftHintText = URootUIStyle::CreateText(*WidgetTree, FText::GetEmpty(), 18);
	Column->AddChildToVerticalBox(GiftHintText)->SetHorizontalAlignment(HAlign_Center);

	// 가운데의 선물 칸. 두 번 누르면 비워짐
	GiftTile = CreateWidget<URootItemTileWidget>(this, URootItemTileWidget::StaticClass());
	GiftTile->SetHighlighted(true);
	GiftTile->SetOnDoubleClicked([this]() { ClearGift(); });
	GiftTile->SetOnDropped([this](const URootItemDragOperation& Operation) { PickGift(Operation.SlotIndex); });
	UVerticalBoxSlot* TileSlot = Column->AddChildToVerticalBox(GiftTile);
	TileSlot->SetHorizontalAlignment(HAlign_Center);
	TileSlot->SetPadding(FMargin(0.0f, 12.0f));

	UHorizontalBox* Buttons = WidgetTree->ConstructWidget<UHorizontalBox>();
	ConfirmButton = URootButton::Create(*WidgetTree, LOCTEXT("Confirm", "확인"), 20, [this]() { ConfirmGift(); });
	Buttons->AddChildToHorizontalBox(ConfirmButton)->SetPadding(FMargin(0.0f, 0.0f, 12.0f, 0.0f));
	Buttons->AddChildToHorizontalBox(URootButton::Create(*WidgetTree, LOCTEXT("Back", "돌아가기"), 20, [this]() { ShowMenu(); }));
	UVerticalBoxSlot* ButtonsSlot = Column->AddChildToVerticalBox(Buttons);
	ButtonsSlot->SetHorizontalAlignment(HAlign_Center);
	ButtonsSlot->SetPadding(FMargin(0.0f, 0.0f, 0.0f, 16.0f));

	BagGrid = CreateWidget<URootItemGridWidget>(this, URootItemGridWidget::StaticClass());
	BagGrid->Setup(RootGiftBagColumns, [this](int32 SlotIndex) { PickGift(SlotIndex); });
	BagGrid->EnableDragging([](int32, int32) {});
	Column->AddChildToVerticalBox(BagGrid)->SetHorizontalAlignment(HAlign_Center);
	return URootUIStyle::CreateWindow(*WidgetTree, *Column);
}

void URootDialogueWidget::NativeConstruct()
{
	Super::NativeConstruct();

	if (Resident.IsValid() && GetOwningPlayerPawn())
	{
		Resident->StartTalk(*GetOwningPlayerPawn());
		if (const ARootCharacter* Character = GetOwningPlayerPawn<ARootCharacter>())
		{
			Character->GetTalkCamera()->Begin(*Resident);
		}
	}
	if (Titan.IsValid())
	{
		Titan->StartTalk();
	}
	if (OnSceneFinished)
	{
		StartLines(TArray<FRootTalkLine>(Lines));
	}
	else
	{
		ShowMenu();
	}
}

void URootDialogueWidget::NativeDestruct()
{
	if (Resident.IsValid())
	{
		Resident->EndTalk();
	}
	if (Titan.IsValid())
	{
		Titan->EndTalk();
	}
	if (const ARootCharacter* Character = GetOwningPlayerPawn<ARootCharacter>())
	{
		Character->GetTalkCamera()->End();
	}

	Super::NativeDestruct();
}

void URootDialogueWidget::SetMode(EMode NewMode)
{
	Mode = NewMode;
	const bool bGift = Mode == EMode::Gift;
	SpeechPanel->SetVisibility(bGift ? ESlateVisibility::Collapsed : ESlateVisibility::SelfHitTestInvisible);
	GiftPanel->SetVisibility(bGift ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
	MenuRow->SetVisibility(Mode == EMode::Menu ? ESlateVisibility::SelfHitTestInvisible : ESlateVisibility::Collapsed);
	ChoiceRow->SetVisibility(IsChoosing() ? ESlateVisibility::SelfHitTestInvisible : ESlateVisibility::Collapsed);
	NextText->SetVisibility(Mode == EMode::Lines && !IsChoosing() ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);

	// 누른 버튼이 사라져도 키 입력을 계속 받음
	SetKeyboardFocus();
}

void URootDialogueWidget::ShowMenu()
{
	const URootResidentData* Data = GetData();
	const URootAffinityComponent* Affinity = GetAffinity();
	if (!Data || !Affinity)
	{
		return;
	}

	const bool bCanGive = Affinity->CanGive(*Data);
	GiftButton->SetIsEnabled(bCanGive);
	GiftButton->SetToolTipText(bCanGive ? FText::GetEmpty() : LOCTEXT("GiftedToday", "오늘은 이미 선물했습니다"));

	CurrentFace = ERootFace::Normal;
	FRootTalkLine Line;
	Line.bNarration = true;
	Line.Text = Affinity->FindBond(Data)
		? FText::Format(LOCTEXT("Waiting", "{0} {1}"), Data->Role, Data->DisplayName)
		: LOCTEXT("Stranger", "처음 보는 주민입니다. 말을 걸어 볼까요?");
	ShowLine(Line);
	SetMode(EMode::Menu);
}

void URootDialogueWidget::StartLines(const TArray<FRootTalkLine>& NewLines)
{
	Lines = NewLines;
	LineIndex = 0;
	if (Lines.IsEmpty())
	{
		ShowMenu();
		return;
	}
	ShowLine(Lines[0]);
	SetMode(EMode::Lines);
}

void URootDialogueWidget::ShowLine(const FRootTalkLine& Line)
{
	const URootResidentData* Data = GetData();
	NameText->SetText(Line.bNarration || !Data ? FText::GetEmpty() : Data->DisplayName);
	MoodText->SetText(FText::GetEmpty());
	// 할 일이 세 줄인 퀘스트도 창 안에 들어오게 빈 이름 줄을 접음
	NameText->GetParent()->SetVisibility(Line.bErrandOffer ? ESlateVisibility::Collapsed : ESlateVisibility::SelfHitTestInvisible);
	LineText->SetText(Line.Text);
	// 설명글과 부탁의 수락, 거절 버튼이 나오는 동안에는 바로 앞에서 말하던 표정을 유지함
	if (!Line.bNarration)
	{
		CurrentFace = Line.Face;
	}
	if (Titan.IsValid())
	{
		Titan->SetTalkFace(CurrentFace);
	}
	else
	{
		URootUIStyle::SetImageRegion(*FaceImage, Data ? Data->FaceSheet : nullptr, URootResidentData::GetFaceUV(CurrentFace), RootSpeechFaceSize);
	}

	ChoiceRow->ClearChildren();
	for (int32 Index = 0; Index < Line.Choices.Num(); ++Index)
	{
		URootButton* Button = URootButton::Create(*WidgetTree, Line.Choices[Index].Text, 20, [this, Index]() { Choose(Index); });
		ChoiceRow->AddChildToHorizontalBox(Button)->SetPadding(FMargin(12.0f, 0.0f, 0.0f, 0.0f));
	}
}

bool URootDialogueWidget::IsChoosing() const
{
	return Mode == EMode::Lines && Lines.IsValidIndex(LineIndex) && !Lines[LineIndex].Choices.IsEmpty();
}

void URootDialogueWidget::Choose(int32 Choice)
{
	if (!IsChoosing() || !Lines[LineIndex].Choices.IsValidIndex(Choice))
	{
		return;
	}

	URootAffinityComponent* Affinity = GetAffinity();
	URootResidentData* Data = GetData();
	if (Lines[LineIndex].bFavorOffer)
	{
		if (Affinity && Data)
		{
			StartLines(Affinity->AnswerFavor(*Data, Choice == 0));
		}
		return;
	}

	if (Lines[LineIndex].bErrandOffer)
	{
		if (Data)
		{
			StartLines(GetWorld()->GetGameState<ARootGameState>()->GetErrands()->Answer(*Data, Choice == 0));
		}
		return;
	}

	// 고른 대답에 대한 말을 바로 뒤에 끼워 넣음
	PickedChoices.Add(Choice);
	const FRootTalkChoice Chosen = Lines[LineIndex].Choices[Choice];
	if (!Chosen.Reply.IsEmpty())
	{
		FRootTalkLine Reply;
		Reply.Text = Chosen.Reply;
		Reply.Face = Chosen.ReplyFace;
		Lines.Insert(Reply, LineIndex + 1);
	}
	NextLine();

	// 정해진 장면의 대답은 호감도와 이야기 기록에 넣지 않음
	const int32 Change = Affinity && Data && !OnSceneFinished ? Affinity->AddChoice(*Data, Choice, Chosen.Points) : 0;
	if (Change != 0)
	{
		MoodText->SetText(Change > 0 ? LOCTEXT("MoodUp", "호감도가 조금 올랐어요") : LOCTEXT("MoodDown", "호감도가 조금 내려갔어요"));
	}
}

void URootDialogueWidget::NextLine()
{
	++LineIndex;
	if (Lines.IsValidIndex(LineIndex))
	{
		ShowLine(Lines[LineIndex]);
		SetMode(EMode::Lines);
	}
	else if (OnSceneFinished)
	{
		OnSceneFinished();
	}
	else
	{
		ShowMenu();
	}
}

void URootDialogueWidget::Close()
{
	if (ARootPlayerController* PlayerController = Cast<ARootPlayerController>(GetOwningPlayer()))
	{
		PlayerController->CloseModal();
	}
}

bool URootDialogueWidget::HandleInteractKey()
{
	if (Mode == EMode::Lines)
	{
		// 고를 것이 있으면 버튼을 눌러야 넘어감
		if (!IsChoosing())
		{
			NextLine();
		}
		return true;
	}
	return Mode == EMode::Gift;
}

void URootDialogueWidget::HandleConfirmKey()
{
	if (Mode == EMode::Lines && !IsChoosing())
	{
		NextLine();
	}
	else if (Mode == EMode::Gift)
	{
		ConfirmGift();
	}
}

FReply URootDialogueWidget::NativeOnPreviewKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent)
{
	if (InKeyEvent.GetKey() == EKeys::Enter)
	{
		HandleConfirmKey();
		return FReply::Handled();
	}
	return Super::NativeOnPreviewKeyDown(InGeometry, InKeyEvent);
}

FReply URootDialogueWidget::NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	if (Mode == EMode::Lines && !IsChoosing() && InMouseEvent.GetEffectingButton() == EKeys::LeftMouseButton)
	{
		NextLine();
		return FReply::Handled();
	}
	return Super::NativeOnMouseButtonDown(InGeometry, InMouseEvent);
}

void URootDialogueWidget::ShowGift()
{
	if (const ARootPlayerState* Visitor = GetVisitor())
	{
		BagGrid->SetStacks(Visitor->GetInventory()->GetSlots());
		ClearGift();
		SetMode(EMode::Gift);
	}
}

void URootDialogueWidget::PickGift(int32 SlotIndex)
{
	const ARootPlayerState* Visitor = GetVisitor();
	if (!Visitor || !Visitor->GetInventory()->GetSlots().IsValidIndex(SlotIndex))
	{
		return;
	}

	const FRootItemStack& Stack = Visitor->GetInventory()->GetSlots()[SlotIndex];
	if (Stack.IsEmpty())
	{
		return;
	}
	if (Stack.Item->ItemType == ERootItemType::Weapon)
	{
		GiftHintText->SetText(LOCTEXT("NoWeapon", "무기는 선물할 수 없습니다."));
		return;
	}

	Gift = Stack.Item;
	FRootItemStack Single;
	Single.Item = Gift;
	Single.Count = 1;
	GiftTile->SetStack(Single);
	ConfirmButton->SetIsEnabled(true);
	GiftHintText->SetText(FText::Format(LOCTEXT("GiveHint", "{0} 1개를 선물할까요?"), Gift->DisplayName));
}

void URootDialogueWidget::ClearGift()
{
	Gift = nullptr;
	GiftTile->SetStack(FRootItemStack());
	ConfirmButton->SetIsEnabled(false);
	GiftHintText->SetText(LOCTEXT("PickHint", "선물할 물건을 두 번 누르거나 가운데 칸에 끌어다 놓으세요."));
}

void URootDialogueWidget::ConfirmGift()
{
	URootAffinityComponent* Affinity = GetAffinity();
	URootResidentData* Data = GetData();
	if (!Gift || !Affinity || !Data || !GetVisitor())
	{
		return;
	}

	ERootGiftTaste Taste = ERootGiftTaste::Normal;
	const TArray<FRootTalkLine> Reaction = Affinity->Give(*Data, *Gift, *GetVisitor(), Taste);
	if (Resident.IsValid() && Taste <= ERootGiftTaste::Like)
	{
		Resident->PlayGesture(Data->HappyAnimation);
	}
	StartLines(Reaction);
}

#undef LOCTEXT_NAMESPACE
