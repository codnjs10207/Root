#include "UI/RootIntroWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/Image.h"
#include "Components/Overlay.h"
#include "Components/OverlaySlot.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Engine/Texture2D.h"
#include "UI/RootUIStyle.h"
#include "UObject/ConstructorHelpers.h"

#define LOCTEXT_NAMESPACE "RootIntroWidget"

namespace
{
	// 가운데 그림의 가로세로 비율. 화면이 이보다 넓으면 띠가 가늘어지고, 자막이 놓일 만큼은 남김
	constexpr double RootPictureAspect = 2.39;
	constexpr float RootMinBarHeight = 84.0f;

	constexpr int32 RootIntroCaptionSize = 34;
	constexpr int32 RootIntroSkipSize = 16;

	// 글자 그림(1456x580)의 크기와, 그 안에서 태엽의 가운데와 크기
	const FVector2D RootIntroLogoSize(864.0, 344.0);
	const FVector2D RootIntroLogoGearCenter = FVector2D(954.0, 259.0) * (RootIntroLogoSize.X / 1456.0);
	constexpr double RootIntroLogoGearSize = 400.0 * 864.0 / 1456.0;

	// 로고의 가운데가 놓이는 자리. 화면의 비율
	const FVector2D RootIntroLogoAnchor(0.74, 0.40);

	// 떠오르는 동안 태엽이 도는 각도와 로고가 올라오는 거리
	constexpr float RootIntroLogoGearTurn = 90.0f;
	constexpr float RootIntroLogoRise = 26.0f;
}

URootIntroWidget::URootIntroWidget(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	static ConstructorHelpers::FObjectFinder<UTexture2D> LogoFinder(TEXT("/Game/Root/Art/UI/T_UI_LogoLetters"));
	static ConstructorHelpers::FObjectFinder<UTexture2D> LogoGearFinder(TEXT("/Game/Root/Art/UI/T_UI_LogoGear"));
	LogoTexture = LogoFinder.Object;
	LogoGearTexture = LogoGearFinder.Object;
}

void URootIntroWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	UCanvasPanel* Canvas = WidgetTree->ConstructWidget<UCanvasPanel>();
	WidgetTree->RootWidget = Canvas;

	const auto AddText = [this](UOverlay& Bar, int32 FontSize, EHorizontalAlignment Alignment)
	{
		UTextBlock* Text = URootUIStyle::CreateText(*WidgetTree, FText::GetEmpty(), FontSize);
		Text->SetRenderOpacity(0.0f);
		UOverlaySlot* TextSlot = Bar.AddChildToOverlay(Text);
		TextSlot->SetHorizontalAlignment(Alignment);
		TextSlot->SetVerticalAlignment(VAlign_Center);
		TextSlot->SetPadding(FMargin(48.0f, 0.0f));
		return Text;
	};

	for (const float Edge : { 0.0f, 1.0f })
	{
		UImage* Black = WidgetTree->ConstructWidget<UImage>();
		Black->SetColorAndOpacity(FLinearColor::Black);
		UOverlay* Content = WidgetTree->ConstructWidget<UOverlay>();
		UOverlaySlot* BlackSlot = Content->AddChildToOverlay(Black);
		BlackSlot->SetHorizontalAlignment(HAlign_Fill);
		BlackSlot->SetVerticalAlignment(VAlign_Fill);
		if (Edge > 0.0f)
		{
			CaptionText = AddText(*Content, RootIntroCaptionSize, HAlign_Center);
			SkipText = AddText(*Content, RootIntroSkipSize, HAlign_Right);
			SkipText->SetText(LOCTEXT("Skip", "스페이스바: 건너뛰기"));
		}

		USizeBox* Bar = WidgetTree->ConstructWidget<USizeBox>();
		Bar->AddChild(Content);
		UCanvasPanelSlot* BarSlot = Canvas->AddChildToCanvas(Bar);
		BarSlot->SetAnchors(FAnchors(0.0f, Edge, 1.0f, Edge));
		BarSlot->SetAlignment(FVector2D(0.0, Edge));
		BarSlot->SetOffsets(FMargin(0.0f));
		BarSlot->SetAutoSize(true);
		Bars.Add(Bar);
	}

	// 태엽을 글자 뒤에 놓고 둘을 함께 움직임
	Logo = WidgetTree->ConstructWidget<UOverlay>();
	const auto AddPicture = [this](UTexture2D* Texture, const FVector2D& Size, const FMargin& Margin)
	{
		UImage* Picture = WidgetTree->ConstructWidget<UImage>();
		Picture->SetBrushFromTexture(Texture);
		URootUIStyle::SetImageSize(*Picture, Size);
		UOverlaySlot* PictureSlot = Logo->AddChildToOverlay(Picture);
		PictureSlot->SetHorizontalAlignment(HAlign_Left);
		PictureSlot->SetVerticalAlignment(VAlign_Top);
		PictureSlot->SetPadding(Margin);
		return Picture;
	};
	const FVector2D GearCorner = RootIntroLogoGearCenter - FVector2D(RootIntroLogoGearSize * 0.5);
	LogoGear = AddPicture(LogoGearTexture, FVector2D(RootIntroLogoGearSize), FMargin(static_cast<float>(GearCorner.X), static_cast<float>(GearCorner.Y), 0.0f, 0.0f));
	AddPicture(LogoTexture, RootIntroLogoSize, FMargin(0.0f));

	UCanvasPanelSlot* LogoSlot = Canvas->AddChildToCanvas(Logo);
	LogoSlot->SetAnchors(FAnchors(static_cast<float>(RootIntroLogoAnchor.X), static_cast<float>(RootIntroLogoAnchor.Y)));
	LogoSlot->SetAlignment(FVector2D(0.5, 0.5));
	LogoSlot->SetAutoSize(true);
	SetLogo(0.0f);

	SetVisibility(ESlateVisibility::HitTestInvisible);
}

void URootIntroWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	// 창의 크기를 바꿔도 띠가 맞게 함
	const FVector2D Size = MyGeometry.GetLocalSize();
	const float Height = FMath::Max(static_cast<float>((Size.Y - Size.X / RootPictureAspect) * 0.5), RootMinBarHeight);
	if (!FMath::IsNearlyEqual(Height, BarHeight, 0.5f))
	{
		BarHeight = Height;
		for (USizeBox* Bar : Bars)
		{
			Bar->SetHeightOverride(BarHeight);
		}
	}
}

void URootIntroWidget::SetCaption(const FText& Caption)
{
	CaptionText->SetText(Caption);
}

void URootIntroWidget::SetCaptionOpacity(float Opacity)
{
	CaptionText->SetRenderOpacity(Opacity);
}

void URootIntroWidget::SetLogo(float Progress)
{
	const float Eased = FMath::InterpEaseOut(0.0f, 1.0f, Progress, 3.0f);
	Logo->SetVisibility(Progress > 0.0f ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	Logo->SetRenderOpacity(FMath::SmoothStep(0.0f, 1.0f, Progress));
	Logo->SetRenderTranslation(FVector2D(0.0, RootIntroLogoRise * (1.0f - Eased)));
	LogoGear->SetRenderTransformAngle(RootIntroLogoGearTurn * (Eased - 1.0f));
}

void URootIntroWidget::SetSkipOpacity(float Opacity)
{
	SkipText->SetRenderOpacity(Opacity);
}

#undef LOCTEXT_NAMESPACE
