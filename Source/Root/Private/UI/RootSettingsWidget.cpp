#include "UI/RootSettingsWidget.h"

#include "Audio/RootAudioSubsystem.h"
#include "Blueprint/WidgetTree.h"
#include "Brushes/SlateRoundedBoxBrush.h"
#include "Components/Border.h"
#include "Components/BorderSlot.h"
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
#include "Components/Slider.h"
#include "Components/Spacer.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Components/WidgetSwitcher.h"
#include "Core/RootLanguage.h"
#include "Core/RootUserSettings.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "Styling/SlateTypes.h"
#include "UI/RootButton.h"
#include "UI/RootHelpWidget.h"
#include "UI/RootUIMotion.h"
#include "UI/RootUIStyle.h"
#include "UObject/ConstructorHelpers.h"

#define LOCTEXT_NAMESPACE "RootSettingsWidget"

namespace
{
	const FVector2D RootSettingsSize(1212.0, 772.0);

	// 탭의 순서
	constexpr int32 RootSoundTab = 0;
	constexpr int32 RootScreenTab = 1;
	constexpr int32 RootControlTab = 2;
	constexpr int32 RootGameTab = 3;
	constexpr int32 RootHelpTab = 4;

	constexpr float RootTabColumnWidth = 206.0f;
	constexpr float RootSettingsTabIconSize = 28.0f;
	constexpr float RootRowHeight = 52.0f;
	constexpr float RootKeyRowHeight = 49.0f;
	constexpr float RootKeyColumnGap = 6.0f;
	constexpr float RootTrayWidth = 470.0f;
	constexpr float RootTrayHeight = 42.0f;
	constexpr float RootValueWidth = 64.0f;
	constexpr float RootSliderWidth = RootTrayWidth - RootValueWidth;
	constexpr float RootArrowWidth = 64.0f;
	constexpr float RootKeyMinWidth = 62.0f;
	const FVector2D RootSwitchSize(92.0, 36.0);
	constexpr float RootKnobSize = 26.0f;

	// 불빛이 번지는 자리까지 든 그림이라 스위치보다 크게 그림
	constexpr float RootKnobImageScale = 1.7f;
	const FVector2D RootSliderThumbSize(38.0, 40.0);
	constexpr float RootScrollBarGap = 18.0f;

	FLinearColor MakeColor(uint8 Red, uint8 Green, uint8 Blue, uint8 Alpha = 255)
	{
		return FLinearColor::FromSRGBColor(FColor(Red, Green, Blue, Alpha));
	}

	const FLinearColor RootDividerColor = MakeColor(169, 123, 62, 170);
	const FLinearColor RootSettingsNoteColor = MakeColor(203, 189, 155);
	const FLinearColor RootQuietColor = MakeColor(185, 173, 146);
	const FLinearColor RootRowColor = MakeColor(13, 19, 28, 90);
	const FLinearColor RootHoveredRowColor = MakeColor(95, 140, 154, 72);
	const FLinearColor RootTrayColor = MakeColor(10, 15, 23, 170);
	const FLinearColor RootTrayLineColor = MakeColor(109, 82, 49);
	const FLinearColor RootBrassColor = MakeColor(138, 102, 54);
	const FLinearColor RootSwitchOnColor = MakeColor(29, 100, 116);
	const FLinearColor RootKeyColor = MakeColor(232, 216, 180);
	const FLinearColor RootKeyHoveredColor = MakeColor(250, 240, 214);
	const FLinearColor RootKeyTextColor = MakeColor(42, 38, 32);
	const FLinearColor RootKeyBaseColor = MakeColor(111, 82, 44);
	const FLinearColor RootWaitingKeyColor = MakeColor(34, 122, 142);
	const FLinearColor RootWaitingLineColor = MakeColor(143, 233, 245);

	// 슬라이더의 양 끝에 해당하는 마우스 감도
	constexpr float RootMinSensitivity = 0.2f;
	constexpr float RootMaxSensitivity = 2.0f;

	constexpr EWindowMode::Type RootWindowModes[] = { EWindowMode::Windowed, EWindowMode::WindowedFullscreen, EWindowMode::Fullscreen };

	// 바꾼 화면을 유지할지 묻고 기다리는 시간(초)
	constexpr float RootVideoCheckTime = 12.0f;

	// 0이면 엔진이 정함
	constexpr float RootRenderScales[] = { 0.0f, 50.0f, 70.0f, 85.0f, 100.0f };

	// 0이면 제한하지 않음
	constexpr float RootFrameLimits[] = { 30.0f, 60.0f, 120.0f, 0.0f };

	void SetFill(UHorizontalBoxSlot* Slot)
	{
		Slot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
	}

	// 버튼 스타일에 들어 있는 여백까지 없애고 Padding만 남김
	void SetButtonPadding(URootButton& Button, const FMargin& Padding)
	{
		FButtonStyle Style = Button.GetStyle();
		Style.SetNormalPadding(FMargin(0.0f));
		Style.SetPressedPadding(FMargin(0.0f));
		Button.SetStyle(Style);
		if (UButtonSlot* ContentSlot = Cast<UButtonSlot>(Button.GetContent()->Slot))
		{
			ContentSlot->SetPadding(Padding);
		}
	}

	void SetButtonBrushes(URootButton& Button, const FSlateBrush& Normal, const FSlateBrush& Hovered)
	{
		FButtonStyle Style = Button.GetStyle();
		Style.SetNormal(Normal);
		Style.SetHovered(Hovered);
		Style.SetPressed(Hovered);
		Style.SetDisabled(Normal);
		Button.SetStyle(Style);
	}

	// 틀 안의 칸. 고른 칸만 버튼으로 보이고 나머지는 글자만 보임
	void StyleCell(URootButton& Button, bool bSelected)
	{
		Button.SetSelected(bSelected);
		if (!bSelected)
		{
			SetButtonBrushes(Button, FSlateNoResource(), FSlateRoundedBoxBrush(RootHoveredRowColor, 5.0f));
		}
		if (UTextBlock* Label = Cast<UTextBlock>(Button.GetContent()))
		{
			Label->SetColorAndOpacity(FSlateColor(bSelected ? URootUIStyle::GetTextColor() : RootQuietColor));
		}
	}

	void StyleKey(URootButton& Button, bool bWaiting)
	{
		if (bWaiting)
		{
			const FSlateRoundedBoxBrush Brush(RootWaitingKeyColor, 7.0f, RootWaitingLineColor, 1.5f);
			SetButtonBrushes(Button, Brush, Brush);
		}
		else
		{
			SetButtonBrushes(Button, FSlateRoundedBoxBrush(RootKeyColor, 7.0f, RootBrassColor, 1.5f),
				FSlateRoundedBoxBrush(RootKeyHoveredColor, 7.0f, RootBrassColor, 1.5f));
		}
		if (UTextBlock* Label = Cast<UTextBlock>(Button.GetContent()))
		{
			Label->SetColorAndOpacity(FSlateColor(bWaiting ? FLinearColor::White : RootKeyTextColor));
			Label->SetShadowColorAndOpacity(FLinearColor::Transparent);
		}
	}
}

URootSettingsWidget::URootSettingsWidget(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	static ConstructorHelpers::FObjectFinder<UTexture2D> SoundFinder(TEXT("/Game/Root/Art/UI/T_UI_TabSound"));
	static ConstructorHelpers::FObjectFinder<UTexture2D> ScreenFinder(TEXT("/Game/Root/Art/UI/T_UI_TabScreen"));
	static ConstructorHelpers::FObjectFinder<UTexture2D> ControlFinder(TEXT("/Game/Root/Art/UI/T_UI_TabControl"));
	static ConstructorHelpers::FObjectFinder<UTexture2D> GameFinder(TEXT("/Game/Root/Art/UI/T_UI_TabGame"));
	static ConstructorHelpers::FObjectFinder<UTexture2D> HelpFinder(TEXT("/Game/Root/Art/UI/T_UI_TabHelp"));
	static ConstructorHelpers::FObjectFinder<UTexture2D> DividerFinder(TEXT("/Game/Root/Art/UI/T_UI_FadeLine"));
	static ConstructorHelpers::FObjectFinder<UTexture2D> LampOnFinder(TEXT("/Game/Root/Art/UI/T_UI_LampOn"));
	static ConstructorHelpers::FObjectFinder<UTexture2D> LampOffFinder(TEXT("/Game/Root/Art/UI/T_UI_LampOff"));
	DividerTexture = DividerFinder.Object;
	LampOnTexture = LampOnFinder.Object;
	LampOffTexture = LampOffFinder.Object;
	SoundIcon = SoundFinder.Object;
	ScreenIcon = ScreenFinder.Object;
	ControlIcon = ControlFinder.Object;
	GameIcon = GameFinder.Object;
	HelpIcon = HelpFinder.Object;
}

void URootSettingsWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	SetIsFocusable(true);
	UCanvasPanel* Canvas = WidgetTree->ConstructWidget<UCanvasPanel>();
	WidgetTree->RootWidget = Canvas;

	// 뒤의 화면을 살짝 어둡게 해서 창이 돋보이게 함
	UImage* Shade = WidgetTree->ConstructWidget<UImage>();
	Shade->SetColorAndOpacity(MakeColor(10, 15, 24, 100));
	Shade->SetVisibility(ESlateVisibility::HitTestInvisible);
	UCanvasPanelSlot* ShadeSlot = Canvas->AddChildToCanvas(Shade);
	ShadeSlot->SetAnchors(FAnchors(0.0f, 0.0f, 1.0f, 1.0f));
	ShadeSlot->SetOffsets(FMargin(0.0f));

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

	UTextBlock* Title = URootUIStyle::CreateText(*WidgetTree, LOCTEXT("Title", "설정"), 38);
	URootUIStyle::ApplyTitle(*Title);
	Column->AddChildToVerticalBox(Title)->SetPadding(FMargin(6.0f, -13.0f, 0.0f, 16.0f));

	UHorizontalBox* Body = WidgetTree->ConstructWidget<UHorizontalBox>();
	Column->AddChildToVerticalBox(Body)->SetSize(FSlateChildSize(ESlateSizeRule::Fill));

	USizeBox* TabBox = WidgetTree->ConstructWidget<USizeBox>();
	TabBox->SetWidthOverride(RootTabColumnWidth);
	UVerticalBox* TabColumn = WidgetTree->ConstructWidget<UVerticalBox>();
	TabBox->SetContent(TabColumn);
	Body->AddChildToHorizontalBox(TabBox)->SetPadding(FMargin(0.0f, 0.0f, 28.0f, 0.0f));

	Pages = WidgetTree->ConstructWidget<UWidgetSwitcher>();
	SetFill(Body->AddChildToHorizontalBox(Pages));

	UHorizontalBox* Foot = WidgetTree->ConstructWidget<UHorizontalBox>();
	Column->AddChildToVerticalBox(Foot)->SetPadding(FMargin(0.0f, 14.0f, 0.0f, 0.0f));
	FootText = URootUIStyle::CreateText(*WidgetTree, FText::GetEmpty(), 16);
	FootText->SetColorAndOpacity(FSlateColor(RootSettingsNoteColor));
	UHorizontalBoxSlot* FootTextSlot = Foot->AddChildToHorizontalBox(FootText);
	SetFill(FootTextSlot);
	FootTextSlot->SetVerticalAlignment(VAlign_Center);
	FootTextSlot->SetPadding(FMargin(8.0f, 0.0f));
	ResetButton = URootButton::Create(*WidgetTree, LOCTEXT("Defaults", "이 탭 기본값으로"), 17, [this]() { ResetTab(); });
	SetButtonPadding(*ResetButton, FMargin(34.0f, 12.0f));
	Foot->AddChildToHorizontalBox(ResetButton);
	URootButton* CloseButton = URootButton::Create(*WidgetTree, LOCTEXT("Close", "닫기"), 17, [this]()
	{
		if (OnClosed)
		{
			OnClosed();
		}
	});
	SetButtonPadding(*CloseButton, FMargin(47.0f, 12.0f));
	Foot->AddChildToHorizontalBox(CloseButton)->SetPadding(FMargin(14.0f, 0.0f, 0.0f, 0.0f));

	CreateSoundTab(*AddTab(*TabColumn, LOCTEXT("SoundTab", "소리"), SoundIcon, false));
	CreateScreenTab(*AddTab(*TabColumn, LOCTEXT("ScreenTab", "화면"), ScreenIcon, true));
	CreateControlTab(*AddTab(*TabColumn, LOCTEXT("ControlTab", "조작"), ControlIcon, true));
	CreateGameTab(*AddTab(*TabColumn, LOCTEXT("GameTab", "게임"), GameIcon, false));
	AddTab(*TabColumn, LOCTEXT("HelpTab", "도움말"), HelpIcon, true)->AddChildToVerticalBox(
		CreateWidget<URootHelpWidget>(this, URootHelpWidget::StaticClass()));
	ShowTab(RootSoundTab);
}

UVerticalBox* URootSettingsWidget::AddTab(UVerticalBox& TabColumn, const FText& Name, UTexture2D* Icon, bool bScrolls)
{
	UHorizontalBox* Content = WidgetTree->ConstructWidget<UHorizontalBox>();
	FTabButton& Tab = TabButtons.AddDefaulted_GetRef();
	Tab.Icon = URootUIStyle::CreateImage(*WidgetTree, Icon, RootSettingsTabIconSize);
	Tab.Label = URootUIStyle::CreateText(*WidgetTree, Name, 19);
	Content->AddChildToHorizontalBox(Tab.Icon)->SetVerticalAlignment(VAlign_Center);
	UHorizontalBoxSlot* LabelSlot = Content->AddChildToHorizontalBox(Tab.Label);
	LabelSlot->SetPadding(FMargin(12.0f, 0.0f, 0.0f, 0.0f));
	LabelSlot->SetVerticalAlignment(VAlign_Center);

	const int32 TabIndex = TabButtons.Num() - 1;
	Tab.Button = URootButton::CreateWithContent(*WidgetTree, *Content, FMargin(26.0f, 14.0f), [this, TabIndex]() { ShowTab(TabIndex); });
	SetButtonPadding(*Tab.Button, FMargin(26.0f, 14.0f));
	TabColumn.AddChildToVerticalBox(Tab.Button)->SetPadding(FMargin(0.0f, 0.0f, 0.0f, 12.0f));

	UVerticalBox* Column = WidgetTree->ConstructWidget<UVerticalBox>();
	UScrollBox* Scroll = WidgetTree->ConstructWidget<UScrollBox>();
	URootUIStyle::ApplyScrollBar(*Scroll, RootScrollBarGap);
	UScrollBoxSlot* ColumnSlot = CastChecked<UScrollBoxSlot>(Scroll->AddChild(Column));
	if (!bScrolls)
	{
		// 스크롤 막대가 없는 탭도 줄의 폭이 같게 함
		ColumnSlot->SetPadding(FMargin(0.0f, 0.0f, RootScrollBarGap + URootUIStyle::ScrollBarWidth, 0.0f));
	}
	Pages->AddChild(Scroll);
	return Column;
}

void URootSettingsWidget::ShowTab(int32 TabIndex)
{
	CancelKeyChange();
	if (Pages->GetActiveWidgetIndex() != TabIndex)
	{
		Pages->SetActiveWidgetIndex(TabIndex);
		URootUIMotion::Play(*Pages, ERootMotion::Fade);
	}
	ResetButton->SetVisibility(TabIndex < RootHelpTab ? ESlateVisibility::Visible : ESlateVisibility::Hidden);
	for (int32 Index = 0; Index < TabButtons.Num(); ++Index)
	{
		const FTabButton& Tab = TabButtons[Index];
		const FLinearColor Color = Index == TabIndex ? URootUIStyle::GetTextColor() : RootSettingsNoteColor;
		Tab.Button->SetSelected(Index == TabIndex);
		Tab.Icon->SetColorAndOpacity(Color);
		Tab.Label->SetColorAndOpacity(FSlateColor(Color));
	}
}

void URootSettingsWidget::CreateSoundTab(UVerticalBox& Column)
{
	URootUserSettings& Settings = URootUserSettings::Get();
	AddHeader(Column, LOCTEXT("VolumeHeader", "소리 크기"));
	AddVolume(Column, LOCTEXT("Master", "전체 소리"), LOCTEXT("MasterDetail", "게임에서 나는 모든 소리의 크기"), Settings.MasterVolume);
	AddVolume(Column, LOCTEXT("Music", "배경음"), LOCTEXT("MusicDetail", "농장, 던전, 광장에서 흐르는 음악의 크기"), Settings.MusicVolume);
	AddVolume(Column, LOCTEXT("Effect", "효과음"), LOCTEXT("EffectDetail", "공격, 채집, 농사처럼 움직일 때 나는 소리의 크기"), Settings.EffectVolume);
	AddVolume(Column, LOCTEXT("Ambient", "환경음"), LOCTEXT("AmbientDetail", "천둥, 바람, 거신의 발소리의 크기"), Settings.AmbientVolume);
	AddVolume(Column, LOCTEXT("Interface", "버튼과 창 소리"), LOCTEXT("InterfaceDetail", "버튼을 누르거나 창을 여닫을 때 나는 소리의 크기"), Settings.InterfaceVolume);

	AddHeader(Column, LOCTEXT("ListenHeader", "듣기"));
	AddSwitch(Column, LOCTEXT("DialogueVoice", "대사 소리"), LOCTEXT("DialogueVoiceDetail", "대사가 나올 때 주민의 말소리를 냅니다"), Settings.bDialogueVoice);
	AddSwitch(Column, LOCTEXT("MuteInBackground", "다른 창을 볼 때 소리 끄기"),
		LOCTEXT("MuteInBackgroundDetail", "게임이 아닌 창을 보는 동안 소리를 멈춥니다"), Settings.bMuteInBackground);
}

void URootSettingsWidget::CreateScreenTab(UVerticalBox& Column)
{
	URootUserSettings& Settings = URootUserSettings::Get();
	CreateVideoRows(Column);

	const TArray<FText> Levels = { LOCTEXT("Low", "낮음"), LOCTEXT("Medium", "중간"), LOCTEXT("High", "높음"), LOCTEXT("Best", "최고") };
	const auto AddQuality = [this, &Column, &Levels](const FText& Name, const FText& Description, TFunction<int32(const URootUserSettings&)> GetLevel,
		TFunction<void(URootUserSettings&, int32)> SetLevel)
	{
		AddChoices(Column, Name, Description, Levels, [GetLevel]() { return GetLevel(URootUserSettings::Get()); },
			[SetLevel](int32 Level) { SetLevel(URootUserSettings::Get(), Level); });
	};

	AddHeader(Column, LOCTEXT("PictureHeader", "그래픽"));
	AddQuality(LOCTEXT("Quality", "전체 품질"), LOCTEXT("QualityDetail", "아래의 그래픽 항목을 한꺼번에 바꿉니다"),
		[](const URootUserSettings& User) { return User.GetQualityPreset(); },
		[](URootUserSettings& User, int32 Level) { User.SetQualityPreset(Level); });
	AddChoices(Column, LOCTEXT("RenderScale", "선명도"), LOCTEXT("RenderScaleDetail", "낮추면 조금 흐려지는 대신 빨라집니다. 자동은 모니터에 맞춥니다"),
		{ LOCTEXT("ScaleAuto", "자동"), LOCTEXT("Scale50", "50%"), LOCTEXT("Scale70", "70%"), LOCTEXT("Scale85", "85%"), LOCTEXT("Scale100", "100%") },
		[]()
		{
			const float Scale = URootUserSettings::Get().GetRenderScale();
			return MakeArrayView(RootRenderScales).IndexOfByPredicate([Scale](float Choice) { return FMath::IsNearlyEqual(Choice, Scale, 1.0f); });
		},
		[](int32 Index) { URootUserSettings::Get().SetRenderScale(RootRenderScales[Index]); });
	AddQuality(LOCTEXT("Shadow", "그림자"), LOCTEXT("ShadowDetail", "게임이 느리면 낮춰 보세요"),
		[](const URootUserSettings& User) { return User.GetShadowQuality(); },
		[](URootUserSettings& User, int32 Level) { User.SetShadowQuality(Level); });
	AddQuality(LOCTEXT("Light", "빛과 반사"), LOCTEXT("LightDetail", "빛이 번지고 비치는 정도. 느릴 때 낮추면 가장 많이 빨라집니다"),
		[](const URootUserSettings& User) { return FMath::Min(User.GetGlobalIlluminationQuality(), User.GetReflectionQuality()); },
		[](URootUserSettings& User, int32 Level)
		{
			User.SetGlobalIlluminationQuality(Level);
			User.SetReflectionQuality(Level);
		});
	AddQuality(LOCTEXT("EffectQuality", "효과"), LOCTEXT("EffectQualityDetail", "불꽃, 연기, 빛 번짐 같은 효과의 품질"),
		[](const URootUserSettings& User) { return FMath::Min(User.GetVisualEffectQuality(), User.GetPostProcessingQuality()); },
		[](URootUserSettings& User, int32 Level)
		{
			User.SetVisualEffectQuality(Level);
			User.SetPostProcessingQuality(Level);
		});
	AddQuality(LOCTEXT("Texture", "질감"), LOCTEXT("TextureDetail", "물건 표면의 선명함. 그래픽 메모리가 적으면 낮춰 보세요"),
		[](const URootUserSettings& User) { return User.GetTextureQuality(); },
		[](URootUserSettings& User, int32 Level) { User.SetTextureQuality(Level); });
	AddQuality(LOCTEXT("Distance", "먼 풍경과 풀"), LOCTEXT("DistanceDetail", "멀리 보이는 물건과 풀의 양"),
		[](const URootUserSettings& User) { return FMath::Min(User.GetViewDistanceQuality(), User.GetFoliageQuality()); },
		[](URootUserSettings& User, int32 Level)
		{
			User.SetViewDistanceQuality(Level);
			User.SetFoliageQuality(Level);
		});

	AddHeader(Column, LOCTEXT("MotionHeader", "움직임"));
	AddChoices(Column, LOCTEXT("FrameLimit", "초당 화면 수"), LOCTEXT("FrameLimitDetail", "낮추면 컴퓨터가 덜 뜨거워집니다"),
		{ LOCTEXT("Frame30", "30"), LOCTEXT("Frame60", "60"), LOCTEXT("Frame120", "120"), LOCTEXT("FrameFree", "제한 없음") },
		[]() { return MakeArrayView(RootFrameLimits).Find(URootUserSettings::Get().GetFrameRateLimit()); },
		[](int32 Index) { URootUserSettings::Get().SetFrameRateLimit(RootFrameLimits[Index]); });
	AddChoices(Column, LOCTEXT("VSync", "수직 동기화"), LOCTEXT("VSyncDetail", "화면이 가로로 갈라져 보이면 켜세요"),
		{ LOCTEXT("Off", "끔"), LOCTEXT("On", "켬") },
		[]() { return URootUserSettings::Get().IsVSyncEnabled() ? 1 : 0; },
		[](int32 Index) { URootUserSettings::Get().SetVSyncEnabled(Index == 1); });
	AddSwitch(Column, LOCTEXT("Shake", "화면 흔들림"), LOCTEXT("ShakeDetail", "공격하거나 거신이 걸을 때 화면이 흔들립니다. 어지러우면 끄세요"),
		Settings.bCameraShake);
}

void URootSettingsWidget::CreateVideoRows(UVerticalBox& Column)
{
	AddHeader(Column, LOCTEXT("WindowHeader", "창"));
	AddChoices(Column, LOCTEXT("WindowMode", "창 모드"), LOCTEXT("WindowModeDetail", "고른 뒤 적용을 누르면 바뀝니다"),
		{ LOCTEXT("Windowed", "창"), LOCTEXT("Borderless", "테두리 없음"), LOCTEXT("Fullscreen", "전체 화면") },
		[this]() { return MakeArrayView(RootWindowModes).Find(SelectedWindowMode); },
		[this](int32 Index) { SelectWindowMode(RootWindowModes[Index]); });

	UHorizontalBox* Tray = AddTray(*AddRow(Column, LOCTEXT("Resolution", "해상도"),
		LOCTEXT("ResolutionDetail", "테두리 없음은 모니터의 해상도를 그대로 씁니다")));
	const auto AddArrow = [this, Tray](const FText& Text, int32 Step)
	{
		URootButton* Button = URootButton::Create(*WidgetTree, Text, 15, [this, Step]() { StepResolution(Step); });
		SetButtonPadding(*Button, FMargin(4.0f, 2.0f));
		StyleCell(*Button, false);
		CastChecked<UTextBlock>(Button->GetContent())->SetColorAndOpacity(FSlateColor(URootUIStyle::GetTitleColor()));
		USizeBox* ArrowBox = WidgetTree->ConstructWidget<USizeBox>();
		ArrowBox->SetWidthOverride(RootArrowWidth);
		ArrowBox->SetContent(Button);
		Tray->AddChildToHorizontalBox(ArrowBox);
		return Button;
	};
	SmallerButton = AddArrow(LOCTEXT("Smaller", "◀"), -1);
	ResolutionText = URootUIStyle::CreateText(*WidgetTree, FText::GetEmpty(), 17);
	ResolutionText->SetJustification(ETextJustify::Center);
	UHorizontalBoxSlot* ResolutionSlot = Tray->AddChildToHorizontalBox(ResolutionText);
	SetFill(ResolutionSlot);
	ResolutionSlot->SetVerticalAlignment(VAlign_Center);
	LargerButton = AddArrow(LOCTEXT("Larger", "▶"), 1);

	VideoNote = URootUIStyle::CreateText(*WidgetTree, FText::GetEmpty(), 17);
	URootUIStyle::ApplyTitle(*VideoNote);
	// 거친 붓으로는 남은 시간의 숫자가 읽히지 않음
	URootUIStyle::ApplyText(*VideoNote);
	UHorizontalBox* CheckContent = WidgetTree->ConstructWidget<UHorizontalBox>();
	UHorizontalBoxSlot* NoteSlot = CheckContent->AddChildToHorizontalBox(VideoNote);
	SetFill(NoteSlot);
	NoteSlot->SetVerticalAlignment(VAlign_Center);
	ApplyVideoButton = URootButton::Create(*WidgetTree, LOCTEXT("ApplyVideo", "적용"), 16, [this]() { ApplyVideo(); });
	KeepVideoButton = URootButton::Create(*WidgetTree, LOCTEXT("KeepVideo", "유지"), 16, [this]() { KeepVideo(); });
	RevertVideoButton = URootButton::Create(*WidgetTree, LOCTEXT("RevertVideo", "되돌리기"), 16, [this]() { RevertVideo(); });
	for (URootButton* Button : { ApplyVideoButton.Get(), KeepVideoButton.Get(), RevertVideoButton.Get() })
	{
		CheckContent->AddChildToHorizontalBox(Button)->SetPadding(FMargin(8.0f, 0.0f, 0.0f, 0.0f));
	}
	VideoCheckRow = URootUIStyle::CreatePanel(*WidgetTree, *CheckContent, RootTrayColor, RootBrassColor, 8.0f, FMargin(20.0f, 6.0f, 10.0f, 6.0f));
	Column.AddChildToVerticalBox(VideoCheckRow)->SetPadding(FMargin(0.0f, 0.0f, 0.0f, 5.0f));
}

void URootSettingsWidget::CreateControlTab(UVerticalBox& Column)
{
	URootUserSettings& Settings = URootUserSettings::Get();
	AddHeader(Column, LOCTEXT("MouseHeader", "마우스"));
	AddSlider(Column, LOCTEXT("Mouse", "마우스 감도"), LOCTEXT("MouseDetail", "마우스를 움직일 때 화면이 도는 빠르기"),
		[]() { return FMath::GetRangePct(RootMinSensitivity, RootMaxSensitivity, URootUserSettings::Get().MouseSensitivity); },
		[](float Value) { URootUserSettings::Get().MouseSensitivity = FMath::Lerp(RootMinSensitivity, RootMaxSensitivity, Value); },
		[]()
		{
			FNumberFormattingOptions Format;
			Format.SetMinimumFractionalDigits(1);
			Format.SetMaximumFractionalDigits(1);
			return FText::AsNumber(URootUserSettings::Get().MouseSensitivity, &Format);
		});
	AddSwitch(Column, LOCTEXT("Invert", "위아래 반전"), LOCTEXT("InvertDetail", "마우스를 올리면 아래를 봅니다"), Settings.bInvertLook);

	AddKeys(Column, LOCTEXT("MoveKeys", "움직이기"), ERootKey::Forward, ERootKey::Dash);
	AddKeys(Column, LOCTEXT("ActionKeys", "행동"), ERootKey::Interact, ERootKey::CallPet);
	AddKeys(Column, LOCTEXT("WindowKeys", "창과 표시"), ERootKey::Bag, ERootKey::Controls);
	AddKeys(Column, LOCTEXT("SlotKeys", "무기 바꾸기"), ERootKey::Slot1, ERootKey::Slot4);
}

void URootSettingsWidget::CreateGameTab(UVerticalBox& Column)
{
	URootUserSettings& Settings = URootUserSettings::Get();
	AddHeader(Column, LOCTEXT("LanguageHeader", "언어"));
	// 다른 언어로 켜져 있어도 알아볼 수 있게 두 이름은 번역하지 않음
	AddChoices(Column, LOCTEXT("Language", "게임 언어"), LOCTEXT("LanguageDetail", "메뉴와 대사의 언어를 바로 바꿉니다"),
		{ INVTEXT("한국어"), INVTEXT("English") },
		[]() { return FRootLanguage::IsEnglish() ? 1 : 0; },
		[](int32 Index) { FRootLanguage::SetEnglish(Index == 1); });

	AddHeader(Column, LOCTEXT("DisplayHeader", "화면에 보이는 것"));
	AddSwitch(Column, LOCTEXT("Minimap", "미니맵"), LOCTEXT("MinimapDetail", "왼쪽 아래에 작은 지도를 보여 줍니다"), Settings.bShowMinimap);
	AddSwitch(Column, LOCTEXT("FirstPerson", "1인칭 시점"), FRootKeys::Describe(LOCTEXT("FirstPersonDetail", "주인공의 눈으로 봅니다. {View} 키로도 바꿀 수 있습니다")),
		Settings.bFirstPerson);
}

void URootSettingsWidget::NativeConstruct()
{
	Super::NativeConstruct();

	const URootUserSettings& Settings = URootUserSettings::Get();
	SelectedWindowMode = Settings.GetFullscreenMode();
	SelectedResolution = Settings.GetScreenResolution();
	Refresh();

	// 아무것도 누르지 않아도 ESC로 닫히게 함
	SetKeyboardFocus();
}

void URootSettingsWidget::NativeDestruct()
{
	// 유지를 누르지 않고 닫으면 전의 화면으로 되돌림
	if (IsCheckingVideo())
	{
		RevertVideo();
	}

	// 슬라이더를 끄는 동안에는 저장하지 않으므로 창을 닫을 때 한 번 저장
	URootUserSettings::Get().SaveSettings();

	Super::NativeDestruct();
}

void URootSettingsWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	UpdateHoveredRow();

	// 창 밖을 눌러 초점이 게임으로 넘어가면 누른 키를 받을 수 없음
	if (IsChangingKey() && !HasKeyboardFocus() && !HasFocusedDescendants())
	{
		CancelKeyChange();
	}

	if (IsCheckingVideo())
	{
		VideoTimeLeft -= InDeltaTime;
		if (IsCheckingVideo())
		{
			RefreshVideo();
		}
		else
		{
			RevertVideo();
		}
	}
}

FReply URootSettingsWidget::NativeOnPreviewKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent)
{
	if (IsChangingKey())
	{
		if (InKeyEvent.GetKey() == EKeys::Escape)
		{
			CancelKeyChange();
		}
		else if (!InKeyEvent.IsRepeat())
		{
			FinishKeyChange(InKeyEvent.GetKey());
		}
		return FReply::Handled();
	}

	// 타이틀에서 연 설정은 컨트롤러가 닫지 않으므로 여기서 닫음
	if (InKeyEvent.GetKey() == EKeys::Escape && OnClosed)
	{
		const TFunction<void()> Close = OnClosed;
		Close();
		return FReply::Handled();
	}
	return Super::NativeOnPreviewKeyDown(InGeometry, InKeyEvent);
}

FReply URootSettingsWidget::NativeOnPreviewMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	if (IsChangingKey())
	{
		FinishKeyChange(InMouseEvent.GetEffectingButton());
		return FReply::Handled();
	}
	return Super::NativeOnPreviewMouseButtonDown(InGeometry, InMouseEvent);
}

void URootSettingsWidget::AddHeader(UVerticalBox& Column, const FText& Text)
{
	UHorizontalBox* Line = WidgetTree->ConstructWidget<UHorizontalBox>();
	UTextBlock* Header = URootUIStyle::CreateText(*WidgetTree, Text, 23);
	URootUIStyle::ApplyTitle(*Header);
	Line->AddChildToHorizontalBox(Header);

	UImage* Divider = URootUIStyle::CreateImage(*WidgetTree, DividerTexture, 2.0f);
	Divider->SetColorAndOpacity(RootDividerColor);
	URootUIStyle::SetImageSize(*Divider, FVector2D(2.0, 2.0));
	UHorizontalBoxSlot* DividerSlot = Line->AddChildToHorizontalBox(Divider);
	SetFill(DividerSlot);
	DividerSlot->SetVerticalAlignment(VAlign_Center);
	DividerSlot->SetPadding(FMargin(16.0f, 0.0f, 26.0f, 0.0f));

	const float TopGap = Column.GetChildrenCount() > 0 ? 6.0f : -6.0f;
	Column.AddChildToVerticalBox(Line)->SetPadding(FMargin(0.0f, TopGap, 0.0f, 7.0f));
}

UBorder* URootSettingsWidget::CreateRow(const FText& Name, const FText& Description, float Height, UHorizontalBox*& OutContent)
{
	OutContent = WidgetTree->ConstructWidget<UHorizontalBox>();
	UImage* Mark = WidgetTree->ConstructWidget<UImage>();
	Mark->SetColorAndOpacity(URootUIStyle::GetTitleColor());
	URootUIStyle::SetImageSize(*Mark, FVector2D(3.0, Height - 10.0));
	Mark->SetRenderOpacity(0.0f);
	UHorizontalBoxSlot* MarkSlot = OutContent->AddChildToHorizontalBox(Mark);
	MarkSlot->SetVerticalAlignment(VAlign_Center);
	MarkSlot->SetPadding(FMargin(0.0f, 0.0f, 17.0f, 0.0f));

	UHorizontalBoxSlot* NameSlot = OutContent->AddChildToHorizontalBox(URootUIStyle::CreateText(*WidgetTree, Name, 18));
	SetFill(NameSlot);
	NameSlot->SetVerticalAlignment(VAlign_Center);

	USizeBox* Box = WidgetTree->ConstructWidget<USizeBox>();
	Box->SetHeightOverride(Height);
	Box->SetContent(OutContent);
	UBorder* Panel = URootUIStyle::CreatePanel(*WidgetTree, *Box, RootRowColor, RootRowColor, 8.0f, FMargin(0.0f, 0.0f, 10.0f, 0.0f));
	RowPanels.Add({ Panel, Mark, FText::Format(LOCTEXT("RowDescription", "{0}: {1}"), Name, Description) });
	return Panel;
}

UHorizontalBox* URootSettingsWidget::AddRow(UVerticalBox& Column, const FText& Name, const FText& Description)
{
	UHorizontalBox* Content = nullptr;
	UBorder* Panel = CreateRow(Name, Description, RootRowHeight, Content);
	Column.AddChildToVerticalBox(Panel)->SetPadding(FMargin(0.0f, 0.0f, 0.0f, 5.0f));
	return Content;
}

UHorizontalBox* URootSettingsWidget::AddTray(UHorizontalBox& Row)
{
	UHorizontalBox* Tray = WidgetTree->ConstructWidget<UHorizontalBox>();
	USizeBox* Box = WidgetTree->ConstructWidget<USizeBox>();
	Box->SetWidthOverride(RootTrayWidth);
	Box->SetHeightOverride(RootTrayHeight);
	UBorder* Panel = URootUIStyle::CreatePanel(*WidgetTree, *Tray, RootTrayColor, RootTrayLineColor, 7.0f, FMargin(1.0f));
	Box->SetContent(Panel);
	Row.AddChildToHorizontalBox(Box)->SetVerticalAlignment(VAlign_Center);
	return Tray;
}

void URootSettingsWidget::AddKeys(UVerticalBox& Column, const FText& Name, ERootKey First, ERootKey Last)
{
	AddHeader(Column, Name);

	const FText Description = LOCTEXT("KeyDetail", "키를 누르면 바꿀 수 있습니다. ESC와 Enter는 바꿀 수 없습니다");
	UHorizontalBox* Pair = nullptr;
	for (int32 Index = static_cast<int32>(First); Index <= static_cast<int32>(Last); ++Index)
	{
		const ERootKey Key = static_cast<ERootKey>(Index);
		const bool bLeft = (Index - static_cast<int32>(First)) % 2 == 0;
		if (bLeft)
		{
			Pair = WidgetTree->ConstructWidget<UHorizontalBox>();
			Column.AddChildToVerticalBox(Pair)->SetPadding(FMargin(0.0f, 0.0f, 0.0f, 5.0f));
		}

		UHorizontalBox* Content = nullptr;
		UHorizontalBoxSlot* RowSlot = Pair->AddChildToHorizontalBox(CreateRow(FRootKeys::GetActionName(Key), Description, RootKeyRowHeight, Content));
		SetFill(RowSlot);
		RowSlot->SetPadding(bLeft ? FMargin(0.0f, 0.0f, RootKeyColumnGap, 0.0f) : FMargin(RootKeyColumnGap, 0.0f, 0.0f, 0.0f));

		URootButton* Button = URootButton::Create(*WidgetTree, FText::GetEmpty(), 16, [this, Key]() { StartKeyChange(Key); });
		SetButtonPadding(*Button, FMargin(16.0f, 5.0f));
		USizeBox* KeyBox = WidgetTree->ConstructWidget<USizeBox>();
		KeyBox->SetMinDesiredWidth(RootKeyMinWidth);
		KeyBox->SetContent(Button);

		// 아래로 조금 나온 판이 자판의 두께로 보임
		UBorder* KeyBase = URootUIStyle::CreatePanel(*WidgetTree, *KeyBox, RootKeyBaseColor, RootKeyBaseColor, 7.0f,
			FMargin(0.0f, 0.0f, 0.0f, 4.0f));
		Content->AddChildToHorizontalBox(KeyBase)->SetVerticalAlignment(VAlign_Center);
		KeyButtons.Add(Button);
	}

	// 홀수 개로 끝나면 오른쪽을 비워 폭을 맞춤
	if (Pair && Pair->GetChildrenCount() == 1)
	{
		UHorizontalBoxSlot* EmptySlot = Pair->AddChildToHorizontalBox(WidgetTree->ConstructWidget<USpacer>());
		SetFill(EmptySlot);
		EmptySlot->SetPadding(FMargin(RootKeyColumnGap, 0.0f, 0.0f, 0.0f));
	}
}

void URootSettingsWidget::AddSlider(UVerticalBox& Column, const FText& Name, const FText& Description, TFunction<float()> GetValue,
	TFunction<void(float)> SetValue, TFunction<FText()> Describe)
{
	UHorizontalBox* Row = AddRow(Column, Name, Description);

	USlider* Slider = WidgetTree->ConstructWidget<USlider>();
	URootUIStyle::ApplySlider(*Slider);
	FSliderStyle SliderStyle = Slider->GetWidgetStyle();
	FSlateBrush Thumb = SliderStyle.NormalThumbImage;
	Thumb.SetImageSize(RootSliderThumbSize);
	SliderStyle.SetNormalThumbImage(Thumb);
	SliderStyle.SetHoveredThumbImage(Thumb);
	SliderStyle.SetDisabledThumbImage(Thumb);
	Slider->SetWidgetStyle(SliderStyle);
	Slider->OnValueChanged.AddDynamic(this, &URootSettingsWidget::HandleSliderChanged);

	USizeBox* SliderBox = WidgetTree->ConstructWidget<USizeBox>();
	SliderBox->SetWidthOverride(RootSliderWidth);
	SliderBox->SetHeightOverride(RootSliderThumbSize.Y);

	// 슬라이더 뒤에서 채워지는 막대
	UProgressBar* Bar = WidgetTree->ConstructWidget<UProgressBar>();
	URootUIStyle::ApplyProgressBar(*Bar);
	UOverlay* Layers = WidgetTree->ConstructWidget<UOverlay>();
	UOverlaySlot* BarSlot = Layers->AddChildToOverlay(Bar);
	BarSlot->SetHorizontalAlignment(HAlign_Fill);
	BarSlot->SetVerticalAlignment(VAlign_Fill);
	BarSlot->SetPadding(FMargin(0.0f, 9.0f));
	UOverlaySlot* SliderSlot = Layers->AddChildToOverlay(Slider);
	SliderSlot->SetHorizontalAlignment(HAlign_Fill);
	SliderSlot->SetVerticalAlignment(VAlign_Fill);
	SliderBox->SetContent(Layers);
	Row->AddChildToHorizontalBox(SliderBox)->SetVerticalAlignment(VAlign_Center);

	UTextBlock* ValueText = URootUIStyle::CreateText(*WidgetTree, FText::GetEmpty(), 20);
	URootUIStyle::ApplyTitle(*ValueText);
	// 거친 붓으로는 작은 숫자가 읽히지 않음
	URootUIStyle::ApplyText(*ValueText);
	ValueText->SetJustification(ETextJustify::Right);
	USizeBox* ValueBox = WidgetTree->ConstructWidget<USizeBox>();
	ValueBox->SetWidthOverride(RootValueWidth);
	ValueBox->SetContent(ValueText);
	Row->AddChildToHorizontalBox(ValueBox)->SetVerticalAlignment(VAlign_Center);

	SliderRows.Add({ Slider, Bar, ValueText, MoveTemp(GetValue), MoveTemp(SetValue), MoveTemp(Describe) });
}

void URootSettingsWidget::AddVolume(UVerticalBox& Column, const FText& Name, const FText& Description, float& Volume)
{
	// 설정 오브젝트는 게임이 끝날 때까지 남아 있으므로 값을 직접 가리켜도 됨
	float* Value = &Volume;
	AddSlider(Column, Name, Description, [Value]() { return *Value; }, [Value](float NewValue) { *Value = NewValue; },
		[Value]() { return FText::AsNumber(FMath::RoundToInt32(*Value * 100.0f)); });
}

void URootSettingsWidget::AddChoices(UVerticalBox& Column, const FText& Name, const FText& Description, const TArray<FText>& Choices,
	TFunction<int32()> GetIndex, TFunction<void(int32)> OnChosen)
{
	UHorizontalBox* Tray = AddTray(*AddRow(Column, Name, Description));
	FChoiceRow& ChoiceRow = ChoiceRows.AddDefaulted_GetRef();
	ChoiceRow.GetIndex = MoveTemp(GetIndex);
	for (int32 Index = 0; Index < Choices.Num(); ++Index)
	{
		URootButton* Button = URootButton::Create(*WidgetTree, Choices[Index], 16, [this, Index, OnChosen]()
		{
			OnChosen(Index);
			URootUserSettings::Get().Commit();
			Refresh();
		});
		SetButtonPadding(*Button, FMargin(4.0f, 2.0f));
		SetFill(Tray->AddChildToHorizontalBox(Button));
		ChoiceRow.Buttons.Add(Button);
	}
}

void URootSettingsWidget::AddSwitch(UVerticalBox& Column, const FText& Name, const FText& Description, bool& bValue)
{
	UHorizontalBox* Row = AddRow(Column, Name, Description);
	FSwitchRow& Switch = SwitchRows.AddDefaulted_GetRef();
	Switch.Value = &bValue;
	Switch.StateText = URootUIStyle::CreateText(*WidgetTree, FText::GetEmpty(), 16);
	Switch.StateText->SetColorAndOpacity(FSlateColor(RootQuietColor));
	UHorizontalBoxSlot* StateSlot = Row->AddChildToHorizontalBox(Switch.StateText);
	StateSlot->SetVerticalAlignment(VAlign_Center);
	StateSlot->SetPadding(FMargin(0.0f, 0.0f, 16.0f, 0.0f));

	Switch.Knob = URootUIStyle::CreateImage(*WidgetTree, LampOffTexture, RootKnobSize);
	Switch.Knob->SetRenderScale(FVector2D(RootKnobImageScale));
	Switch.Track = URootUIStyle::CreatePanel(*WidgetTree, *Switch.Knob, RootTrayColor, RootBrassColor, RootSwitchSize.Y * 0.5f, FMargin(5.0f));
	USizeBox* Box = WidgetTree->ConstructWidget<USizeBox>();
	Box->SetWidthOverride(RootSwitchSize.X);
	Box->SetHeightOverride(RootSwitchSize.Y);
	Box->SetContent(Switch.Track);

	bool* Value = &bValue;
	URootButton* Button = URootButton::CreateWithContent(*WidgetTree, *Box, FMargin(0.0f), [this, Value]()
	{
		*Value = !*Value;
		URootUserSettings::Get().Commit();
		Refresh();
	});
	SetButtonPadding(*Button, FMargin(0.0f));
	SetButtonBrushes(*Button, FSlateNoResource(), FSlateNoResource());
	Row->AddChildToHorizontalBox(Button)->SetVerticalAlignment(VAlign_Center);
}

void URootSettingsWidget::UpdateHoveredRow()
{
	const int32 NewRow = RowPanels.IndexOfByPredicate([](const FRowPanel& Row) { return Row.Panel->IsHovered(); });
	if (NewRow != HoveredRow)
	{
		SetHoveredRow(NewRow);
	}
}

void URootSettingsWidget::SetHoveredRow(int32 RowIndex)
{
	HoveredRow = RowIndex;
	for (int32 Index = 0; Index < RowPanels.Num(); ++Index)
	{
		const FRowPanel& Row = RowPanels[Index];
		const bool bHovered = Index == HoveredRow;
		const FLinearColor Color = bHovered ? RootHoveredRowColor : RootRowColor;
		URootUIStyle::SetPanelColors(*Row.Panel, Color, Color, 8.0f);
		Row.Mark->SetRenderOpacity(bHovered ? 1.0f : 0.0f);
	}

	// 새 키를 기다리는 동안에는 그 안내를 그대로 둠
	if (!IsChangingKey())
	{
		FootText->SetText(RowPanels.IsValidIndex(HoveredRow) ? RowPanels[HoveredRow].Description : FText::GetEmpty());
	}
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
			StyleCell(*Row.Buttons[Index], Index == SelectedIndex);
		}
	}
	for (const FSwitchRow& Row : SwitchRows)
	{
		const bool bOn = *Row.Value;
		Row.StateText->SetText(bOn ? LOCTEXT("On", "켬") : LOCTEXT("Off", "끔"));
		URootUIStyle::SetPanelColors(*Row.Track, bOn ? RootSwitchOnColor : RootTrayColor, RootBrassColor, RootSwitchSize.Y * 0.5f);
		Row.Knob->SetBrushResourceObject(bOn ? LampOnTexture : LampOffTexture);
		if (UBorderSlot* KnobSlot = Cast<UBorderSlot>(Row.Knob->Slot))
		{
			KnobSlot->SetHorizontalAlignment(bOn ? HAlign_Right : HAlign_Left);
			KnobSlot->SetVerticalAlignment(VAlign_Center);
		}
	}
	RefreshVideo();
	RefreshKeys();
}

void URootSettingsWidget::ResetTab()
{
	URootUserSettings& Settings = URootUserSettings::Get();
	switch (Pages->GetActiveWidgetIndex())
	{
	case RootSoundTab:
		Settings.ResetSound();
		break;
	case RootScreenTab:
		Settings.ResetPicture();
		break;
	case RootControlTab:
		CancelKeyChange();
		Settings.ResetControls();
		break;
	case RootGameTab:
		Settings.ResetDisplay();
		break;
	default:
		break;
	}
	Settings.Commit();
	ApplyVolume();
	Refresh();
}

void URootSettingsWidget::SelectWindowMode(EWindowMode::Type WindowMode)
{
	if (IsCheckingVideo() || WindowMode == SelectedWindowMode)
	{
		return;
	}

	SelectedWindowMode = WindowMode;
	const TArray<FIntPoint> Resolutions = URootUserSettings::GetResolutions(WindowMode);
	if (!Resolutions.Contains(SelectedResolution))
	{
		SelectedResolution = Resolutions.Last();
	}
}

void URootSettingsWidget::StepResolution(int32 Step)
{
	const TArray<FIntPoint> Resolutions = URootUserSettings::GetResolutions(SelectedWindowMode);
	const int32 CurrentIndex = Resolutions.Find(SelectedResolution);

	// 목록에 없는 크기를 쓰고 있었으면 가장 큰 것부터
	const int32 NewIndex = CurrentIndex == INDEX_NONE ? Resolutions.Num() - 1 : CurrentIndex + Step;
	if (!IsCheckingVideo() && Resolutions.IsValidIndex(NewIndex))
	{
		SelectedResolution = Resolutions[NewIndex];
		RefreshVideo();
	}
}

void URootSettingsWidget::ApplyVideo()
{
	URootUserSettings& Settings = URootUserSettings::Get();
	PreviousWindowMode = Settings.GetFullscreenMode();
	PreviousResolution = Settings.GetScreenResolution();
	Settings.ApplyVideoMode(SelectedResolution, SelectedWindowMode);
	VideoTimeLeft = RootVideoCheckTime;
	Refresh();
}

void URootSettingsWidget::KeepVideo()
{
	VideoTimeLeft = 0.0f;
	URootUserSettings::Get().KeepVideoMode();
	Refresh();
}

void URootSettingsWidget::RevertVideo()
{
	VideoTimeLeft = 0.0f;
	SelectedWindowMode = PreviousWindowMode;
	SelectedResolution = PreviousResolution;
	URootUserSettings::Get().ApplyVideoMode(PreviousResolution, PreviousWindowMode);
	Refresh();
}

void URootSettingsWidget::RefreshVideo()
{
	const URootUserSettings& Settings = URootUserSettings::Get();
	const bool bChecking = IsCheckingVideo();
	const bool bBorderless = SelectedWindowMode == EWindowMode::WindowedFullscreen;
	const FIntPoint ShownResolution = bBorderless ? Settings.GetMonitorResolution() : SelectedResolution;
	const bool bChanged = SelectedWindowMode != Settings.GetFullscreenMode()
		|| (!bBorderless && SelectedResolution != Settings.GetScreenResolution());

	// 모니터와 같은 해상도가 가장 또렷하게 보임
	const FText SizeText = FText::FromString(FString::Printf(TEXT("%d x %d"), ShownResolution.X, ShownResolution.Y));
	const bool bRecommended = ShownResolution == Settings.GetMonitorResolution();
	ResolutionText->SetText(bRecommended ? FText::Format(LOCTEXT("Recommended", "{0} (권장)"), SizeText) : SizeText);
	SmallerButton->SetIsEnabled(!bBorderless && !bChecking);
	LargerButton->SetIsEnabled(!bBorderless && !bChecking);
	ApplyVideoButton->SetVisibility(bChecking ? ESlateVisibility::Collapsed : ESlateVisibility::Visible);
	KeepVideoButton->SetVisibility(bChecking ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
	RevertVideoButton->SetVisibility(bChecking ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
	VideoCheckRow->SetVisibility(bChanged || bChecking ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
	VideoNote->SetText(!bChecking ? LOCTEXT("VideoChanged", "고른 창 모드와 해상도로 바꿀까요?")
		: FText::Format(LOCTEXT("VideoCheck", "이 화면을 유지할까요? {0}초 뒤에 되돌아갑니다"), FText::AsNumber(FMath::CeilToInt32(VideoTimeLeft))));
}

void URootSettingsWidget::StartKeyChange(ERootKey Key)
{
	ChangingKey = Key;
	FootText->SetText(LOCTEXT("PressKey", "새로 쓸 키나 마우스 버튼을 누르세요. ESC를 누르면 그만둡니다"));
	RefreshKeys();
	SetKeyboardFocus();
}

void URootSettingsWidget::FinishKeyChange(const FKey& NewKey)
{
	if (!FRootKeys::CanUse(NewKey))
	{
		FootText->SetText(LOCTEXT("CannotUse", "그 키는 쓸 수 없습니다. 다른 키를 누르세요"));
		return;
	}

	const ERootKey ChangedKey = ChangingKey;
	const ERootKey SwappedKey = FRootKeys::Set(ChangedKey, NewKey);
	CancelKeyChange();
	URootUserSettings::Get().SaveSettings();
	if (SwappedKey != ERootKey::Count)
	{
		FootText->SetText(FText::Format(LOCTEXT("Swapped", "이미 쓰던 키라서 서로 바꿨습니다.  {0}: {1}"),
			FRootKeys::GetActionName(SwappedKey), FRootKeys::GetKeyName(SwappedKey)));
	}
}

void URootSettingsWidget::CancelKeyChange()
{
	ChangingKey = ERootKey::Count;
	RefreshKeys();
	SetHoveredRow(HoveredRow);
}

void URootSettingsWidget::RefreshKeys()
{
	for (int32 Index = 0; Index < KeyButtons.Num(); ++Index)
	{
		const ERootKey Key = static_cast<ERootKey>(Index);
		const bool bChanging = Key == ChangingKey;
		KeyButtons[Index]->SetText(bChanging ? LOCTEXT("Waiting", "키를 누르세요") : FRootKeys::GetKeyName(Key));
		StyleKey(*KeyButtons[Index], bChanging);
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
