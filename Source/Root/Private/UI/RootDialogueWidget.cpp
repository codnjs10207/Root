#include "UI/RootDialogueWidget.h"

#include "Audio/RootAudioSubsystem.h"
#include "Blueprint/WidgetTree.h"
#include "Components/AudioComponent.h"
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
#include "Core/RootKeys.h"
#include "Core/RootPlayerState.h"
#include "Dungeon/RootTitan.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "Fonts/FontMeasure.h"
#include "Framework/Application/SlateApplication.h"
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
#include "UI/RootUIMotion.h"
#include "UI/RootUIStyle.h"
#include "UObject/ConstructorHelpers.h"

#define LOCTEXT_NAMESPACE "RootDialogueWidget"

namespace
{
	const FVector2D RootSpeechSize(1240.0, 260.0);
	const FVector2D RootSpeechFaceSize(304.0, 342.0);
	constexpr float RootSpeechBottom = 40.0f;

	// 얼굴이 차지하는 왼쪽 자리만큼 글을 오른쪽으로 밀어 둠
	constexpr float RootSpeechTextLeft = 300.0f;
	constexpr int32 RootGiftBagColumns = 10;

	// 주민이 아닌 설명글을 1초에 찍는 글자 수
	constexpr float RootNarrationSpeed = 32.0f;

	// 쉼표와 문장 끝에서 쉬는 시간
	constexpr float RootCommaPause = 0.1f;
	constexpr float RootSentencePause = 0.2f;

	// 점프 키를 누르고 있을 때 말을 넘기는 간격
	constexpr double RootSkipInterval = 0.15;

	// 넘길 때 말소리가 툭 끊기는 잡음이 나지 않을 만큼만 줄이는 시간
	constexpr float RootVoiceFadeTime = 0.03f;

	// 말의 높낮이(반음). 같은 글자는 늘 같은 높이로 말함
	constexpr float RootVoiceSteps[] = { -5.0f, -3.0f, 0.0f, 2.0f, 4.0f };

	// 물음표로 끝나는 말은 마지막 몇 글자를 올려서 말함
	constexpr int32 RootQuestionLetters = 3;

	// 영어는 같은 말도 글자가 두 배쯤 많아서 그만큼 빨리 찍어야 말하는 시간이 비슷해짐
	constexpr float RootLatinSpeed = 2.0f;
	constexpr int32 RootLatinQuestionLetters = 8;
	constexpr float RootQuestionRise = 3.0f;

	constexpr TCHAR RootHangulFirst = 0xAC00;
	constexpr TCHAR RootHangulLast = 0xD7A3;

	bool IsHangul(TCHAR Letter)
	{
		return Letter >= RootHangulFirst && Letter <= RootHangulLast;
	}

	bool HasHangul(const FString& Text)
	{
		for (const TCHAR Letter : Text)
		{
			if (IsHangul(Letter))
			{
				return true;
			}
		}
		return false;
	}

	bool IsLatinVowel(TCHAR Letter)
	{
		return Letter != 0 && FCString::Strchr(TEXT("aeiouyAEIOUY"), Letter) != nullptr;
	}

	// 소리를 내기 시작할 자리. 한글은 모든 글자, 영어는 이어진 모음의 첫 글자
	bool StartsSyllable(const FString& Text, int32 Index)
	{
		return IsHangul(Text[Index]) || (IsLatinVowel(Text[Index]) && (Index == 0 || !IsLatinVowel(Text[Index - 1])));
	}

	// 글자의 모음에 맞는 입 모양. 0은 아, 1은 오, 2는 이
	int32 GetMouthShape(TCHAR Letter)
	{
		if (!IsHangul(Letter))
		{
			const TCHAR Vowel = FChar::ToLower(Letter);
			return Vowel == TEXT('a') ? 0 : Vowel == TEXT('o') || Vowel == TEXT('u') ? 1 : 2;
		}

		constexpr int32 FinalCount = 28;
		constexpr int32 VowelCount = 21;
		constexpr int32 Shapes[VowelCount] = { 0, 2, 0, 2, 0, 2, 0, 2, 1, 0, 2, 2, 1, 1, 0, 2, 2, 1, 1, 2, 2 };
		return Shapes[(Letter - RootHangulFirst) / FinalCount % VowelCount];
	}

	// 문장 부호 뒤에서 쉬는 시간. "..."처럼 이어지면 마지막에만 쉼
	float GetPause(const FString& Text, int32 Index)
	{
		if (Text[Index] == TEXT(','))
		{
			return RootCommaPause;
		}
		const bool bSentenceEnd = Text[Index] == TEXT('.') || Text[Index] == TEXT('!') || Text[Index] == TEXT('?');
		return bSentenceEnd && Text.IsValidIndex(Index + 1) && FChar::IsWhitespace(Text[Index + 1]) ? RootSentencePause : 0.0f;
	}

	// 화면 배율에 따라 글자 폭이 조금 달라지므로 남겨 두는 폭
	constexpr float RootTypingWrapMargin = 12.0f;

	constexpr int32 RootHeartImageCount = 7;
	constexpr float RootHeartLife = 1.25f;
	constexpr float RootHeartInterval = 0.09f;
	constexpr double RootHeartRise = 180.0;
	constexpr float RootHeartSize = 48.0f;

	// 하트가 떠오르기 시작하는 자리. 화면의 아래쪽 가운데가 기준
	const FVector2D RootHeartStart(-465.0, -330.0);
	constexpr double RootHeartOffsets[RootHeartImageCount] = { -117.0, 30.0, 105.0, -54.0, 72.0, -12.0, 138.0 };

	// 낱말 단위로 줄을 나눔
	FString WrapSpeech(const FString& Source, const FSlateFontInfo& Font, float MaxWidth)
	{
		const TSharedRef<FSlateFontMeasure> Measure = FSlateApplication::Get().GetRenderer()->GetFontMeasureService();
		TArray<FString> Paragraphs;
		Source.Replace(TEXT("\r"), TEXT("")).ParseIntoArray(Paragraphs, TEXT("\n"), false);

		TArray<FString> Result;
		for (const FString& Paragraph : Paragraphs)
		{
			TArray<FString> Words;
			Paragraph.ParseIntoArray(Words, TEXT(" "), false);
			FString Current;
			for (const FString& Word : Words)
			{
				const FString Candidate = Current.IsEmpty() ? Word : Current + TEXT(" ") + Word;
				if (!Current.IsEmpty() && Measure->Measure(Candidate, Font).X > MaxWidth)
				{
					Result.Add(Current);
					Current = Word;
				}
				else
				{
					Current = Candidate;
				}
			}
			Result.Add(Current);
		}
		return FString::Join(Result, TEXT("\n"));
	}

	void PlaceAtBottom(UCanvasPanel& Canvas, UWidget& Widget, const FVector2D& Position, const FVector2D& Size)
	{
		UCanvasPanelSlot* CanvasSlot = Canvas.AddChildToCanvas(&Widget);
		CanvasSlot->SetAnchors(FAnchors(0.5f, 1.0f));
		CanvasSlot->SetAlignment(FVector2D(0.5, 1.0));
		CanvasSlot->SetPosition(Position);
		CanvasSlot->SetSize(Size);
	}
}

URootDialogueWidget::URootDialogueWidget(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	static ConstructorHelpers::FObjectFinder<UTexture2D> HeartFinder(TEXT("/Game/Root/Art/Icons/T_Icon_Heart"));
	HeartTexture = HeartFinder.Object;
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

	for (int32 Index = 0; Index < RootHeartImageCount; ++Index)
	{
		UImage* Heart = URootUIStyle::CreateImage(*WidgetTree, HeartTexture, RootHeartSize);
		Heart->SetVisibility(ESlateVisibility::Collapsed);
		UCanvasPanelSlot* HeartSlot = Canvas->AddChildToCanvas(Heart);
		HeartSlot->SetAnchors(FAnchors(0.5f, 1.0f));
		HeartSlot->SetAlignment(FVector2D(0.5, 0.5));
		HeartSlot->SetPosition(RootHeartStart + FVector2D(RootHeartOffsets[Index], (Index % 3) * -18.0));
		HeartSlot->SetAutoSize(true);
		HeartImages.Add(Heart);
	}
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

	NextText = URootUIStyle::CreateText(*WidgetTree, FRootKeys::Describe(LOCTEXT("Next", "{Jump}  다음")), 17);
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
	StopVoice();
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

void URootDialogueWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	UpdateTyping(InDeltaTime);
	UpdateHearts(InDeltaTime);
}

void URootDialogueWidget::StartTyping(const FText& Text, bool bVoice)
{
	StopVoice();
	const FMargin WindowPadding = SpeechWindow->GetPadding();
	const float LineWidth = RootSpeechSize.X - WindowPadding.Left - WindowPadding.Right - RootTypingWrapMargin;
	FullLine = Text;
	TypingLine = WrapSpeech(Text.ToString(), LineText->GetFont(), LineWidth);
	TypedCount = 0;
	TypingDelay = 0.0f;
	SyllableCount = 0;
	bTypingHangul = HasHangul(TypingLine);
	bTypingVoice = bVoice;
	LineText->SetText(FText::GetEmpty());
	NextText->SetRenderOpacity(IsTyping() ? 0.0f : 1.0f);
}

void URootDialogueWidget::FinishTyping()
{
	TypedCount = TypingLine.Len();
	LineText->SetText(FullLine);
	NextText->SetRenderOpacity(1.0f);
}

void URootDialogueWidget::UpdateTyping(float DeltaTime)
{
	if (!IsTyping())
	{
		return;
	}

	const URootResidentData* Data = GetData();
	const float LetterSpeed = bTypingVoice && Data ? FMath::Max(Data->TalkSpeed, 1.0f) : RootNarrationSpeed;
	const float LetterTime = 1.0f / (bTypingHangul ? LetterSpeed : LetterSpeed * RootLatinSpeed);
	int32 NewCount = TypedCount;
	int32 SpokenIndex = INDEX_NONE;
	TypingDelay -= DeltaTime;
	while (TypingDelay <= 0.0f && NewCount < TypingLine.Len())
	{
		// 낱말의 첫소리부터 하나 걸러 소리를 내면 낱말이 또박또박 끊어져 들림
		const TCHAR Letter = TypingLine[NewCount];
		if (!IsHangul(Letter) && !FChar::IsAlpha(Letter) && Letter != TEXT('\''))
		{
			SyllableCount = 0;
		}
		else if (StartsSyllable(TypingLine, NewCount) && SyllableCount++ % 2 == 0)
		{
			SpokenIndex = NewCount;
		}
		TypingDelay += LetterTime + GetPause(TypingLine, NewCount);
		++NewCount;
	}

	if (NewCount != TypedCount)
	{
		TypedCount = NewCount;
		LineText->SetText(FText::FromString(TypingLine.Left(TypedCount)));
	}
	if (SpokenIndex != INDEX_NONE && bTypingVoice)
	{
		Speak(SpokenIndex);
	}
	if (!IsTyping())
	{
		FinishTyping();
	}
}

void URootDialogueWidget::Speak(int32 LetterIndex)
{
	const URootResidentData* Data = GetData();
	if (!Data || Data->VoiceSounds.IsEmpty())
	{
		return;
	}

	// 영어는 모음이 몇 개뿐이라 바로 앞 글자까지 더해야 높낮이가 고루 바뀜
	const TCHAR Letter = TypingLine[LetterIndex];
	const int32 Pitch = IsHangul(Letter) ? Letter - RootHangulFirst : Letter + (LetterIndex > 0 ? TypingLine[LetterIndex - 1] : 0);
	float Semitones = RootVoiceSteps[Pitch * 7 % UE_ARRAY_COUNT(RootVoiceSteps)] * Data->VoiceMelody;
	const int32 QuestionLetters = bTypingHangul ? RootQuestionLetters : RootLatinQuestionLetters;
	if (TypedCount > TypingLine.Len() - QuestionLetters && TypingLine.EndsWith(TEXT("?")))
	{
		Semitones += RootQuestionRise;
	}
	USoundBase* Voice = Data->VoiceSounds[GetMouthShape(Letter) % Data->VoiceSounds.Num()];
	Voices.RemoveAll([](const TWeakObjectPtr<UAudioComponent>& Playing) { return !Playing.IsValid() || !Playing->IsPlaying(); });
	if (UAudioComponent* Playing = URootAudioSubsystem::PlayVoice(this, Voice, FMath::Pow(2.0f, Semitones / 12.0f)))
	{
		Voices.Add(Playing);
	}
}

void URootDialogueWidget::StopVoice()
{
	for (const TWeakObjectPtr<UAudioComponent>& Playing : Voices)
	{
		if (Playing.IsValid())
		{
			Playing->FadeOut(RootVoiceFadeTime, 0.0f);
		}
	}
	Voices.Reset();
}

void URootDialogueWidget::ShowHearts(int32 Count)
{
	HeartTime = 0.0f;
	HeartCount = FMath::Min(Count, HeartImages.Num());
	URootAudioSubsystem::Play(this, ERootSound::Heart, 0.8f);
	URootUIMotion::Play(*FaceImage, ERootMotion::Pop, 0.03f);
}

void URootDialogueWidget::UpdateHearts(float DeltaTime)
{
	if (HeartTime < 0.0f)
	{
		return;
	}

	HeartTime += DeltaTime;
	bool bAnyVisible = false;
	for (int32 Index = 0; Index < HeartImages.Num(); ++Index)
	{
		UImage& Heart = *HeartImages[Index];
		const float Progress = (HeartTime - Index * RootHeartInterval) / RootHeartLife;
		bAnyVisible |= Index < HeartCount && Progress < 1.0f;
		if (Index >= HeartCount || Progress <= 0.0f || Progress >= 1.0f || !HeartTexture)
		{
			Heart.SetVisibility(ESlateVisibility::Collapsed);
			continue;
		}

		const float Rise = 1.0f - FMath::Cube(1.0f - Progress);
		const float Size = (0.8f + 0.4f * (Index % 3)) * FMath::Min(Progress * 5.0f, 1.0f);
		Heart.SetRenderTranslation(FVector2D(10.0f * FMath::Sin(Progress * 6.0f + Index), -RootHeartRise * Rise));
		Heart.SetRenderScale(FVector2D(FMath::Max(Size, 0.01f)));
		Heart.SetRenderOpacity(FMath::Min((1.0f - Progress) * 2.5f, 1.0f));
		Heart.SetVisibility(ESlateVisibility::HitTestInvisible);
	}
	if (!bAnyVisible)
	{
		HeartTime = -1.0f;
	}
}

void URootDialogueWidget::SetMode(EMode NewMode)
{
	const bool bWasGift = Mode == EMode::Gift;
	Mode = NewMode;
	const bool bGift = Mode == EMode::Gift;
	if (bGift != bWasGift)
	{
		// 앞의 판이 사라지는 동안 다음 판이 겹쳐서 나타남
		URootUIMotion::Show(*SpeechPanel, !bGift, ESlateVisibility::SelfHitTestInvisible);
		URootUIMotion::Show(*GiftPanel, bGift, ESlateVisibility::Visible);
	}
	else
	{
		SpeechPanel->SetVisibility(bGift ? ESlateVisibility::Collapsed : ESlateVisibility::SelfHitTestInvisible);
		GiftPanel->SetVisibility(bGift ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
	}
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
	FinishTyping();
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
	StartTyping(Line.Text, !Line.bNarration);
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
	if (Change > 0)
	{
		ShowHearts(3);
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

void URootDialogueWidget::Advance()
{
	if (IsTyping())
	{
		StopVoice();
		FinishTyping();
	}
	else if (!IsChoosing())
	{
		NextLine();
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
		Advance();
		return true;
	}
	return Mode == EMode::Gift;
}

void URootDialogueWidget::HandleConfirmKey()
{
	if (Mode == EMode::Lines)
	{
		Advance();
	}
	else if (Mode == EMode::Gift)
	{
		ConfirmGift();
	}
}

void URootDialogueWidget::HandleSkipKey(bool bRepeat)
{
	const double Now = FPlatformTime::Seconds();
	if (Mode != EMode::Lines || (bRepeat && Now - LastSkipTime < RootSkipInterval))
	{
		return;
	}

	LastSkipTime = Now;
	Advance();
	if (bRepeat && Mode == EMode::Lines && IsTyping())
	{
		// 새 말을 바로 끝까지 보여 줘서 말소리가 시작되지 않음
		FinishTyping();
	}
}

FReply URootDialogueWidget::NativeOnPreviewKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent)
{
	if (InKeyEvent.GetKey() == EKeys::Enter)
	{
		HandleConfirmKey();
		return FReply::Handled();
	}
	if (InKeyEvent.GetKey() == EKeys::SpaceBar || InKeyEvent.GetKey() == FRootKeys::Get(ERootKey::Jump))
	{
		// 초점이 있는 버튼이 스페이스바로 눌리지 않게 늘 여기서 끝냄
		HandleSkipKey(InKeyEvent.IsRepeat());
		return FReply::Handled();
	}
	return Super::NativeOnPreviewKeyDown(InGeometry, InKeyEvent);
}

FReply URootDialogueWidget::NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	const bool bCanAdvance = Mode == EMode::Lines && (IsTyping() || !IsChoosing());
	if (bCanAdvance && InMouseEvent.GetEffectingButton() == EKeys::LeftMouseButton)
	{
		HandleConfirmKey();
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
	const int32 OldCount = GetVisitor()->GetInventory()->GetItemCount(Gift);
	const TArray<FRootTalkLine> Reaction = Affinity->Give(*Data, *Gift, *GetVisitor(), Taste);
	if (Resident.IsValid() && Taste <= ERootGiftTaste::Like)
	{
		Resident->PlayGesture(Data->HappyAnimation);
	}
	StartLines(Reaction);

	// 건네지 못했으면 가방에 그대로 남음
	if (Taste <= ERootGiftTaste::Like && GetVisitor()->GetInventory()->GetItemCount(Gift) < OldCount)
	{
		ShowHearts(HeartImages.Num());
	}
}

#undef LOCTEXT_NAMESPACE
