#include "UI/RootTitleWidget.h"

#include "Audio/RootAudioSubsystem.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Button.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/Image.h"
#include "Components/Overlay.h"
#include "Components/OverlaySlot.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Dungeon/RootTitan.h"
#include "Engine/Engine.h"
#include "Engine/Texture2D.h"
#include "EngineUtils.h"
#include "GameFramework/Character.h"
#include "Player/RootPlayerController.h"
#include "Player/RootPortraitStudio.h"
#include "Save/RootSaveSlots.h"
#include "UI/RootButton.h"
#include "UI/RootSavesWidget.h"
#include "UI/RootSettingsWidget.h"
#include "UI/RootUIMotion.h"
#include "UI/RootUIStyle.h"
#include "UObject/ConstructorHelpers.h"

#define LOCTEXT_NAMESPACE "RootTitleWidget"

namespace
{
	const FVector2D RootLogoSize(864.0, 344.0);
	const FVector2D RootLogoPosition(33.0, -455.0);
	constexpr int32 RootTitleWindowZOrder = 30;
	constexpr int32 RootTitleLeavingZOrder = 29;

	// 로고 그림에서 태엽의 가운데와 태엽 그림의 크기. 로고 그림은 1456x580
	const FVector2D RootLogoGearCenter = RootLogoPosition + FVector2D(954.0, 259.0) * (RootLogoSize.X / 1456.0);
	constexpr double RootLogoGearSize = 512.0 * 864.0 / 1456.0;
	constexpr double RootLogoGearButtonSize = 196.0;

	constexpr int32 RootLogoGearFlyHits = 30;

	// 다 날아가는 데 걸리는 시간과, 처음보다 멀어진 거리. 처음 거리를 1로 봄
	constexpr float RootLogoGearFlyTime = 2.2f;
	constexpr float RootLogoGearFlyDepth = 6.5f;

	// 화면에 그리는 포물선. 옆으로 가는 거리와 위로 솟는 빠르기, 떨어지는 빠르기
	constexpr float RootLogoGearFlySide = 272.0f;
	constexpr float RootLogoGearFlyLift = 880.0f;
	constexpr float RootLogoGearFlyFall = 1003.0f;

	// 돌아간 각도와, 앞뒤로 기우뚱하는 각도(도)
	constexpr float RootLogoGearFlySpin = 330.0f;
	constexpr float RootLogoGearFlyTilt = 52.0f;

	// 안개에 물드는 빠르기와 색, 안개 속으로 사라지기 시작하는 때
	constexpr float RootLogoGearHazeRate = 1.7f;
	const FLinearColor RootLogoGearHaze(0.15f, 0.20f, 0.27f);
	constexpr float RootLogoGearFadeStart = 0.78f;

	constexpr int32 RootMenuFontSize = 39;
	constexpr float RootMenuRowHeight = 78.0f;
	constexpr float RootMenuGearSize = 50.0f;
	constexpr float RootMenuGearGap = 20.0f;

	// 버튼이 태엽과 글자 바깥으로 나오는 길이. 붓 자국은 오른쪽으로 더 나오지만, 그 자리의 구름을 누를 수 있게 버튼에는 넣지 않음
	const FMargin RootMenuRowPadding(21.0f, 0.0f, 24.0f, 0.0f);
	constexpr float RootMenuBrushOverhang = 110.0f;
	const FVector2D RootMenuBrushSize(480.0, 80.0);

	// 글자 길이가 달라도 붓 자국의 양 끝 모양은 그대로 두고 가운데만 늘임
	const FMargin RootMenuBrushEdge(0.08f, 0.5f, 0.27f, 0.5f);
	const FLinearColor RootMenuBrushColor = FLinearColor::FromSRGBColor(FColor(240, 226, 196));
	const FLinearColor RootMenuPressedColor = FLinearColor::FromSRGBColor(FColor(24, 104, 120));
	const FLinearColor RootMenuInkColor = FLinearColor::FromSRGBColor(FColor(30, 42, 56));
	constexpr float RootMenuHighlightSpeed = 6.0f;
	constexpr float RootMenuPressSpeed = 16.0f;
	constexpr float RootMenuGearSpin = 40.0f;

	// 누른 색을 보여 주고 다음 화면으로 넘어가기까지의 시간
	constexpr float RootMenuActionDelay = 0.18f;

	// 판 없이 내용만 보이게 함
	void HideButtonPlate(UButton& Button)
	{
		FSlateBrush EmptyBrush;
		EmptyBrush.DrawAs = ESlateBrushDrawType::NoDrawType;
		FButtonStyle ButtonStyle = Button.GetStyle();
		ButtonStyle.SetNormal(EmptyBrush);
		ButtonStyle.SetHovered(EmptyBrush);
		ButtonStyle.SetPressed(EmptyBrush);
		ButtonStyle.SetDisabled(EmptyBrush);
		ButtonStyle.SetNormalPadding(FMargin(0.0f));
		ButtonStyle.SetPressedPadding(FMargin(0.0f));
		Button.SetStyle(ButtonStyle);
	}
}

URootTitleWidget::URootTitleWidget(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	static ConstructorHelpers::FObjectFinder<UTexture2D> LogoFinder(TEXT("/Game/Root/Art/UI/T_UI_LogoLetters"));
	static ConstructorHelpers::FObjectFinder<UTexture2D> LogoGearFinder(TEXT("/Game/Root/Art/UI/T_UI_LogoGear"));
	static ConstructorHelpers::FObjectFinder<UTexture2D> ShadeFinder(TEXT("/Game/Root/Art/UI/T_UI_TitleShade"));
	static ConstructorHelpers::FObjectFinder<UTexture2D> GearFinder(TEXT("/Game/Root/Art/UI/T_UI_MenuGear"));
	static ConstructorHelpers::FObjectFinder<UTexture2D> LightGearFinder(TEXT("/Game/Root/Art/UI/T_UI_MenuGearLight"));
	static ConstructorHelpers::FObjectFinder<UTexture2D> BrushFinder(TEXT("/Game/Root/Art/UI/T_UI_MenuBrush"));
	LogoTexture = LogoFinder.Object;
	LogoGearTexture = LogoGearFinder.Object;
	ShadeTexture = ShadeFinder.Object;
	GearTexture = GearFinder.Object;
	LightGearTexture = LightGearFinder.Object;
	BrushTexture = BrushFinder.Object;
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

	UButton* SceneButton = WidgetTree->ConstructWidget<UButton>();
	HideButtonPlate(*SceneButton);
	SceneButton->OnClicked.AddDynamic(this, &URootTitleWidget::HandleSceneClicked);
	UCanvasPanelSlot* SceneSlot = Canvas->AddChildToCanvas(SceneButton);
	SceneSlot->SetAnchors(FAnchors(0.0f, 0.0f, 1.0f, 1.0f));
	SceneSlot->SetOffsets(FMargin(0.0f));

	const auto PlaceLogoGear = [Canvas](UWidget& Widget, double Size)
	{
		UCanvasPanelSlot* GearSlot = Canvas->AddChildToCanvas(&Widget);
		GearSlot->SetAnchors(FAnchors(0.0f, 0.5f));
		GearSlot->SetAlignment(FVector2D(0.5, 0.5));
		GearSlot->SetPosition(RootLogoGearCenter);
		GearSlot->SetSize(FVector2D(Size));
	};

	// 뒤로 날아갈 때 글자와 메뉴 뒤로 지나가도록 먼저 놓음
	LogoGear = WidgetTree->ConstructWidget<UImage>();
	LogoGear->SetBrushFromTexture(LogoGearTexture);
	LogoGear->SetVisibility(ESlateVisibility::HitTestInvisible);
	PlaceLogoGear(*LogoGear, RootLogoGearSize);

	UImage* Logo = WidgetTree->ConstructWidget<UImage>();
	Logo->SetBrushFromTexture(LogoTexture);
	Logo->SetVisibility(ESlateVisibility::HitTestInvisible);
	UCanvasPanelSlot* LogoSlot = Canvas->AddChildToCanvas(Logo);
	LogoSlot->SetAnchors(FAnchors(0.0f, 0.5f));
	LogoSlot->SetPosition(RootLogoPosition);
	LogoSlot->SetSize(RootLogoSize);

	Menu = WidgetTree->ConstructWidget<UVerticalBox>();
	UCanvasPanelSlot* MenuSlot = Canvas->AddChildToCanvas(Menu);
	MenuSlot->SetAnchors(FAnchors(0.0f, 0.5f));
	MenuSlot->SetPosition(FVector2D(130.0, -37.0));
	MenuSlot->SetSize(FVector2D(700.0, 520.0));

	UButton* LogoGearButton = WidgetTree->ConstructWidget<UButton>();
	HideButtonPlate(*LogoGearButton);
	LogoGearButton->OnClicked.AddDynamic(this, &URootTitleWidget::HandleLogoGearClicked);
	PlaceLogoGear(*LogoGearButton, RootLogoGearButtonSize);
}

void URootTitleWidget::NativeConstruct()
{
	Super::NativeConstruct();

	if (const ACharacter* Character = Cast<ACharacter>(GetOwningPlayerPawn()))
	{
		ARootPortraitStudio::Prepare(*Character);
	}
	ShowMainMenu();
}

void URootTitleWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	UpdateLogoGear(InDeltaTime);
	for (FMenuItem& Item : MenuItems)
	{
		const URootButton* Button = Item.Button.Get();
		UImage* Gear = Item.Gear.Get();
		if (!Button || !Gear)
		{
			continue;
		}

		const bool bPending = PendingAction && PendingButton == Button;
		const bool bHighlighted = bPending || (Button->IsHovered() && !PendingAction);
		const bool bPressed = bPending || (Button->IsPressed() && !PendingAction);
		Item.Highlight = FMath::FInterpConstantTo(Item.Highlight, bHighlighted ? 1.0f : 0.0f, InDeltaTime, RootMenuHighlightSpeed);
		Item.Press = FMath::FInterpConstantTo(Item.Press, bPressed ? 1.0f : 0.0f, InDeltaTime, RootMenuPressSpeed);
		if (Item.Highlight > 0.0f)
		{
			Gear->SetRenderTransformAngle(FMath::Fmod(Gear->GetRenderTransformAngle() + RootMenuGearSpin * InDeltaTime, 360.0f));
		}
		ApplyHighlight(Item);
	}

	if (PendingAction)
	{
		PendingTime -= InDeltaTime;
		if (PendingTime <= 0.0f)
		{
			// 동작이 메뉴나 이 화면을 지울 수 있으므로 먼저 비우고 마지막에 실행
			const TFunction<void()> Action = MoveTemp(PendingAction);
			PendingAction = nullptr;
			PendingButton.Reset();
			Action();
		}
	}
}

void URootTitleWidget::ApplyHighlight(const FMenuItem& Item) const
{
	const float Eased = FMath::InterpEaseOut(0.0f, 1.0f, Item.Highlight, 2.0f);
	if (UImage* Gear = Item.Gear.Get())
	{
		Gear->SetRenderOpacity(Eased);
		Gear->SetBrushResourceObject(Item.Press > 0.5f ? LightGearTexture : GearTexture);
	}
	if (UImage* Brush = Item.Brush.Get())
	{
		Brush->SetRenderOpacity(Item.Highlight > 0.0f ? 1.0f : 0.0f);
		Brush->SetRenderScale(FVector2D(Eased, 1.0));
		Brush->SetColorAndOpacity(FMath::Lerp(RootMenuBrushColor, RootMenuPressedColor, Item.Press));
	}
	if (UTextBlock* Label = Item.Label.Get())
	{
		// 크림색 위에서는 짙은 글자, 청록색 위와 평소에는 밝은 글자
		const float Ink = Eased * (1.0f - Item.Press);
		Label->SetColorAndOpacity(FSlateColor(FMath::Lerp(URootUIStyle::GetTextColor(), RootMenuInkColor, Ink)));
		Label->SetShadowColorAndOpacity(FLinearColor(0.0f, 0.0f, 0.0f, 0.6f * (1.0f - Eased)));
	}
}

void URootTitleWidget::ClearMenu()
{
	Menu->ClearChildren();
	MenuItems.Reset();
}

void URootTitleWidget::AddMenuButton(const FText& Text, TFunction<void()> OnPressed)
{
	UTextBlock* Label = URootUIStyle::CreateText(*WidgetTree, Text, RootMenuFontSize);
	URootUIStyle::ApplyTitle(*Label);
	Label->SetShadowOffset(FVector2D(1.5, 3.0));

	UImage* Gear = URootUIStyle::CreateImage(*WidgetTree, GearTexture, RootMenuGearSize);

	UHorizontalBox* Row = WidgetTree->ConstructWidget<UHorizontalBox>();
	UHorizontalBoxSlot* GearSlot = Row->AddChildToHorizontalBox(Gear);
	GearSlot->SetVerticalAlignment(VAlign_Center);
	GearSlot->SetPadding(FMargin(0.0f, 0.0f, RootMenuGearGap, 0.0f));
	Row->AddChildToHorizontalBox(Label)->SetVerticalAlignment(VAlign_Center);

	FSlateBrush PaintBrush;
	PaintBrush.SetResourceObject(BrushTexture);
	PaintBrush.DrawAs = ESlateBrushDrawType::Box;
	PaintBrush.ImageSize = RootMenuBrushSize;
	PaintBrush.Margin = RootMenuBrushEdge;

	// 왼쪽에서 오른쪽으로 칠해짐. 폭은 글자가 정하므로 캔버스에 담아 원래 크기를 숨김
	UImage* Brush = WidgetTree->ConstructWidget<UImage>();
	Brush->SetBrush(PaintBrush);
	Brush->SetRenderTransformPivot(FVector2D(0.0, 0.5));
	UCanvasPanel* BrushArea = WidgetTree->ConstructWidget<UCanvasPanel>();
	UCanvasPanelSlot* BrushSlot = BrushArea->AddChildToCanvas(Brush);
	BrushSlot->SetAnchors(FAnchors(0.0f, 0.0f, 1.0f, 1.0f));
	BrushSlot->SetOffsets(FMargin(0.0f, 0.0f, -RootMenuBrushOverhang, 0.0f));

	UOverlay* RowArea = WidgetTree->ConstructWidget<UOverlay>();
	UOverlaySlot* BrushAreaSlot = RowArea->AddChildToOverlay(BrushArea);
	BrushAreaSlot->SetHorizontalAlignment(HAlign_Fill);
	BrushAreaSlot->SetVerticalAlignment(VAlign_Fill);
	UOverlaySlot* RowSlot = RowArea->AddChildToOverlay(Row);
	RowSlot->SetPadding(RootMenuRowPadding);
	RowSlot->SetVerticalAlignment(VAlign_Center);

	USizeBox* RowBox = WidgetTree->ConstructWidget<USizeBox>();
	RowBox->SetHeightOverride(RootMenuRowHeight);
	RowBox->AddChild(RowArea);

	// 눌린 버튼은 만든 뒤에야 알 수 있으므로 메뉴의 순서로 찾음
	const int32 ItemIndex = MenuItems.Num();
	URootButton* Button = URootButton::CreateWithContent(*WidgetTree, *RowBox, FMargin(0.0f),
		[this, ItemIndex, Action = MoveTemp(OnPressed)]()
	{
		if (!PendingAction && MenuItems.IsValidIndex(ItemIndex))
		{
			PendingAction = Action;
			PendingButton = MenuItems[ItemIndex].Button;
			PendingTime = RootMenuActionDelay;
		}
	});
	Button->SetRenderTransformPivot(FVector2D(0.0, 0.5));
	HideButtonPlate(*Button);

	UVerticalBoxSlot* ButtonSlot = Menu->AddChildToVerticalBox(Button);
	ButtonSlot->SetHorizontalAlignment(HAlign_Left);
	ButtonSlot->SetPadding(FMargin(0.0f, 0.0f, 0.0f, 30.0f));

	FMenuItem& Item = MenuItems.AddDefaulted_GetRef();
	Item.Button = Button;
	Item.Gear = Gear;
	Item.Brush = Brush;
	Item.Label = Label;
	ApplyHighlight(Item);
}

void URootTitleWidget::ShowMainMenu()
{
	ClearMenu();

	if (!URootSaveSlots::Get(*this).GetSaves().IsEmpty())
	{
		AddMenuButton(LOCTEXT("Continue", "이어 하기"), [this]()
		{
			OpenSaves(false);
		});
	}
	AddMenuButton(LOCTEXT("NewGame", "새로 시작"), [this]()
	{
		OpenSaves(true);
	});
	AddMenuButton(LOCTEXT("Settings", "설정"), [this]()
	{
		OpenSettings();
	});
	AddMenuButton(LOCTEXT("Quit", "종료"), [this]()
	{
		if (ARootPlayerController* PlayerController = Cast<ARootPlayerController>(GetOwningPlayer()))
		{
			PlayerController->LeaveGame();
		}
	});
}

void URootTitleWidget::HandleSceneClicked()
{
	const APlayerController* PlayerController = GetOwningPlayer();
	FVector Location;
	FVector Direction;
	if (PlayerController && PlayerController->DeprojectMousePositionToWorld(Location, Direction))
	{
		if (TActorIterator<ARootTitan> Titan(GetWorld()); Titan)
		{
			Titan->TouchTitle(Direction);
		}
	}
}

void URootTitleWidget::HandleLogoGearClicked()
{
	// 날아가기 전까지는 눌러도 움직임과 소리가 없음
	if (LogoGearFlyAge < 0.0f && ++LogoGearHits >= RootLogoGearFlyHits)
	{
		LogoGearFlyAge = 0.0f;
		URootAudioSubsystem::Play(this, ERootSound::Dash, 0.7f);
	}
}

void URootTitleWidget::UpdateLogoGear(float DeltaTime)
{
	if (LogoGearFlyAge < 0.0f || LogoGearFlyAge >= RootLogoGearFlyTime)
	{
		return;
	}

	LogoGearFlyAge += DeltaTime;

	// 메모리 정리가 날아가는 도중에 끼어들지 않게 끝난 뒤로 미룸
	GEngine->DelayGarbageCollection();
	const float Progress = FMath::Min(LogoGearFlyAge / RootLogoGearFlyTime, 1.0f);

	// 멀어질수록 작아지고, 화면에서 움직이는 빠르기도 느려짐
	const float Scale = 1.0f / (1.0f + RootLogoGearFlyDepth * FMath::Pow(Progress, 1.2f));
	const float Travel = 1.0f - FMath::Pow(1.0f - Progress, 1.5f);
	const FVector2D Offset(RootLogoGearFlySide * Travel, (RootLogoGearFlyFall * Travel - RootLogoGearFlyLift) * Travel);
	const float Tilt = FMath::DegreesToRadians(RootLogoGearFlyTilt * FMath::Sin(Progress * 7.0f));
	const float Haze = 1.0f - FMath::Exp(-RootLogoGearHazeRate * Progress);
	LogoGear->SetRenderTranslation(Offset);
	LogoGear->SetRenderTransformAngle(-RootLogoGearFlySpin * Progress);
	LogoGear->SetRenderScale(FVector2D(Scale * FMath::Cos(Tilt), Scale));
	LogoGear->SetColorAndOpacity(FMath::Lerp(FLinearColor::White, RootLogoGearHaze, Haze));
	LogoGear->SetRenderOpacity(1.0f - FMath::SmoothStep(RootLogoGearFadeStart, 1.0f, Progress));
}

void URootTitleWidget::OpenSettings()
{
	URootSettingsWidget* Settings = CreateWidget<URootSettingsWidget>(GetOwningPlayer(), URootSettingsWidget::StaticClass());
	Settings->SetOnClosed([this, Settings]()
	{
		URootUIMotion::CloseWidget(*Settings, RootTitleLeavingZOrder);
		URootUIMotion::Show(*this, true, ESlateVisibility::SelfHitTestInvisible);
	});
	URootUIMotion::Show(*this, false);
	Settings->AddToViewport(RootTitleWindowZOrder);
	URootUIMotion::OpenWindows(*Settings);
	URootUIMotion::Play(*Settings, ERootMotion::Fade);
}

void URootTitleWidget::OpenSaves(bool bNewGame)
{
	URootSavesWidget* Saves = CreateWidget<URootSavesWidget>(GetOwningPlayer(), URootSavesWidget::StaticClass());
	Saves->SetStartsNewGame(bNewGame);
	Saves->SetOnClosed([this, Saves]()
	{
		// 세이브를 모두 지웠으면 이어 하기도 없앰
		URootUIMotion::CloseWidget(*Saves, RootTitleLeavingZOrder);
		URootUIMotion::Show(*this, true, ESlateVisibility::SelfHitTestInvisible);
		ShowMainMenu();
	});
	URootUIMotion::Show(*this, false);
	Saves->AddToViewport(RootTitleWindowZOrder);
	URootUIMotion::Play(*Saves, ERootMotion::Fade);
}

#undef LOCTEXT_NAMESPACE
