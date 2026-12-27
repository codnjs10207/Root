#include "UI/RootUIStyle.h"

#include "Audio/RootAudioSubsystem.h"
#include "Blueprint/UserWidget.h"
#include "Blueprint/WidgetTree.h"
#include "Brushes/SlateNoResource.h"
#include "Brushes/SlateRoundedBoxBrush.h"
#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/Image.h"
#include "Components/ProgressBar.h"
#include "Components/ScrollBox.h"
#include "Components/Slider.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Engine/FontFace.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "Fonts/CompositeFont.h"
#include "Styling/CoreStyle.h"
#include "Styling/SlateBrush.h"
#include "Styling/SlateTypes.h"
#include "UI/RootUIMotion.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	// 창의 내용이 모서리 톱니에 닿지 않는 간격
	constexpr float RootWindowPadding = 54.0f;
	constexpr float RootSlotPadding = 4.0f;
	const FMargin RootPlatePadding(20.0f, 6.0f);
	const FVector2D RootStoryWindowSize(1160.0, 560.0);
	constexpr float RootToolTipWidth = 340.0f;

	// 모서리는 그림의 크기 그대로 두고 가운데만 늘어나는 붓. EdgeSize는 모서리의 픽셀 크기
	FSlateBrush MakeBoxBrush(UTexture2D* Texture, const FVector2D& TextureSize, float EdgeSize,
		const FLinearColor& Tint = FLinearColor::White)
	{
		FSlateBrush Brush;
		Brush.SetResourceObject(Texture);
		Brush.DrawAs = ESlateBrushDrawType::Box;
		Brush.ImageSize = TextureSize;
		Brush.Margin = FMargin(EdgeSize / TextureSize.X, EdgeSize / TextureSize.Y);
		Brush.TintColor = FSlateColor(Tint);
		return Brush;
	}

	FSlateBrush MakeWindowBrush(UTexture2D* Texture)
	{
		return MakeBoxBrush(Texture, FVector2D(320.0, 320.0), 90.0f);
	}

	FSlateBrush MakePlateBrush(UTexture2D* Texture)
	{
		return MakeBoxBrush(Texture, FVector2D(96.0, 96.0), 20.0f);
	}

	// 아래쪽은 창의 테두리에 가려지는 자리라서 모서리가 없음
	FSlateBrush MakeTabBrush(UTexture2D* Texture)
	{
		const FVector2D TextureSize(128.0, 96.0);
		constexpr float EdgeSize = 24.0f;
		constexpr float BottomSize = 8.0f;
		FSlateBrush Brush = MakeBoxBrush(Texture, TextureSize, EdgeSize);
		Brush.Margin = FMargin(EdgeSize / TextureSize.X, EdgeSize / TextureSize.Y, EdgeSize / TextureSize.X, BottomSize / TextureSize.Y);
		return Brush;
	}

	TSharedPtr<const FCompositeFont> MakeFont(const UFontFace* Face)
	{
		const TSharedRef<FStandaloneCompositeFont> Font = MakeShared<FStandaloneCompositeFont>();
		Font->DefaultTypeface.Fonts.Emplace_GetRef(TEXT("Default")).Font = FFontData(Face);
		// "장마·뇌우"의 가운뎃점처럼 글꼴에 없는 글자는 엔진 기본 글꼴로 그림
		Font->FallbackTypeface.Typeface = FCoreStyle::GetDefaultFont()->DefaultTypeface;
		return Font;
	}

	UBorder* FindBorder(const UWidget& Content)
	{
		for (UPanelWidget* Parent = Content.GetParent(); Parent; Parent = Parent->GetParent())
		{
			if (UBorder* Border = Cast<UBorder>(Parent))
			{
				return Border;
			}
		}

		return nullptr;
	}

	UImage* AddBackdrop(UWidgetTree& WidgetTree, UCanvasPanel& Canvas, const FSlateBrush& Brush, int32 ZOrder)
	{
		UImage* Backdrop = WidgetTree.ConstructWidget<UImage>();
		Backdrop->SetBrush(Brush);
		Backdrop->SetVisibility(ESlateVisibility::HitTestInvisible);
		Canvas.AddChildToCanvas(Backdrop)->SetZOrder(ZOrder);
		return Backdrop;
	}
}

URootUIStyle::URootUIStyle()
{
	static ConstructorHelpers::FObjectFinder<UFontFace> FontFinder(TEXT("/Game/Root/Art/Fonts/RootBody"));
	static ConstructorHelpers::FObjectFinder<UFontFace> TitleFontFinder(TEXT("/Game/Root/Art/Fonts/RootTitle"));
	static ConstructorHelpers::FObjectFinder<UTexture2D> WindowFinder(TEXT("/Game/Root/Art/UI/T_UI_Window"));
	static ConstructorHelpers::FObjectFinder<UTexture2D> PlateFinder(TEXT("/Game/Root/Art/UI/T_UI_Plate"));
	static ConstructorHelpers::FObjectFinder<UTexture2D> SmallPlateFinder(TEXT("/Game/Root/Art/UI/T_UI_PlateSmall"));
	static ConstructorHelpers::FObjectFinder<UTexture2D> SlotFinder(TEXT("/Game/Root/Art/UI/T_UI_Slot"));
	static ConstructorHelpers::FObjectFinder<UTexture2D> ButtonFinder(TEXT("/Game/Root/Art/UI/T_UI_Button"));
	static ConstructorHelpers::FObjectFinder<UTexture2D> ButtonHoverFinder(TEXT("/Game/Root/Art/UI/T_UI_ButtonHover"));
	static ConstructorHelpers::FObjectFinder<UTexture2D> TabFinder(TEXT("/Game/Root/Art/UI/T_UI_Tab"));
	static ConstructorHelpers::FObjectFinder<UTexture2D> TabHoverFinder(TEXT("/Game/Root/Art/UI/T_UI_TabHover"));
	static ConstructorHelpers::FObjectFinder<UTexture2D> TabOnFinder(TEXT("/Game/Root/Art/UI/T_UI_TabOn"));
	static ConstructorHelpers::FObjectFinder<UTexture2D> BarBackFinder(TEXT("/Game/Root/Art/UI/T_UI_BarBack"));
	static ConstructorHelpers::FObjectFinder<UTexture2D> BarFillFinder(TEXT("/Game/Root/Art/UI/T_UI_BarFill"));
	static ConstructorHelpers::FObjectFinder<UTexture2D> SliderThumbFinder(TEXT("/Game/Root/Art/UI/T_UI_SliderThumb"));

	FontFace = FontFinder.Object;
	TitleFontFace = TitleFontFinder.Object;
	WindowTexture = WindowFinder.Object;
	PlateTexture = PlateFinder.Object;
	SmallPlateTexture = SmallPlateFinder.Object;
	SlotTexture = SlotFinder.Object;
	ButtonTexture = ButtonFinder.Object;
	ButtonHoverTexture = ButtonHoverFinder.Object;
	TabTexture = TabFinder.Object;
	TabHoverTexture = TabHoverFinder.Object;
	TabOnTexture = TabOnFinder.Object;
	BarBackTexture = BarBackFinder.Object;
	BarFillTexture = BarFillFinder.Object;
	SliderThumbTexture = SliderThumbFinder.Object;
}

FLinearColor URootUIStyle::GetTextColor()
{
	return FLinearColor::FromSRGBColor(FColor(242, 229, 200));
}

FLinearColor URootUIStyle::GetTitleColor()
{
	return FLinearColor::FromSRGBColor(FColor(236, 188, 108));
}

void URootUIStyle::ApplyFonts(const UWidgetTree& WidgetTree)
{
	WidgetTree.ForEachWidget([](UWidget* Widget)
	{
		if (UTextBlock* Text = Cast<UTextBlock>(Widget))
		{
			ApplyText(*Text);
		}
	});
}

void URootUIStyle::ApplyText(UTextBlock& Text)
{
	if (GetDefault<URootUIStyle>()->FontFace)
	{
		Text.SetFont(GetFont(FMath::RoundToInt32(Text.GetFont().Size)));
	}
}

FSlateFontInfo URootUIStyle::GetFont(int32 FontSize)
{
	const URootUIStyle* Style = GetDefault<URootUIStyle>();
	if (!Style->FontFace)
	{
		return FCoreStyle::GetDefaultFontStyle("Regular", FontSize);
	}

	// 종료할 때 엔진보다 늦게 지워지지 않도록 일부러 해제하지 않음
	static const TSharedPtr<const FCompositeFont>& Font = *new TSharedPtr<const FCompositeFont>(MakeFont(Style->FontFace));
	return FSlateFontInfo(Font, FontSize, TEXT("Default"));
}

UTextBlock* URootUIStyle::CreateText(UWidgetTree& WidgetTree, const FText& Text, int32 FontSize)
{
	UTextBlock* TextBlock = WidgetTree.ConstructWidget<UTextBlock>();
	TextBlock->SetText(Text);
	TextBlock->SetColorAndOpacity(FSlateColor(GetTextColor()));

	FSlateFontInfo Font = TextBlock->GetFont();
	Font.Size = FontSize;
	TextBlock->SetFont(Font);
	ApplyText(*TextBlock);
	return TextBlock;
}

void URootUIStyle::ApplyTitle(UTextBlock& Text)
{
	Text.SetColorAndOpacity(FSlateColor(GetTitleColor()));

	const URootUIStyle* Style = GetDefault<URootUIStyle>();
	if (!Style->TitleFontFace)
	{
		ApplyText(Text);
		return;
	}

	// 본문 글꼴과 같은 이유로 해제하지 않음
	static const TSharedPtr<const FCompositeFont>& Font = *new TSharedPtr<const FCompositeFont>(MakeFont(Style->TitleFontFace));
	Text.SetFont(FSlateFontInfo(Font, FMath::RoundToInt32(Text.GetFont().Size), TEXT("Default")));
}

void URootUIStyle::ApplyWindow(const UWidget& Content)
{
	UBorder* Border = FindBorder(Content);
	const URootUIStyle* Style = GetDefault<URootUIStyle>();
	if (!Border || !Style->WindowTexture)
	{
		return;
	}

	// 크기를 직접 정한 창은 틀이 두꺼워진 만큼 키워서 내용 자리를 지킴
	UCanvasPanelSlot* CanvasSlot = Cast<UCanvasPanelSlot>(Border->Slot);
	if (CanvasSlot && !CanvasSlot->GetAutoSize())
	{
		const FMargin OldPadding = Border->GetPadding();
		CanvasSlot->SetSize(CanvasSlot->GetSize() + FVector2D(
			RootWindowPadding * 2.0f - OldPadding.Left - OldPadding.Right,
			RootWindowPadding * 2.0f - OldPadding.Top - OldPadding.Bottom));
	}

	Border->SetBrush(MakeWindowBrush(Style->WindowTexture));
	Border->SetBrushColor(FLinearColor::White);
	Border->SetPadding(FMargin(RootWindowPadding));
}

TArray<UBorder*> URootUIStyle::FindWindows(const UUserWidget& Widget)
{
	TArray<UBorder*> Windows;
	const UTexture2D* WindowTexture = GetDefault<URootUIStyle>()->WindowTexture;
	if (Widget.WidgetTree && WindowTexture)
	{
		Widget.WidgetTree->ForEachWidget([&Windows, WindowTexture](UWidget* Child)
		{
			UBorder* Border = Cast<UBorder>(Child);
			if (Border && Border->Background.GetResourceObject() == WindowTexture)
			{
				Windows.Add(Border);
			}
		});
	}
	return Windows;
}

void URootUIStyle::ApplySlot(const UWidget& Content)
{
	UBorder* Border = FindBorder(Content);
	const URootUIStyle* Style = GetDefault<URootUIStyle>();
	if (!Border || !Style->SlotTexture)
	{
		return;
	}

	Border->SetBrush(MakeBoxBrush(Style->SlotTexture, FVector2D(96.0, 96.0), 16.0f));
	Border->SetBrushColor(FLinearColor::White);
	Border->SetPadding(FMargin(RootSlotPadding));
}

UBorder* URootUIStyle::CreateWindow(UWidgetTree& WidgetTree, UWidget& Content)
{
	UBorder* Border = WidgetTree.ConstructWidget<UBorder>();
	Border->SetContent(&Content);
	ApplyWindow(Content);
	return Border;
}

UBorder* URootUIStyle::CreateSlot(UWidgetTree& WidgetTree, UWidget& Content)
{
	UBorder* Border = WidgetTree.ConstructWidget<UBorder>();
	Border->SetContent(&Content);
	ApplySlot(Content);
	return Border;
}

UBorder* URootUIStyle::CreatePanel(UWidgetTree& WidgetTree, UWidget& Content, const FLinearColor& FillColor,
	const FLinearColor& OutlineColor, float CornerRadius, const FMargin& Padding)
{
	UBorder* Panel = WidgetTree.ConstructWidget<UBorder>();
	Panel->SetContent(&Content);
	Panel->SetPadding(Padding);
	SetPanelColors(*Panel, FillColor, OutlineColor, CornerRadius);
	return Panel;
}

void URootUIStyle::SetPanelColors(UBorder& Panel, const FLinearColor& FillColor, const FLinearColor& OutlineColor, float CornerRadius,
	float OutlineWidth)
{
	Panel.SetBrush(FSlateRoundedBoxBrush(FillColor, CornerRadius, OutlineColor, OutlineWidth));
	Panel.SetBrushColor(FLinearColor::White);
}

void URootUIStyle::SetImageSize(UImage& Image, const FVector2D& Size)
{
	FSlateBrush Brush = Image.GetBrush();
	Brush.SetImageSize(Size);
	Image.SetBrush(Brush);
}

void URootUIStyle::SetImageRegion(UImage& Image, UTexture2D* Texture, const FBox2f& Region, const FVector2D& Size)
{
	FSlateBrush Brush = Image.GetBrush();
	Brush.SetResourceObject(Texture);
	Brush.SetImageSize(Size);
	Brush.SetUVRegion(Region);
	Image.SetBrush(Brush);
	Image.SetVisibility(Texture ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Hidden);
}

UImage* URootUIStyle::CreateImage(UWidgetTree& WidgetTree, UTexture2D* Texture, float Size)
{
	UImage* Image = WidgetTree.ConstructWidget<UImage>();
	if (Texture)
	{
		Image->SetBrushFromTexture(Texture);
	}
	else
	{
		Image->SetVisibility(ESlateVisibility::Hidden);
	}
	SetImageSize(*Image, FVector2D(Size));
	return Image;
}

UWidget* URootUIStyle::CreateToolTip(UWidgetTree& WidgetTree, const FText& Title, const FText& Body)
{
	UVerticalBox* Column = WidgetTree.ConstructWidget<UVerticalBox>();
	UTextBlock* TitleText = CreateText(WidgetTree, Title, 18);
	ApplyTitle(*TitleText);
	Column->AddChildToVerticalBox(TitleText);
	if (!Body.IsEmpty())
	{
		UTextBlock* BodyText = CreateText(WidgetTree, Body, 14);
		BodyText->SetWrapTextAt(RootToolTipWidth);
		Column->AddChildToVerticalBox(BodyText)->SetPadding(FMargin(0.0f, 6.0f, 0.0f, 0.0f));
	}

	return CreatePanel(WidgetTree, *Column, FLinearColor::FromSRGBColor(FColor(24, 17, 12, 240)),
		FLinearColor::FromSRGBColor(FColor(190, 140, 70)), 2.0f, FMargin(16.0f, 12.0f));
}

void URootUIStyle::ApplyPlate(UBorder& Border)
{
	const URootUIStyle* Style = GetDefault<URootUIStyle>();
	if (Style->SmallPlateTexture)
	{
		Border.SetBrush(MakePlateBrush(Style->SmallPlateTexture));
		Border.SetPadding(FMargin(22.0f, 14.0f));
	}
}

void URootUIStyle::ApplyKeyPlate(UBorder& Border)
{
	const URootUIStyle* Style = GetDefault<URootUIStyle>();
	if (Style->ButtonTexture)
	{
		Border.SetBrush(MakeBoxBrush(Style->ButtonTexture, FVector2D(128.0, 56.0), 18.0f));
		Border.SetPadding(FMargin(12.0f, 6.0f));
	}
}

void URootUIStyle::ApplyScrollBar(UScrollBox& Scroll, float Gap)
{
	const FSlateRoundedBoxBrush TrackBrush(FLinearColor::FromSRGBColor(FColor(10, 15, 23, 170)), 4.0f);
	const FSlateRoundedBoxBrush ThumbBrush(FLinearColor::FromSRGBColor(FColor(185, 138, 72)), 4.0f);
	FScrollBarStyle Style = Scroll.GetWidgetBarStyle();
	Style.SetVerticalBackgroundImage(TrackBrush);
	Style.SetVerticalTopSlotImage(FSlateNoResource());
	Style.SetVerticalBottomSlotImage(FSlateNoResource());
	Style.SetNormalThumbImage(ThumbBrush);
	Style.SetHoveredThumbImage(ThumbBrush);
	Style.SetDraggedThumbImage(ThumbBrush);
	Scroll.SetWidgetBarStyle(Style);
	Scroll.SetScrollbarThickness(FVector2D(ScrollBarWidth));
	Scroll.SetScrollbarPadding(FMargin(Gap, 0.0f, 0.0f, 0.0f));

	// 위아래 끝의 그림자가 검은 줄로 보임
	FScrollBoxStyle BoxStyle = Scroll.GetWidgetStyle();
	BoxStyle.SetTopShadowBrush(FSlateNoResource());
	BoxStyle.SetBottomShadowBrush(FSlateNoResource());
	Scroll.SetWidgetStyle(BoxStyle);
}

void URootUIStyle::ClearButtonPadding(UButton& Button)
{
	FButtonStyle Style = Button.GetStyle();
	Style.SetNormalPadding(FMargin(0.0f));
	Style.SetPressedPadding(FMargin(0.0f));
	Button.SetStyle(Style);
}

void URootUIStyle::ApplyTab(UButton& Button, bool bSelected)
{
	const URootUIStyle* Style = GetDefault<URootUIStyle>();
	if (!Style->TabTexture || !Style->TabHoverTexture || !Style->TabOnTexture)
	{
		return;
	}

	const FSlateBrush HoverBrush = MakeTabBrush(bSelected ? Style->TabOnTexture : Style->TabHoverTexture);
	FButtonStyle ButtonStyle = Button.GetStyle();
	ButtonStyle.SetNormal(MakeTabBrush(bSelected ? Style->TabOnTexture : Style->TabTexture));
	ButtonStyle.SetHovered(HoverBrush);
	ButtonStyle.SetPressed(HoverBrush);
	Button.SetStyle(ButtonStyle);
	Button.SetBackgroundColor(FLinearColor::White);

	if (UTextBlock* Label = Cast<UTextBlock>(Button.GetContent()))
	{
		Label->SetColorAndOpacity(FSlateColor(bSelected ? GetTitleColor() : GetTextColor()));
	}
}

void URootUIStyle::ApplyButton(UButton& Button, bool bHighlighted)
{
	const UWorld* World = Button.GetWorld();
	if (URootAudioSubsystem* Audio = World ? World->GetSubsystem<URootAudioSubsystem>() : nullptr)
	{
		Button.OnClicked.AddUniqueDynamic(Audio, &URootAudioSubsystem::PlayButtonSound);
	}
	URootUIMotion::AddButton(Button);

	const URootUIStyle* Style = GetDefault<URootUIStyle>();
	if (!Style->ButtonTexture || !Style->ButtonHoverTexture)
	{
		return;
	}

	const FVector2D TextureSize(128.0, 56.0);
	constexpr float EdgeSize = 18.0f;
	FButtonStyle ButtonStyle = Button.GetStyle();
	ButtonStyle.SetNormal(MakeBoxBrush(bHighlighted ? Style->ButtonHoverTexture : Style->ButtonTexture, TextureSize, EdgeSize));
	ButtonStyle.SetHovered(MakeBoxBrush(Style->ButtonHoverTexture, TextureSize, EdgeSize));
	ButtonStyle.SetPressed(MakeBoxBrush(Style->ButtonHoverTexture, TextureSize, EdgeSize, FLinearColor(0.5f, 0.5f, 0.5f)));
	ButtonStyle.SetDisabled(MakeBoxBrush(Style->ButtonTexture, TextureSize, EdgeSize, FLinearColor(0.35f, 0.35f, 0.35f)));
	Button.SetStyle(ButtonStyle);
	Button.SetBackgroundColor(FLinearColor::White);

	if (UTextBlock* Label = Cast<UTextBlock>(Button.GetContent()))
	{
		Label->SetColorAndOpacity(FSlateColor(GetTextColor()));
	}
}

void URootUIStyle::ApplyProgressBar(UProgressBar& Bar)
{
	const URootUIStyle* Style = GetDefault<URootUIStyle>();
	if (!Style->BarBackTexture || !Style->BarFillTexture)
	{
		return;
	}

	const FVector2D TextureSize(64.0, 22.0);
	constexpr float EdgeSize = 8.0f;
	FProgressBarStyle BarStyle = Bar.GetWidgetStyle();
	BarStyle.SetBackgroundImage(MakeBoxBrush(Style->BarBackTexture, TextureSize, EdgeSize));
	BarStyle.SetFillImage(MakeBoxBrush(Style->BarFillTexture, TextureSize, EdgeSize));
	Bar.SetWidgetStyle(BarStyle);

	// 틀의 두께가 있으므로 그림의 높이에 맞춤
	if (UCanvasPanelSlot* CanvasSlot = Cast<UCanvasPanelSlot>(Bar.Slot))
	{
		CanvasSlot->SetSize(FVector2D(CanvasSlot->GetSize().X, TextureSize.Y));
	}
}

void URootUIStyle::ApplySlider(USlider& Slider)
{
	const URootUIStyle* Style = GetDefault<URootUIStyle>();
	if (!Style->SliderThumbTexture)
	{
		return;
	}

	FSlateBrush Thumb;
	Thumb.SetResourceObject(Style->SliderThumbTexture);
	Thumb.ImageSize = FVector2D(20.0, 34.0);

	FSlateBrush EmptyBar;
	EmptyBar.DrawAs = ESlateBrushDrawType::NoDrawType;

	FSliderStyle SliderStyle = Slider.GetWidgetStyle();
	SliderStyle.SetNormalBarImage(EmptyBar);
	SliderStyle.SetHoveredBarImage(EmptyBar);
	SliderStyle.SetDisabledBarImage(EmptyBar);
	SliderStyle.SetNormalThumbImage(Thumb);
	SliderStyle.SetHoveredThumbImage(Thumb);
	SliderStyle.SetDisabledThumbImage(Thumb);
	Slider.SetWidgetStyle(SliderStyle);
}

void URootUIStyle::WrapInPlate(UWidgetTree& WidgetTree, const UWidget& Content)
{
	const URootUIStyle* Style = GetDefault<URootUIStyle>();
	if (!Style->SmallPlateTexture)
	{
		return;
	}

	// 코인처럼 상자 안에 든 위젯은 상자째 감쌈
	const UWidget* Target = &Content;
	while (Target && !Cast<UCanvasPanelSlot>(Target->Slot))
	{
		Target = Target->GetParent();
	}

	UCanvasPanel* Canvas = Target ? Cast<UCanvasPanel>(Target->GetParent()) : nullptr;
	if (!Canvas)
	{
		return;
	}

	const UCanvasPanelSlot* OldSlot = CastChecked<UCanvasPanelSlot>(Target->Slot);
	const FAnchorData Layout = OldSlot->GetLayout();
	const int32 ZOrder = OldSlot->GetZOrder();

	UWidget* Wrapped = OldSlot->Content;
	Wrapped->RemoveFromParent();

	UBorder* Plate = WidgetTree.ConstructWidget<UBorder>();
	Plate->SetBrush(MakePlateBrush(Style->SmallPlateTexture));
	Plate->SetPadding(RootPlatePadding);
	Plate->SetVisibility(ESlateVisibility::HitTestInvisible);
	Plate->SetContent(Wrapped);

	UCanvasPanelSlot* PlateSlot = Canvas->AddChildToCanvas(Plate);
	PlateSlot->SetLayout(Layout);
	PlateSlot->SetAutoSize(true);
	PlateSlot->SetZOrder(ZOrder);

	// 판의 여백만큼 바깥으로 옮겨 글자는 원래 자리에 남김
	PlateSlot->SetPosition(PlateSlot->GetPosition() + FVector2D(
		(Layout.Alignment.X * 2.0 - 1.0) * RootPlatePadding.Left,
		(Layout.Alignment.Y * 2.0 - 1.0) * RootPlatePadding.Top));
}

UWidget& URootUIStyle::GetPlate(UWidget& Content)
{
	UBorder* Plate = Cast<UBorder>(Content.GetParent());
	return Plate ? *Plate : Content;
}

void URootUIStyle::AddPlateBehind(UWidgetTree& WidgetTree, UCanvasPanel& Canvas, const FVector2D& Position, const FVector2D& Size)
{
	const URootUIStyle* Style = GetDefault<URootUIStyle>();
	if (!Style->PlateTexture)
	{
		return;
	}

	const UImage* Backdrop = AddBackdrop(WidgetTree, Canvas, MakePlateBrush(Style->PlateTexture), -1);
	UCanvasPanelSlot* CanvasSlot = CastChecked<UCanvasPanelSlot>(Backdrop->Slot);
	CanvasSlot->SetPosition(Position);
	CanvasSlot->SetSize(Size);
}

void URootUIStyle::AddStoryWindow(UWidgetTree& WidgetTree, UCanvasPanel& Canvas)
{
	const URootUIStyle* Style = GetDefault<URootUIStyle>();
	if (!Style->WindowTexture)
	{
		return;
	}

	// 어두운 배경과 글 사이에 끼워 넣도록 글을 앞으로 올림
	for (int32 Index = 1; Index < Canvas.GetChildrenCount(); ++Index)
	{
		if (UCanvasPanelSlot* ChildSlot = Cast<UCanvasPanelSlot>(Canvas.GetChildAt(Index)->Slot))
		{
			ChildSlot->SetZOrder(ChildSlot->GetZOrder() + 2);
		}
	}

	const UImage* Backdrop = AddBackdrop(WidgetTree, Canvas, MakeWindowBrush(Style->WindowTexture), 1);
	UCanvasPanelSlot* CanvasSlot = CastChecked<UCanvasPanelSlot>(Backdrop->Slot);
	CanvasSlot->SetAnchors(FAnchors(0.5f, 0.5f));
	CanvasSlot->SetAlignment(FVector2D(0.5, 0.5));
	CanvasSlot->SetPosition(FVector2D::ZeroVector);
	CanvasSlot->SetSize(RootStoryWindowSize);
}
