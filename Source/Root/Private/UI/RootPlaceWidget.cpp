#include "UI/RootPlaceWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Brushes/SlateColorBrush.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/Image.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "UI/RootUIStyle.h"

#define LOCTEXT_NAMESPACE "RootPlaceWidget"

namespace
{
	constexpr float RootPlaceFadeInTime = 1.1f;
	constexpr float RootPlaceHoldTime = 2.2f;
	constexpr float RootPlaceFadeOutTime = 1.4f;

	// 나타나는 동안 위에서 내려오는 거리
	constexpr double RootPlaceSlideDistance = 16.0;

	// 순간이동 직후처럼 화면이 잠깐 멈춰도 나타나는 과정이 건너뛰어지지 않게 하는 한도
	constexpr float RootPlaceMaxStep = 0.05f;

	void AddTextShadow(UTextBlock& Text, double Distance)
	{
		Text.SetShadowOffset(FVector2D(Distance));
		Text.SetShadowColorAndOpacity(FLinearColor(0.0f, 0.0f, 0.0f, 0.85f));
	}
}

void URootPlaceWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	UVerticalBox* Column = WidgetTree->ConstructWidget<UVerticalBox>();
	WidgetTree->RootWidget = Column;

	UTextBlock* RegionText = URootUIStyle::CreateText(*WidgetTree, LOCTEXT("Region", "거신 내부"), 18);
	AddTextShadow(*RegionText, 1.5);
	Column->AddChildToVerticalBox(RegionText)->SetHorizontalAlignment(HAlign_Center);

	NameText = URootUIStyle::CreateText(*WidgetTree, FText::GetEmpty(), 42);
	URootUIStyle::ApplyTitle(*NameText);
	AddTextShadow(*NameText, 2.5);
	Column->AddChildToVerticalBox(NameText)->SetHorizontalAlignment(HAlign_Center);

	// 이름 아래의 가는 선. 가운데의 마름모에서 양옆으로 뻗어 나감
	UHorizontalBox* Divider = WidgetTree->ConstructWidget<UHorizontalBox>();
	UVerticalBoxSlot* DividerSlot = Column->AddChildToVerticalBox(Divider);
	DividerSlot->SetHorizontalAlignment(HAlign_Center);
	DividerSlot->SetPadding(FMargin(0.0f, 6.0f, 0.0f, 0.0f));

	LeftLine = CreateShape(FVector2D(190.0, 2.0));
	LeftLine->SetRenderTransformPivot(FVector2D(1.0, 0.5));
	Divider->AddChildToHorizontalBox(LeftLine)->SetVerticalAlignment(VAlign_Center);

	UImage* Diamond = CreateShape(FVector2D(9.0));
	Diamond->SetRenderTransformAngle(45.0f);
	UHorizontalBoxSlot* DiamondSlot = Divider->AddChildToHorizontalBox(Diamond);
	DiamondSlot->SetVerticalAlignment(VAlign_Center);
	DiamondSlot->SetPadding(FMargin(12.0f, 4.0f));

	RightLine = CreateShape(FVector2D(190.0, 2.0));
	RightLine->SetRenderTransformPivot(FVector2D(0.0, 0.5));
	Divider->AddChildToHorizontalBox(RightLine)->SetVerticalAlignment(VAlign_Center);

	SetVisibility(ESlateVisibility::Collapsed);
}

void URootPlaceWidget::ShowPlace(const FText& PlaceName)
{
	if (GetVisibility() == ESlateVisibility::Collapsed)
	{
		BeginShow(PlaceName);
		return;
	}

	NextPlaceName = PlaceName;
	HoldTimeLeft = 0.0f;
}

void URootPlaceWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	const float Step = FMath::Min(InDeltaTime, RootPlaceMaxStep);
	if (HoldTimeLeft > 0.0f)
	{
		if (Appearance >= 1.0f)
		{
			HoldTimeLeft -= Step;
			return;
		}
		Appearance = FMath::Min(Appearance + Step / RootPlaceFadeInTime, 1.0f);
	}
	else
	{
		Appearance = FMath::Max(Appearance - Step / RootPlaceFadeOutTime, 0.0f);
		if (Appearance <= 0.0f)
		{
			if (NextPlaceName.IsEmpty())
			{
				SetVisibility(ESlateVisibility::Collapsed);
			}
			else
			{
				BeginShow(NextPlaceName);
			}
			return;
		}
	}
	ApplyAppearance();
}

UImage* URootPlaceWidget::CreateShape(const FVector2D& Size) const
{
	UImage* Shape = WidgetTree->ConstructWidget<UImage>();
	Shape->SetBrush(FSlateColorBrush(URootUIStyle::GetTitleColor()));
	URootUIStyle::SetImageSize(*Shape, Size);
	return Shape;
}

void URootPlaceWidget::BeginShow(const FText& PlaceName)
{
	NameText->SetText(PlaceName);
	NextPlaceName = FText::GetEmpty();
	Appearance = 0.0f;
	HoldTimeLeft = RootPlaceHoldTime;
	ApplyAppearance();
	SetVisibility(ESlateVisibility::HitTestInvisible);
}

void URootPlaceWidget::ApplyAppearance()
{
	const float Smooth = FMath::SmoothStep(0.0f, 1.0f, Appearance);
	SetRenderOpacity(Smooth);
	SetRenderTranslation(FVector2D(0.0, (Smooth - 1.0) * RootPlaceSlideDistance));

	const FVector2D LineScale(Smooth, 1.0);
	LeftLine->SetRenderScale(LineScale);
	RightLine->SetRenderScale(LineScale);
}

#undef LOCTEXT_NAMESPACE
