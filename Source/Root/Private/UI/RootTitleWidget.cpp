#include "UI/RootTitleWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/Image.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Engine/Texture2D.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Player/RootPlayerController.h"
#include "UI/RootButton.h"
#include "UI/RootSettingsWidget.h"
#include "UI/RootUIStyle.h"
#include "UObject/ConstructorHelpers.h"

#define LOCTEXT_NAMESPACE "RootTitleWidget"

namespace
{
	const FVector2D RootLogoSize(560.0, 210.0);
	constexpr int32 RootTitleSettingsZOrder = 30;
}

URootTitleWidget::URootTitleWidget(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	static ConstructorHelpers::FObjectFinder<UTexture2D> LogoFinder(TEXT("/Game/Root/Art/UI/T_UI_Logo"));
	static ConstructorHelpers::FObjectFinder<UTexture2D> ShadeFinder(TEXT("/Game/Root/Art/UI/T_UI_TitleShade"));
	LogoTexture = LogoFinder.Object;
	ShadeTexture = ShadeFinder.Object;
}

void URootTitleWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	UCanvasPanel* Canvas = WidgetTree->ConstructWidget<UCanvasPanel>();
	WidgetTree->RootWidget = Canvas;

	UImage* Shade = WidgetTree->ConstructWidget<UImage>();
	Shade->SetBrushFromTexture(ShadeTexture);
	Shade->SetVisibility(ESlateVisibility::HitTestInvisible);
	UCanvasPanelSlot* ShadeSlot = Canvas->AddChildToCanvas(Shade);
	ShadeSlot->SetAnchors(FAnchors(0.0f, 0.0f, 0.6f, 1.0f));
	ShadeSlot->SetOffsets(FMargin(0.0f));

	UImage* Logo = WidgetTree->ConstructWidget<UImage>();
	Logo->SetBrushFromTexture(LogoTexture);
	Logo->SetVisibility(ESlateVisibility::HitTestInvisible);
	UCanvasPanelSlot* LogoSlot = Canvas->AddChildToCanvas(Logo);
	LogoSlot->SetAnchors(FAnchors(0.0f, 0.5f));
	LogoSlot->SetPosition(FVector2D(100.0, -420.0));
	LogoSlot->SetSize(RootLogoSize);

	UTextBlock* Subtitle = URootUIStyle::CreateText(*WidgetTree, LOCTEXT("Subtitle", "잠든 거신의 머리 위, 태엽 농장"), 24);
	Subtitle->SetShadowOffset(FVector2D(1.0, 2.0));
	Subtitle->SetShadowColorAndOpacity(FLinearColor(0.0f, 0.0f, 0.0f, 0.7f));
	UCanvasPanelSlot* SubtitleSlot = Canvas->AddChildToCanvas(Subtitle);
	SubtitleSlot->SetAnchors(FAnchors(0.0f, 0.5f));
	SubtitleSlot->SetPosition(FVector2D(124.0, -196.0));
	SubtitleSlot->SetAutoSize(true);

	Menu = WidgetTree->ConstructWidget<UVerticalBox>();
	UCanvasPanelSlot* MenuSlot = Canvas->AddChildToCanvas(Menu);
	MenuSlot->SetAnchors(FAnchors(0.0f, 0.5f));
	MenuSlot->SetPosition(FVector2D(116.0, -100.0));
	MenuSlot->SetSize(FVector2D(400.0, 480.0));
}

void URootTitleWidget::NativeConstruct()
{
	Super::NativeConstruct();

	ShowMainMenu();
}

void URootTitleWidget::AddMenuButton(const FText& Text, TFunction<void()> OnPressed)
{
	UVerticalBoxSlot* ButtonSlot = Menu->AddChildToVerticalBox(URootButton::Create(*WidgetTree, Text, 24, MoveTemp(OnPressed)));
	ButtonSlot->SetPadding(FMargin(0.0f, 0.0f, 0.0f, 14.0f));
}

void URootTitleWidget::ShowMainMenu()
{
	Menu->ClearChildren();

	const auto StartGame = [this](bool bNewGame)
	{
		if (ARootPlayerController* PlayerController = Cast<ARootPlayerController>(GetOwningPlayer()))
		{
			PlayerController->LeaveTitle(bNewGame);
		}
	};

	if (SavedDay > 0)
	{
		AddMenuButton(FText::Format(LOCTEXT("Continue", "이어 하기 ({0}일째)"), FText::AsNumber(SavedDay)), [StartGame]()
		{
			StartGame(false);
		});
	}
	AddMenuButton(LOCTEXT("NewGame", "새로 시작"), [this, StartGame]()
	{
		if (SavedDay > 0)
		{
			ShowRestartMenu();
		}
		else
		{
			StartGame(true);
		}
	});
	AddMenuButton(LOCTEXT("Settings", "설정"), [this]()
	{
		OpenSettings();
	});
	AddMenuButton(LOCTEXT("Quit", "종료"), [this]()
	{
		UKismetSystemLibrary::QuitGame(this, GetOwningPlayer(), EQuitPreference::Quit, false);
	});
}

void URootTitleWidget::ShowRestartMenu()
{
	Menu->ClearChildren();

	UTextBlock* Question = URootUIStyle::CreateText(*WidgetTree,
		LOCTEXT("RestartQuestion", "지금까지의 저장을 지우고\n처음부터 시작할까요?"), 24);
	Menu->AddChildToVerticalBox(Question)->SetPadding(FMargin(4.0f, 0.0f, 0.0f, 18.0f));

	AddMenuButton(LOCTEXT("RestartNo", "돌아가기"), [this]()
	{
		ShowMainMenu();
	});
	AddMenuButton(LOCTEXT("RestartYes", "지우고 새로 시작"), [this]()
	{
		if (ARootPlayerController* PlayerController = Cast<ARootPlayerController>(GetOwningPlayer()))
		{
			PlayerController->LeaveTitle(true);
		}
	});
}

void URootTitleWidget::OpenSettings()
{
	URootSettingsWidget* Settings = CreateWidget<URootSettingsWidget>(GetOwningPlayer(), URootSettingsWidget::StaticClass());
	Settings->SetOnClosed([this, Settings]()
	{
		Settings->RemoveFromParent();
		SetVisibility(ESlateVisibility::SelfHitTestInvisible);
	});
	SetVisibility(ESlateVisibility::Collapsed);
	Settings->AddToViewport(RootTitleSettingsZOrder);
}

#undef LOCTEXT_NAMESPACE
