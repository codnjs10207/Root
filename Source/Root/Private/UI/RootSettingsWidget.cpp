#include "UI/RootSettingsWidget.h"

#include "Audio/RootAudioSubsystem.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/Image.h"
#include "Components/Overlay.h"
#include "Components/OverlaySlot.h"
#include "Components/ProgressBar.h"
#include "Components/ScrollBox.h"
#include "Components/SizeBox.h"
#include "Components/Slider.h"
#include "Components/Spacer.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Components/WidgetSwitcher.h"
#include "Core/RootUserSettings.h"
#include "Engine/World.h"
#include "UI/RootButton.h"
#include "UI/RootHelpWidget.h"
#include "UI/RootUIStyle.h"

#define LOCTEXT_NAMESPACE "RootSettingsWidget"

namespace
{
	const FVector2D RootSettingsSize(1080.0, 740.0);
	constexpr float RootTabColumnWidth = 190.0f;
	constexpr float RootSliderWidth = 370.0f;
	constexpr float RootValueWidth = 64.0f;
	constexpr float RootKeyWidth = 170.0f;
	const FLinearColor RootDividerColor = FLinearColor::FromSRGBColor(FColor(120, 86, 44));
	const FLinearColor RootSettingsNoteColor = FLinearColor::FromSRGBColor(FColor(190, 172, 140));

	// 슬라이더의 양 끝에 해당하는 마우스 감도
	constexpr float RootMinSensitivity = 0.2f;
	constexpr float RootMaxSensitivity = 2.0f;

	constexpr EWindowMode::Type RootWindowModes[] = { EWindowMode::Windowed, EWindowMode::WindowedFullscreen, EWindowMode::Fullscreen };

	// 화면 품질 버튼에 해당하는 엔진의 단계. 3이 Epic
	constexpr int32 RootQualityLevels[] = { 0, 1, 2, 3 };

	// 0이면 제한하지 않음
	constexpr float RootFrameLimits[] = { 30.0f, 60.0f, 120.0f, 0.0f };

	UHorizontalBox* AddRow(UWidgetTree& WidgetTree, UVerticalBox& Column, const FText& Name)
	{
		UHorizontalBox* Row = WidgetTree.ConstructWidget<UHorizontalBox>();
		Column.AddChildToVerticalBox(Row)->SetPadding(FMargin(0.0f, 9.0f));

		UHorizontalBoxSlot* NameSlot = Row->AddChildToHorizontalBox(URootUIStyle::CreateText(WidgetTree, Name, 20));
		NameSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
		NameSlot->SetVerticalAlignment(VAlign_Center);
		return Row;
	}
}

void URootSettingsWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	UCanvasPanel* Canvas = WidgetTree->ConstructWidget<UCanvasPanel>();
	WidgetTree->RootWidget = Canvas;

	UVerticalBox* Column = WidgetTree->ConstructWidget<UVerticalBox>();
	USizeBox* Box = WidgetTree->ConstructWidget<USizeBox>();
	Box->SetWidthOverride(RootSettingsSize.X);
	Box->SetHeightOverride(RootSettingsSize.Y);
	Box->SetContent(Column);
	UCanvasPanelSlot* WindowSlot = Canvas->AddChildToCanvas(URootUIStyle::CreateWindow(*WidgetTree, *Box));
	WindowSlot->SetAnchors(FAnchors(0.5f, 0.5f));
	WindowSlot->SetAlignment(FVector2D(0.5, 0.5));
	WindowSlot->SetPosition(FVector2D::ZeroVector);
	WindowSlot->SetAutoSize(true);

	UHorizontalBox* TitleRow = WidgetTree->ConstructWidget<UHorizontalBox>();
	Column->AddChildToVerticalBox(TitleRow)->SetPadding(FMargin(0.0f, 0.0f, 0.0f, 20.0f));
	UTextBlock* Title = URootUIStyle::CreateText(*WidgetTree, LOCTEXT("Title", "설정"), 30);
	URootUIStyle::ApplyTitle(*Title);
	UHorizontalBoxSlot* TitleSlot = TitleRow->AddChildToHorizontalBox(Title);
	TitleSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
	TitleSlot->SetVerticalAlignment(VAlign_Center);
	TitleRow->AddChildToHorizontalBox(URootButton::Create(*WidgetTree, LOCTEXT("Close", "닫기"), 18, [this]()
	{
		if (OnClosed)
		{
			OnClosed();
		}
	}));

	UHorizontalBox* Body = WidgetTree->ConstructWidget<UHorizontalBox>();
	Column->AddChildToVerticalBox(Body)->SetSize(FSlateChildSize(ESlateSizeRule::Fill));

	USizeBox* TabBox = WidgetTree->ConstructWidget<USizeBox>();
	TabBox->SetWidthOverride(RootTabColumnWidth);
	UVerticalBox* TabColumn = WidgetTree->ConstructWidget<UVerticalBox>();
	TabBox->SetContent(TabColumn);
	Body->AddChildToHorizontalBox(TabBox);

	UImage* Divider = WidgetTree->ConstructWidget<UImage>();
	Divider->SetColorAndOpacity(RootDividerColor);
	URootUIStyle::SetImageSize(*Divider, FVector2D(2.0, 2.0));
	Body->AddChildToHorizontalBox(Divider)->SetPadding(FMargin(26.0f, 0.0f));

	Pages = WidgetTree->ConstructWidget<UWidgetSwitcher>();
	Body->AddChildToHorizontalBox(Pages)->SetSize(FSlateChildSize(ESlateSizeRule::Fill));

	CreateSoundTab(*AddTab(*TabColumn, LOCTEXT("SoundTab", "소리")));
	CreateScreenTab(*AddTab(*TabColumn, LOCTEXT("ScreenTab", "화면")));
	CreateControlTab(*AddTab(*TabColumn, LOCTEXT("ControlTab", "조작")));
	CreateGameTab(*AddTab(*TabColumn, LOCTEXT("GameTab", "게임")));
	AddTab(*TabColumn, LOCTEXT("HelpTab", "도움말"))->AddChildToVerticalBox(
		CreateWidget<URootHelpWidget>(this, URootHelpWidget::StaticClass()));

	TabColumn->AddChildToVerticalBox(WidgetTree->ConstructWidget<USpacer>())->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
	TabColumn->AddChildToVerticalBox(URootButton::Create(*WidgetTree, LOCTEXT("Defaults", "기본값으로"), 16, [this]()
	{
		URootUserSettings::Get().ResetGameSettings();
		URootUserSettings::Get().Commit();
		ApplyVolume();
		Refresh();
	}));
	ShowTab(0);
}

UVerticalBox* URootSettingsWidget::AddTab(UVerticalBox& TabColumn, const FText& Name)
{
	const int32 TabIndex = TabButtons.Num();
	URootButton* Button = URootButton::Create(*WidgetTree, Name, 20, [this, TabIndex]() { ShowTab(TabIndex); });
	TabColumn.AddChildToVerticalBox(Button)->SetPadding(FMargin(0.0f, 0.0f, 0.0f, 12.0f));
	TabButtons.Add(Button);

	UVerticalBox* Column = WidgetTree->ConstructWidget<UVerticalBox>();
	UScrollBox* Scroll = WidgetTree->ConstructWidget<UScrollBox>();
	Scroll->AddChild(Column);
	Pages->AddChild(Scroll);
	return Column;
}

void URootSettingsWidget::ShowTab(int32 TabIndex)
{
	Pages->SetActiveWidgetIndex(TabIndex);
	for (int32 Index = 0; Index < TabButtons.Num(); ++Index)
	{
		TabButtons[Index]->SetSelected(Index == TabIndex);
	}
}

void URootSettingsWidget::CreateSoundTab(UVerticalBox& Column)
{
	URootUserSettings& Settings = URootUserSettings::Get();
	AddHeader(Column, LOCTEXT("VolumeHeader", "소리 크기"));
	AddVolume(Column, LOCTEXT("Master", "전체 소리"), Settings.MasterVolume);
	AddVolume(Column, LOCTEXT("Music", "배경음"), Settings.MusicVolume);
	AddVolume(Column, LOCTEXT("Effect", "효과음"), Settings.EffectVolume);
	AddVolume(Column, LOCTEXT("Ambient", "환경음 (천둥, 거신의 발소리)"), Settings.AmbientVolume);
	AddVolume(Column, LOCTEXT("Interface", "버튼과 창 소리"), Settings.InterfaceVolume);

	AddHeader(Column, LOCTEXT("ListenHeader", "듣기"));
	AddSwitch(Column, LOCTEXT("DialogueVoice", "대사 소리"), Settings.bDialogueVoice);
	AddSwitch(Column, LOCTEXT("MuteInBackground", "다른 창을 볼 때 소리 끄기"), Settings.bMuteInBackground);
	AddNote(Column, LOCTEXT("SoundNote", "소리는 움직이는 동안 바로 바뀌고, 창을 닫으면 저장됩니다"));
}

void URootSettingsWidget::CreateScreenTab(UVerticalBox& Column)
{
	URootUserSettings& Settings = URootUserSettings::Get();
	AddHeader(Column, LOCTEXT("WindowHeader", "창"));
	AddChoices(Column, LOCTEXT("WindowMode", "창 모드"),
		{ LOCTEXT("Windowed", "창"), LOCTEXT("Borderless", "테두리 없음"), LOCTEXT("Fullscreen", "전체 화면") },
		[]() { return MakeArrayView(RootWindowModes).Find(URootUserSettings::Get().GetFullscreenMode()); },
		[](int32 Index) { URootUserSettings::Get().SetFullscreenMode(RootWindowModes[Index]); });

	AddHeader(Column, LOCTEXT("PictureHeader", "그림"));
	AddChoices(Column, LOCTEXT("Quality", "화면 품질"),
		{ LOCTEXT("Low", "낮음"), LOCTEXT("Medium", "중간"), LOCTEXT("High", "높음"), LOCTEXT("Best", "최고") },
		// 항목마다 단계가 다르면 가장 낮은 단계로, 3보다 높으면 최고로 표시
		[]() { return FMath::Clamp(URootUserSettings::Get().ScalabilityQuality.GetMinQualityLevel(), 0, 3); },
		[](int32 Index) { URootUserSettings::Get().SetOverallScalabilityLevel(RootQualityLevels[Index]); });
	AddChoices(Column, LOCTEXT("FrameLimit", "초당 화면 수"),
		{ LOCTEXT("Frame30", "30"), LOCTEXT("Frame60", "60"), LOCTEXT("Frame120", "120"), LOCTEXT("FrameFree", "제한 없음") },
		[]() { return MakeArrayView(RootFrameLimits).Find(URootUserSettings::Get().GetFrameRateLimit()); },
		[](int32 Index) { URootUserSettings::Get().SetFrameRateLimit(RootFrameLimits[Index]); });
	AddChoices(Column, LOCTEXT("VSync", "수직 동기화"), { LOCTEXT("Off", "끔"), LOCTEXT("On", "켬") },
		[]() { return URootUserSettings::Get().IsVSyncEnabled() ? 1 : 0; },
		[](int32 Index) { URootUserSettings::Get().SetVSyncEnabled(Index == 1); });
	AddSwitch(Column, LOCTEXT("Shake", "화면 흔들림"), Settings.bCameraShake);
	AddNote(Column, LOCTEXT("ScreenNote", "에디터 안에서는 창 모드와 품질이 저장만 되고 바뀌지 않습니다"));
}

void URootSettingsWidget::CreateControlTab(UVerticalBox& Column)
{
	URootUserSettings& Settings = URootUserSettings::Get();
	AddHeader(Column, LOCTEXT("MouseHeader", "마우스"));
	AddSlider(Column, LOCTEXT("Mouse", "마우스 감도"),
		[]() { return FMath::GetRangePct(RootMinSensitivity, RootMaxSensitivity, URootUserSettings::Get().MouseSensitivity); },
		[](float Value) { URootUserSettings::Get().MouseSensitivity = FMath::Lerp(RootMinSensitivity, RootMaxSensitivity, Value); },
		[]()
		{
			FNumberFormattingOptions Format;
			Format.SetMinimumFractionalDigits(1);
			Format.SetMaximumFractionalDigits(1);
			return FText::AsNumber(URootUserSettings::Get().MouseSensitivity, &Format);
		});
	AddSwitch(Column, LOCTEXT("Invert", "위아래 반전"), Settings.bInvertLook);

	AddHeader(Column, LOCTEXT("KeyHeader", "키"));
	AddKeyRow(Column, INVTEXT("WASD"), LOCTEXT("MoveKey", "걷기"));
	AddKeyRow(Column, LOCTEXT("SpaceShift", "Space, Shift"), LOCTEXT("JumpKey", "점프, 대시"));
	AddKeyRow(Column, LOCTEXT("MouseButtons", "왼쪽, 오른쪽 클릭"), LOCTEXT("AttackKey", "공격, 방패"));
	AddKeyRow(Column, INVTEXT("1 ~ 4"), LOCTEXT("WeaponKey", "무기 퀵슬롯 고르기"));
	AddKeyRow(Column, INVTEXT("E"), LOCTEXT("InteractKey", "상호작용"));
	AddKeyRow(Column, INVTEXT("Space"), LOCTEXT("TalkKey", "대사 넘기기 (꾹 누르면 계속)"));
	AddKeyRow(Column, INVTEXT("R, Q"), LOCTEXT("ItemKey", "씨앗 바꾸기, 소모품 쓰기"));
	AddKeyRow(Column, INVTEXT("I, K, B"), LOCTEXT("WindowKey", "가방, 스킬, 건축"));
	AddKeyRow(Column, INVTEXT("J, P"), LOCTEXT("JournalKey", "퀘스트 일지, 펫 부르기"));
	AddKeyRow(Column, INVTEXT("M, N"), LOCTEXT("MapKey", "큰 지도, 미니맵"));
	AddKeyRow(Column, INVTEXT("H, ESC"), LOCTEXT("MenuKey", "조작 표시, 닫기와 메뉴"));
}

void URootSettingsWidget::CreateGameTab(UVerticalBox& Column)
{
	URootUserSettings& Settings = URootUserSettings::Get();
	AddHeader(Column, LOCTEXT("DisplayHeader", "화면에 보이는 것"));
	AddSwitch(Column, LOCTEXT("Minimap", "미니맵 (N)"), Settings.bShowMinimap);
	AddNote(Column, LOCTEXT("GameNote", "진행은 잠을 자거나 자정이 지날 때 자동으로 저장됩니다"));
}

void URootSettingsWidget::NativeConstruct()
{
	Super::NativeConstruct();

	Refresh();
}

void URootSettingsWidget::NativeDestruct()
{
	// 슬라이더를 끄는 동안에는 저장하지 않으므로 창을 닫을 때 한 번 저장
	URootUserSettings::Get().SaveSettings();

	Super::NativeDestruct();
}

void URootSettingsWidget::AddHeader(UVerticalBox& Column, const FText& Text)
{
	UTextBlock* Header = URootUIStyle::CreateText(*WidgetTree, Text, 20);
	URootUIStyle::ApplyTitle(*Header);
	const float TopGap = Column.GetChildrenCount() > 0 ? 24.0f : 4.0f;
	Column.AddChildToVerticalBox(Header)->SetPadding(FMargin(0.0f, TopGap, 0.0f, 6.0f));
}

void URootSettingsWidget::AddNote(UVerticalBox& Column, const FText& Text)
{
	UTextBlock* Note = URootUIStyle::CreateText(*WidgetTree, Text, 15);
	Note->SetColorAndOpacity(FSlateColor(RootSettingsNoteColor));
	Column.AddChildToVerticalBox(Note)->SetPadding(FMargin(0.0f, 20.0f, 0.0f, 0.0f));
}

void URootSettingsWidget::AddKeyRow(UVerticalBox& Column, const FText& Key, const FText& Text)
{
	UTextBlock* KeyText = URootUIStyle::CreateText(*WidgetTree, Key, 16);
	KeyText->SetJustification(ETextJustify::Center);
	UBorder* KeyPlate = WidgetTree->ConstructWidget<UBorder>();
	KeyPlate->SetContent(KeyText);
	URootUIStyle::ApplyKeyPlate(*KeyPlate);
	USizeBox* KeyBox = WidgetTree->ConstructWidget<USizeBox>();
	KeyBox->SetWidthOverride(RootKeyWidth);
	KeyBox->SetContent(KeyPlate);

	UHorizontalBox* Row = WidgetTree->ConstructWidget<UHorizontalBox>();
	Row->AddChildToHorizontalBox(KeyBox)->SetPadding(FMargin(0.0f, 0.0f, 20.0f, 0.0f));
	Row->AddChildToHorizontalBox(URootUIStyle::CreateText(*WidgetTree, Text, 18))->SetVerticalAlignment(VAlign_Center);
	Column.AddChildToVerticalBox(Row)->SetPadding(FMargin(0.0f, 4.0f));
}

void URootSettingsWidget::AddSlider(UVerticalBox& Column, const FText& Name, TFunction<float()> GetValue,
	TFunction<void(float)> SetValue, TFunction<FText()> Describe)
{
	UHorizontalBox* Row = AddRow(*WidgetTree, Column, Name);

	USlider* Slider = WidgetTree->ConstructWidget<USlider>();
	URootUIStyle::ApplySlider(*Slider);
	Slider->OnValueChanged.AddDynamic(this, &URootSettingsWidget::HandleSliderChanged);

	USizeBox* SliderBox = WidgetTree->ConstructWidget<USizeBox>();
	SliderBox->SetWidthOverride(RootSliderWidth);
	SliderBox->SetHeightOverride(34.0f);

	// 슬라이더 뒤에서 채워지는 막대
	UProgressBar* Bar = WidgetTree->ConstructWidget<UProgressBar>();
	URootUIStyle::ApplyProgressBar(*Bar);
	UOverlay* Layers = WidgetTree->ConstructWidget<UOverlay>();
	UOverlaySlot* BarSlot = Layers->AddChildToOverlay(Bar);
	BarSlot->SetHorizontalAlignment(HAlign_Fill);
	BarSlot->SetVerticalAlignment(VAlign_Fill);
	BarSlot->SetPadding(FMargin(0.0f, 6.0f));
	UOverlaySlot* SliderSlot = Layers->AddChildToOverlay(Slider);
	SliderSlot->SetHorizontalAlignment(HAlign_Fill);
	SliderSlot->SetVerticalAlignment(VAlign_Fill);
	SliderBox->SetContent(Layers);
	Row->AddChildToHorizontalBox(SliderBox)->SetVerticalAlignment(VAlign_Center);

	UTextBlock* ValueText = URootUIStyle::CreateText(*WidgetTree, FText::GetEmpty(), 20);
	URootUIStyle::ApplyTitle(*ValueText);
	ValueText->SetJustification(ETextJustify::Right);
	USizeBox* ValueBox = WidgetTree->ConstructWidget<USizeBox>();
	ValueBox->SetWidthOverride(RootValueWidth);
	ValueBox->SetContent(ValueText);
	Row->AddChildToHorizontalBox(ValueBox)->SetVerticalAlignment(VAlign_Center);

	SliderRows.Add({ Slider, Bar, ValueText, MoveTemp(GetValue), MoveTemp(SetValue), MoveTemp(Describe) });
}

void URootSettingsWidget::AddVolume(UVerticalBox& Column, const FText& Name, float& Volume)
{
	// 설정 오브젝트는 게임이 끝날 때까지 남아 있으므로 값을 직접 가리켜도 됨
	float* Value = &Volume;
	AddSlider(Column, Name, [Value]() { return *Value; }, [Value](float NewValue) { *Value = NewValue; },
		[Value]() { return FText::AsNumber(FMath::RoundToInt32(*Value * 100.0f)); });
}

void URootSettingsWidget::AddChoices(UVerticalBox& Column, const FText& Name, const TArray<FText>& Choices,
	TFunction<int32()> GetIndex, TFunction<void(int32)> OnChosen)
{
	UHorizontalBox* Row = AddRow(*WidgetTree, Column, Name);
	FChoiceRow& ChoiceRow = ChoiceRows.AddDefaulted_GetRef();
	ChoiceRow.GetIndex = MoveTemp(GetIndex);
	for (int32 Index = 0; Index < Choices.Num(); ++Index)
	{
		URootButton* Button = URootButton::Create(*WidgetTree, Choices[Index], 17, [this, Index, OnChosen]()
		{
			OnChosen(Index);
			URootUserSettings::Get().Commit();
			Refresh();
		});
		Row->AddChildToHorizontalBox(Button)->SetPadding(FMargin(8.0f, 0.0f, 0.0f, 0.0f));
		ChoiceRow.Buttons.Add(Button);
	}
}

void URootSettingsWidget::AddSwitch(UVerticalBox& Column, const FText& Name, bool& bValue)
{
	bool* Value = &bValue;
	AddChoices(Column, Name, { LOCTEXT("Off", "끔"), LOCTEXT("On", "켬") },
		[Value]() { return *Value ? 1 : 0; }, [Value](int32 Index) { *Value = Index == 1; });
}

void URootSettingsWidget::Refresh()
{
	// 값을 옮기는 동안의 변경 알림은 무시
	bRefreshing = true;
	for (const FSliderRow& Row : SliderRows)
	{
		Row.Slider->SetValue(Row.GetValue());
		RefreshSlider(Row);
	}
	bRefreshing = false;

	for (const FChoiceRow& Row : ChoiceRows)
	{
		const int32 SelectedIndex = Row.GetIndex();
		for (int32 Index = 0; Index < Row.Buttons.Num(); ++Index)
		{
			Row.Buttons[Index]->SetSelected(Index == SelectedIndex);
		}
	}
}

void URootSettingsWidget::RefreshSlider(const FSliderRow& Row) const
{
	Row.Bar->SetPercent(Row.Slider->GetValue());
	Row.ValueText->SetText(Row.Describe());
}

void URootSettingsWidget::ApplyVolume() const
{
	if (URootAudioSubsystem* Audio = GetWorld()->GetSubsystem<URootAudioSubsystem>())
	{
		Audio->RefreshVolume();
	}
}

void URootSettingsWidget::HandleSliderChanged(float Value)
{
	if (bRefreshing)
	{
		return;
	}

	for (const FSliderRow& Row : SliderRows)
	{
		Row.SetValue(Row.Slider->GetValue());
		RefreshSlider(Row);
	}
	ApplyVolume();
}

#undef LOCTEXT_NAMESPACE
