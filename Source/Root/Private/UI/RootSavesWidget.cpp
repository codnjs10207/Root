#include "UI/RootSavesWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Brushes/SlateNoResource.h"
#include "Brushes/SlateRoundedBoxBrush.h"
#include "Components/Border.h"
#include "Components/BorderSlot.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/EditableText.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/Image.h"
#include "Components/ScrollBox.h"
#include "Components/ScrollBoxSlot.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Core/RootPlayerState.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "Player/RootAppearanceComponent.h"
#include "Player/RootPlayerController.h"
#include "Player/RootPortraitStudio.h"
#include "TimerManager.h"
#include "UI/RootButton.h"
#include "UI/RootScreenTransition.h"
#include "UI/RootUIMotion.h"
#include "UI/RootUIStyle.h"
#include "UObject/ConstructorHelpers.h"

#define LOCTEXT_NAMESPACE "RootSavesWidget"

namespace
{
	constexpr float RootSavesListWidth = 1072.0f;
	constexpr float RootSavesDialogWidth = 712.0f;

	// 네 칸 반이 보이는 높이. 더 있으면 내려서 봄
	constexpr float RootSavesListHeight = 750.0f;

	constexpr float RootCardHeight = 156.0f;
	constexpr float RootCardGap = 14.0f;
	constexpr float RootCardSideWidth = 150.0f;
	constexpr float RootPortraitDisplaySize = 114.0f;
	constexpr float RootCoinSize = 28.0f;
	constexpr float RootNameFieldHeight = 56.0f;
	constexpr float RootCheckBoxSize = 34.0f;

	// 게임을 시작할 때 밝아지는 시간
	constexpr float RootSavesBrightenTime = 1.0f;

	const FLinearColor RootSavesShadeColor(0.01f, 0.014f, 0.022f, 0.62f);
	const FLinearColor RootSavesNoteColor = FLinearColor::FromSRGBColor(FColor(190, 172, 140));
	const FLinearColor RootCheckBoxColor = FLinearColor::FromSRGBColor(FColor(10, 15, 23, 170));
	const FLinearColor RootCheckBoxLineColor = FLinearColor::FromSRGBColor(FColor(185, 138, 72));
	const FLinearColor RootCheckBoxHoverColor = FLinearColor::FromSRGBColor(FColor(95, 140, 154, 72));
	const FLinearColor RootSavesWarningColor = FLinearColor::FromSRGBColor(FColor(240, 128, 96));
}

URootSavesWidget::URootSavesWidget(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	static ConstructorHelpers::FObjectFinder<UTexture2D> CoinFinder(TEXT("/Game/Root/Art/Icons/T_Icon_Coin"));
	CoinTexture = CoinFinder.Object;
}

void URootSavesWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	SetIsFocusable(true);
	UCanvasPanel* Canvas = WidgetTree->ConstructWidget<UCanvasPanel>();
	WidgetTree->RootWidget = Canvas;

	UImage* Shade = WidgetTree->ConstructWidget<UImage>();
	Shade->SetColorAndOpacity(RootSavesShadeColor);
	UCanvasPanelSlot* ShadeSlot = Canvas->AddChildToCanvas(Shade);
	ShadeSlot->SetAnchors(FAnchors(0.0f, 0.0f, 1.0f, 1.0f));
	ShadeSlot->SetOffsets(FMargin(0.0f));

	Column = WidgetTree->ConstructWidget<UVerticalBox>();
	WindowBox = WidgetTree->ConstructWidget<USizeBox>();
	WindowBox->SetContent(Column);
	UCanvasPanelSlot* WindowSlot = Canvas->AddChildToCanvas(URootUIStyle::CreateWindow(*WidgetTree, *WindowBox));
	WindowSlot->SetAnchors(FAnchors(0.5f, 0.5f));
	WindowSlot->SetAlignment(FVector2D(0.5, 0.5));
	WindowSlot->SetPosition(FVector2D::ZeroVector);
	WindowSlot->SetAutoSize(true);
}

void URootSavesWidget::NativeConstruct()
{
	Super::NativeConstruct();

	if (bStartsNewGame)
	{
		ShowNewGame();
	}
	else
	{
		ShowList();
	}
	URootUIMotion::OpenWindows(*this);
}

void URootSavesWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	for (const FCard& Card : Cards)
	{
		const URootButton* Button = Card.Button.Get();
		UTextBlock* Hint = Card.Hint.Get();
		if (Button && Hint)
		{
			Hint->SetVisibility(Button->IsHovered() ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Hidden);
		}
	}
}

FReply URootSavesWidget::NativeOnPreviewKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent)
{
	// 타이틀에서 연 창은 컨트롤러가 닫지 않으므로 여기서 처리
	if (InKeyEvent.GetKey() == EKeys::Escape && BackAction)
	{
		const TFunction<void()> Back = BackAction;
		Back();
		return FReply::Handled();
	}
	return Super::NativeOnPreviewKeyDown(InGeometry, InKeyEvent);
}

FReply URootSavesWidget::NativeOnKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent)
{
	// 이름에 쓰는 글자가 미니맵 같은 게임의 키로 넘어가지 않게 함
	const FReply Reply = Super::NativeOnKeyDown(InGeometry, InKeyEvent);
	return NameField ? FReply::Handled() : Reply;
}

FReply URootSavesWidget::NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	// 빈 곳을 눌러도 키보드가 게임 화면으로 넘어가지 않아 ESC가 계속 들음
	Super::NativeOnMouseButtonDown(InGeometry, InMouseEvent);
	return FReply::Handled();
}

void URootSavesWidget::ShowList()
{
	const TArray<FRootSaveSummary> Saves = URootSaveSlots::Get(*this).GetSaves();
	if (Saves.IsEmpty())
	{
		Close();
		return;
	}

	UHorizontalBox* TitleRow = StartPage(LOCTEXT("ListTitle", "이어 하기"), RootSavesListWidth, [this]() { Close(); });
	TitleRow->AddChildToHorizontalBox(URootButton::Create(*WidgetTree, LOCTEXT("Close", "닫기"), 18, [this]() { Close(); }));

	UVerticalBox* List = WidgetTree->ConstructWidget<UVerticalBox>();
	const TArray<UTexture2D*> Portraits = TakePortraits(Saves);
	for (int32 Index = 0; Index < Saves.Num(); ++Index)
	{
		AddCard(*List, Saves[Index], Portraits[Index]);
	}

	UScrollBox* Scroll = WidgetTree->ConstructWidget<UScrollBox>();
	Scroll->AddChild(List);
	USizeBox* ListBox = WidgetTree->ConstructWidget<USizeBox>();
	ListBox->SetMaxDesiredHeight(RootSavesListHeight);
	ListBox->SetContent(Scroll);
	Column->AddChildToVerticalBox(ListBox);
	FocusLater(*this);
}

void URootSavesWidget::AddCard(UVerticalBox& List, const FRootSaveSummary& Save, UTexture2D* Portrait)
{
	UHorizontalBox* Content = WidgetTree->ConstructWidget<UHorizontalBox>();
	UImage* Picture = URootUIStyle::CreateImage(*WidgetTree, Portrait, RootPortraitDisplaySize);
	UHorizontalBoxSlot* PictureSlot = Content->AddChildToHorizontalBox(URootUIStyle::CreateSlot(*WidgetTree, *Picture));
	PictureSlot->SetVerticalAlignment(VAlign_Center);
	PictureSlot->SetPadding(FMargin(0.0f, 0.0f, 24.0f, 0.0f));

	UVerticalBox* Texts = WidgetTree->ConstructWidget<UVerticalBox>();
	UHorizontalBoxSlot* TextsSlot = Content->AddChildToHorizontalBox(Texts);
	TextsSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
	TextsSlot->SetVerticalAlignment(VAlign_Center);

	UTextBlock* NameText = URootUIStyle::CreateText(*WidgetTree, URootSaveSlots::GetDisplayName(Save.FarmName), 28);
	URootUIStyle::ApplyTitle(*NameText);
	Texts->AddChildToVerticalBox(NameText);

	UHorizontalBox* Progress = WidgetTree->ConstructWidget<UHorizontalBox>();
	Texts->AddChildToVerticalBox(Progress)->SetPadding(FMargin(0.0f, 4.0f, 0.0f, 0.0f));
	Progress->AddChildToHorizontalBox(URootUIStyle::CreateText(*WidgetTree,
		FText::Format(LOCTEXT("Day", "{0}일째"), FText::AsNumber(Save.Day)), 20))->SetVerticalAlignment(VAlign_Center);
	UHorizontalBoxSlot* CoinSlot = Progress->AddChildToHorizontalBox(URootUIStyle::CreateImage(*WidgetTree, CoinTexture, RootCoinSize));
	CoinSlot->SetVerticalAlignment(VAlign_Center);
	CoinSlot->SetPadding(FMargin(26.0f, 0.0f, 6.0f, 0.0f));
	Progress->AddChildToHorizontalBox(URootUIStyle::CreateText(*WidgetTree, FText::AsNumber(Save.Coins), 20))
		->SetVerticalAlignment(VAlign_Center);

	// 이 기록이 없던 때의 저장은 다음에 저장할 때부터 보임
	const FText Record = DescribeRecord(Save);
	if (!Record.IsEmpty())
	{
		UTextBlock* RecordText = URootUIStyle::CreateText(*WidgetTree, Record, 16);
		RecordText->SetColorAndOpacity(FSlateColor(RootSavesNoteColor));
		Texts->AddChildToVerticalBox(RecordText)->SetPadding(FMargin(0.0f, 5.0f, 0.0f, 0.0f));
	}

	UTextBlock* Hint = URootUIStyle::CreateText(*WidgetTree, LOCTEXT("Continue", "이어 하기"), 22);
	Hint->SetVisibility(ESlateVisibility::Hidden);
	UHorizontalBoxSlot* HintSlot = Content->AddChildToHorizontalBox(Hint);
	HintSlot->SetVerticalAlignment(VAlign_Center);
	HintSlot->SetPadding(FMargin(16.0f, 0.0f));

	URootButton* CardButton = URootButton::CreateWithContent(*WidgetTree, *Content, FMargin(16.0f, 0.0f), [this, Save]()
	{
		StartInDark([Save](ARootPlayerController& PlayerController) { PlayerController.ContinueGame(Save); });
	});
	FCard& Card = Cards.AddDefaulted_GetRef();
	Card.Button = CardButton;
	Card.Hint = Hint;

	UVerticalBox* Side = WidgetTree->ConstructWidget<UVerticalBox>();
	const auto AddSideButton = [this, Side](const FText& Text, float TopGap, TFunction<void()> OnPressed)
	{
		UVerticalBoxSlot* ButtonSlot = Side->AddChildToVerticalBox(URootButton::Create(*WidgetTree, Text, 16, MoveTemp(OnPressed)));
		ButtonSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
		ButtonSlot->SetPadding(FMargin(0.0f, TopGap, 0.0f, 0.0f));
	};
	AddSideButton(LOCTEXT("Rename", "이름 바꾸기"), 0.0f, [this, Save]() { ShowRename(Save); });
	AddSideButton(LOCTEXT("Delete", "지우기"), 10.0f, [this, Save]() { ShowDelete(Save); });

	USizeBox* SideBox = WidgetTree->ConstructWidget<USizeBox>();
	SideBox->SetWidthOverride(RootCardSideWidth);
	SideBox->SetContent(Side);

	UHorizontalBox* Row = WidgetTree->ConstructWidget<UHorizontalBox>();
	Row->AddChildToHorizontalBox(CardButton)->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
	Row->AddChildToHorizontalBox(SideBox)->SetPadding(FMargin(12.0f, 0.0f, 8.0f, 0.0f));
	USizeBox* RowBox = WidgetTree->ConstructWidget<USizeBox>();
	RowBox->SetHeightOverride(RootCardHeight);
	RowBox->SetContent(Row);
	List.AddChildToVerticalBox(RowBox)->SetPadding(FMargin(0.0f, 0.0f, 0.0f, RootCardGap));
}

void URootSavesWidget::ShowNewGame()
{
	StartPage(LOCTEXT("NewTitle", "새로 시작"), RootSavesDialogWidth, [this]() { Close(); });
	const bool bHasSaves = !URootSaveSlots::Get(*this).GetSaves().IsEmpty();
	AddNameField(FString(),
		bHasSaves
			? LOCTEXT("NewNote", "다른 세이브는 그대로 남고, 이름은 나중에 바꿀 수 있어요")
			: LOCTEXT("FirstNote", "이름은 나중에 바꿀 수 있어요"),
		[this](const FString& FarmName)
		{
			StartInDark([FarmName, bSkip = bSkipIntro](ARootPlayerController& PlayerController)
			{
				PlayerController.StartNewGame(FarmName, bSkip);
			});
		});
	AddSkipIntroBox();
	AddNameButtons(LOCTEXT("Start", "시작하기"));
}

void URootSavesWidget::ShowRename(const FRootSaveSummary& Save)
{
	StartPage(LOCTEXT("RenameTitle", "이름 바꾸기"), RootSavesDialogWidth, [this]() { ShowList(); });
	AddNameField(Save.FarmName, FText::GetEmpty(),
		[this, SaveNumber = Save.Number](const FString& FarmName)
		{
			URootSaveSlots::Get(*this).RenameFarm(SaveNumber, FarmName);
			ShowList();
		});
	AddNameButtons(LOCTEXT("RenameConfirm", "바꾸기"));
}

void URootSavesWidget::ShowDelete(const FRootSaveSummary& Save)
{
	StartPage(LOCTEXT("DeleteTitle", "세이브 지우기"), RootSavesDialogWidth, [this]() { ShowList(); });
	UTextBlock* Question = URootUIStyle::CreateText(*WidgetTree,
		FText::Format(LOCTEXT("DeleteQuestion", "{0}일째인 \"{1}\" 세이브를 지울까요?\n지우면 되돌릴 수 없어요"),
			FText::AsNumber(Save.Day), URootSaveSlots::GetDisplayName(Save.FarmName)), 20);
	Question->SetAutoWrapText(true);
	Column->AddChildToVerticalBox(Question);

	UHorizontalBox* Buttons = AddButtonLine();
	Buttons->AddChildToHorizontalBox(URootButton::Create(*WidgetTree, LOCTEXT("DeleteConfirm", "지우기"), 18,
		[this, SaveNumber = Save.Number]()
		{
			URootSaveSlots::Get(*this).Delete(SaveNumber);
			ShowList();
		}))->SetPadding(FMargin(14.0f, 0.0f, 0.0f, 0.0f));
	FocusLater(*this);
}

UHorizontalBox* URootSavesWidget::StartPage(const FText& Title, float Width, TFunction<void()> OnBack)
{
	Column->ClearChildren();
	Cards.Reset();
	NameField = nullptr;
	NameNote = nullptr;
	NameButton = nullptr;
	SkipIntroMark = nullptr;
	BackAction = MoveTemp(OnBack);
	URootUIMotion::Play(*Column, ERootMotion::Fade);
	WindowBox->SetWidthOverride(Width);

	UHorizontalBox* TitleRow = WidgetTree->ConstructWidget<UHorizontalBox>();
	Column->AddChildToVerticalBox(TitleRow)->SetPadding(FMargin(0.0f, 0.0f, 0.0f, 20.0f));
	UTextBlock* TitleText = URootUIStyle::CreateText(*WidgetTree, Title, 32);
	URootUIStyle::ApplyTitle(*TitleText);
	UHorizontalBoxSlot* TitleSlot = TitleRow->AddChildToHorizontalBox(TitleText);
	TitleSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
	TitleSlot->SetVerticalAlignment(VAlign_Center);
	return TitleRow;
}

void URootSavesWidget::AddNameField(const FString& Name, const FText& Note, TFunction<void(const FString&)> OnConfirm)
{
	NameAction = MoveTemp(OnConfirm);
	Column->AddChildToVerticalBox(URootUIStyle::CreateText(*WidgetTree, LOCTEXT("AskName", "농장 이름을 지어 주세요"), 20));

	NameField = WidgetTree->ConstructWidget<UEditableText>();
	FEditableTextStyle NameStyle = NameField->WidgetStyle;
	NameStyle.SetColorAndOpacity(FSlateColor(URootUIStyle::GetTextColor()));
	NameField->SetWidgetStyle(NameStyle);
	NameField->SetFont(URootUIStyle::GetFont(22));
	NameField->SetClearKeyboardFocusOnCommit(false);
	NameField->SetHintText(URootSaveSlots::GetDisplayName(FString()));
	NameField->SetText(FText::FromString(Name));
	NameField->OnTextChanged.AddDynamic(this, &URootSavesWidget::HandleNameChanged);
	NameField->OnTextCommitted.AddDynamic(this, &URootSavesWidget::HandleNameCommitted);
	UBorder* FieldBorder = URootUIStyle::CreateSlot(*WidgetTree, *NameField);
	UBorderSlot* FieldSlot = CastChecked<UBorderSlot>(NameField->Slot);
	FieldSlot->SetPadding(FMargin(18.0f, 0.0f));
	FieldSlot->SetVerticalAlignment(VAlign_Center);
	USizeBox* FieldBox = WidgetTree->ConstructWidget<USizeBox>();
	FieldBox->SetHeightOverride(RootNameFieldHeight);
	FieldBox->SetContent(FieldBorder);
	Column->AddChildToVerticalBox(FieldBox)->SetPadding(FMargin(0.0f, 12.0f, 0.0f, 0.0f));

	if (!Note.IsEmpty())
	{
		AddNote(Note);
	}
	NameNote = AddNote(FText::Format(LOCTEXT("NameTooLong", "{0}자까지 쓸 수 있어요"), FText::AsNumber(URootSaveSlots::MaxNameLength)));
	NameNote->SetColorAndOpacity(FSlateColor(RootSavesWarningColor));
	NameNote->SetVisibility(ESlateVisibility::Collapsed);
}

void URootSavesWidget::AddNameButtons(const FText& ConfirmText)
{
	NameButton = URootButton::Create(*WidgetTree, ConfirmText, 18, [this]() { ConfirmName(); });
	AddButtonLine()->AddChildToHorizontalBox(NameButton)->SetPadding(FMargin(14.0f, 0.0f, 0.0f, 0.0f));
	FocusLater(*NameField);
}

void URootSavesWidget::AddSkipIntroBox()
{
	// 체크 표시 글자가 글씨체에 없어서 제목 글씨체의 V로 표시
	SkipIntroMark = URootUIStyle::CreateText(*WidgetTree, INVTEXT("V"), 24);
	URootUIStyle::ApplyTitle(*SkipIntroMark);
	SkipIntroMark->SetVisibility(bSkipIntro ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Hidden);
	UBorder* Square = URootUIStyle::CreatePanel(*WidgetTree, *SkipIntroMark, RootCheckBoxColor, RootCheckBoxLineColor, 5.0f, FMargin(0.0f));
	UBorderSlot* MarkSlot = CastChecked<UBorderSlot>(SkipIntroMark->Slot);
	MarkSlot->SetHorizontalAlignment(HAlign_Center);
	MarkSlot->SetVerticalAlignment(VAlign_Center);
	// 이 글씨체의 V는 줄 가운데보다 아래에 그려짐
	SkipIntroMark->SetRenderTranslation(FVector2D(0.0, -3.5));
	USizeBox* SquareBox = WidgetTree->ConstructWidget<USizeBox>();
	SquareBox->SetWidthOverride(RootCheckBoxSize);
	SquareBox->SetHeightOverride(RootCheckBoxSize);
	SquareBox->SetContent(Square);

	UHorizontalBox* Content = WidgetTree->ConstructWidget<UHorizontalBox>();
	Content->AddChildToHorizontalBox(SquareBox)->SetVerticalAlignment(VAlign_Center);
	UHorizontalBoxSlot* LabelSlot = Content->AddChildToHorizontalBox(
		URootUIStyle::CreateText(*WidgetTree, LOCTEXT("SkipIntro", "인트로 생략"), 20));
	LabelSlot->SetVerticalAlignment(VAlign_Center);
	LabelSlot->SetPadding(FMargin(12.0f, 0.0f, 0.0f, 0.0f));

	// 글자를 눌러도 되도록 네모와 글자를 한 버튼에 넣음
	URootButton* Button = URootButton::CreateWithContent(*WidgetTree, *Content, FMargin(6.0f, 4.0f, 14.0f, 4.0f), [this]() { ToggleSkipIntro(); });
	const FSlateRoundedBoxBrush HoverBrush(RootCheckBoxHoverColor, 8.0f);
	FButtonStyle ButtonStyle = Button->GetStyle();
	ButtonStyle.SetNormal(FSlateNoResource());
	ButtonStyle.SetHovered(HoverBrush);
	ButtonStyle.SetPressed(HoverBrush);
	Button->SetStyle(ButtonStyle);
	URootUIStyle::ClearButtonPadding(*Button);

	// 네모의 왼쪽 끝을 위의 글과 맞춤
	UVerticalBoxSlot* ButtonSlot = Column->AddChildToVerticalBox(Button);
	ButtonSlot->SetHorizontalAlignment(HAlign_Left);
	ButtonSlot->SetPadding(FMargin(-6.0f, 14.0f, 0.0f, 0.0f));
}

void URootSavesWidget::ToggleSkipIntro()
{
	bSkipIntro = !bSkipIntro;
	SkipIntroMark->SetVisibility(bSkipIntro ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Hidden);

	// 키보드가 이 버튼에 남으면 엔터가 시작 대신 네모를 누름
	NameField->SetKeyboardFocus();
}

UHorizontalBox* URootSavesWidget::AddButtonLine()
{
	UHorizontalBox* Line = WidgetTree->ConstructWidget<UHorizontalBox>();
	UVerticalBoxSlot* LineSlot = Column->AddChildToVerticalBox(Line);
	LineSlot->SetHorizontalAlignment(HAlign_Right);
	LineSlot->SetPadding(FMargin(0.0f, 30.0f, 0.0f, 0.0f));
	Line->AddChildToHorizontalBox(URootButton::Create(*WidgetTree, LOCTEXT("Back", "돌아가기"), 18, [Back = BackAction]() { Back(); }));
	return Line;
}

UTextBlock* URootSavesWidget::AddNote(const FText& Text)
{
	UTextBlock* Note = URootUIStyle::CreateText(*WidgetTree, Text, 16);
	Note->SetColorAndOpacity(FSlateColor(RootSavesNoteColor));
	Column->AddChildToVerticalBox(Note)->SetPadding(FMargin(0.0f, 12.0f, 0.0f, 0.0f));
	return Note;
}

void URootSavesWidget::FocusLater(UWidget& Target)
{
	// 방금 만든 위젯은 화면에 놓인 뒤에야 키보드를 받을 수 있음
	GetWorld()->GetTimerManager().SetTimerForNextTick(FTimerDelegate::CreateWeakLambda(&Target, [&Target]()
	{
		Target.SetKeyboardFocus();
	}));
}

void URootSavesWidget::StartInDark(TFunction<void(ARootPlayerController&)> Start)
{
	URootScreenTransition::Play(*this, [WeakThis = TWeakObjectPtr<URootSavesWidget>(this), Start = MoveTemp(Start)]()
	{
		ARootPlayerController* PlayerController = WeakThis.IsValid() ? Cast<ARootPlayerController>(WeakThis->GetOwningPlayer()) : nullptr;
		if (PlayerController)
		{
			WeakThis->RemoveFromParent();
			Start(*PlayerController);
		}
	}, RootSavesBrightenTime);
}

void URootSavesWidget::Close()
{
	const TFunction<void()> Closed = OnClosed;
	if (Closed)
	{
		Closed();
	}
}

TArray<UTexture2D*> URootSavesWidget::TakePortraits(const TArray<FRootSaveSummary>& Saves) const
{
	TArray<UTexture2D*> Portraits;
	Portraits.SetNumZeroed(Saves.Num());

	ACharacter* Character = Cast<ACharacter>(GetOwningPlayerPawn());
	const ARootPlayerState* RootPlayerState = GetOwningPlayerState<ARootPlayerState>();
	ARootPortraitStudio* Studio = Character && RootPlayerState ? GetWorld()->SpawnActor<ARootPortraitStudio>() : nullptr;
	if (!Studio)
	{
		return Portraits;
	}

	for (int32 Index = 0; Index < Saves.Num(); ++Index)
	{
		Portraits[Index] = Studio->Take(*Character, Saves[Index].Appearance);
	}
	Studio->Destroy();

	if (URootAppearanceComponent* Look = Character->FindComponentByClass<URootAppearanceComponent>())
	{
		Look->Apply(RootPlayerState->GetAppearance());
	}
	return Portraits;
}

FText URootSavesWidget::DescribeRecord(const FRootSaveSummary& Save)
{
	if (Save.SavedAt.GetTicks() == 0)
	{
		return FText::GetEmpty();
	}

	const int32 TotalMinutes = FMath::FloorToInt32(Save.PlaySeconds / 60.0);
	const int32 Hours = TotalMinutes / 60;
	const FText Minutes = FText::AsNumber(TotalMinutes % 60);
	const FText PlayTime = Hours > 0
		? FText::Format(LOCTEXT("PlayHours", "플레이 {0}시간 {1}분"), FText::AsNumber(Hours), Minutes)
		: FText::Format(LOCTEXT("PlayMinutes", "플레이 {0}분"), Minutes);

	const FDateTime Local = Save.SavedAt + (FDateTime::Now() - FDateTime::UtcNow());
	return FText::Format(LOCTEXT("Record", "{0}, 마지막 저장 {1}월 {2}일 {3} {4}:{5}"),
		PlayTime,
		FText::AsNumber(Local.GetMonth()),
		FText::AsNumber(Local.GetDay()),
		Local.IsMorning() ? LOCTEXT("Morning", "오전") : LOCTEXT("Afternoon", "오후"),
		FText::AsNumber(Local.GetHour12()),
		FText::FromString(FString::Printf(TEXT("%02d"), Local.GetMinute())));
}

void URootSavesWidget::HandleNameChanged(const FText& Text)
{
	// 한글을 조합하는 중에 글을 자르면 글자가 깨지므로 고치지 않고 알리기만 함
	const bool bTooLong = IsNameTooLong();
	NameNote->SetVisibility(bTooLong ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	NameButton->SetIsEnabled(!bTooLong);
}

void URootSavesWidget::HandleNameCommitted(const FText& Text, ETextCommit::Type CommitMethod)
{
	if (CommitMethod == ETextCommit::OnEnter)
	{
		ConfirmName();
	}
}

void URootSavesWidget::ConfirmName()
{
	if (NameField && !IsNameTooLong())
	{
		// 동작이 창의 내용을 바꾸므로 이름과 동작을 먼저 복사
		const FString FarmName = NameField->GetText().ToString().TrimStartAndEnd();
		const TFunction<void(const FString&)> Action = NameAction;
		Action(FarmName);
	}
}

bool URootSavesWidget::IsNameTooLong() const
{
	return NameField && NameField->GetText().ToString().TrimStartAndEnd().Len() > URootSaveSlots::MaxNameLength;
}

#undef LOCTEXT_NAMESPACE
