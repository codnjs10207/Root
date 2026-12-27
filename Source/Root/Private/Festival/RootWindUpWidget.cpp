#include "Festival/RootWindUpWidget.h"

#include "Audio/RootAudioSubsystem.h"
#include "Blueprint/WidgetTree.h"
#include "Brushes/SlateColorBrush.h"
#include "Components/Border.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/Image.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Core/RootKeys.h"
#include "InputCoreTypes.h"
#include "UI/RootUIStyle.h"

#define LOCTEXT_NAMESPACE "RootWindUpWidget"

namespace
{
	constexpr int32 RootWindTurns = 3;
	constexpr float RootWindPause = 0.7f;

	// 바늘이 한 번 갔다가 돌아오는 시간. 감을수록 빨라짐
	constexpr float RootWindPeriods[RootWindTurns] = {2.2f, 1.8f, 1.45f};

	const FVector2D RootWindBarSize(560.0, 34.0);
	const FVector2D RootWindNeedleSize(6.0, 54.0);
	constexpr float RootWindZoneHalf = 0.07f;

	// 초록 칸에서 이만큼 더 벗어나면 0점
	constexpr float RootWindMissRange = 0.35f;

	const FLinearColor RootWindBarColor = FLinearColor::FromSRGBColor(FColor(52, 38, 26));
	const FLinearColor RootWindZoneColor = FLinearColor::FromSRGBColor(FColor(96, 168, 92));
	const FLinearColor RootWindNeedleColor = FLinearColor::FromSRGBColor(FColor(240, 214, 160));

	float RateNeedle(float Position, float ZoneCenter)
	{
		const float Miss = FMath::Max(FMath::Abs(Position - ZoneCenter) - RootWindZoneHalf, 0.0f);
		return FMath::Clamp(1.0f - Miss / RootWindMissRange, 0.0f, 1.0f);
	}
}

void URootWindUpWidget::Setup(const FText& NewTitle, TFunction<void(float)> NewOnFinished)
{
	Title = NewTitle;
	OnFinished = MoveTemp(NewOnFinished);
}

void URootWindUpWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	SetIsFocusable(true);

	UCanvasPanel* Canvas = WidgetTree->ConstructWidget<UCanvasPanel>();
	WidgetTree->RootWidget = Canvas;

	UVerticalBox* Column = WidgetTree->ConstructWidget<UVerticalBox>();
	const auto AddRow = [Column](UWidget* Row, float Bottom)
	{
		UVerticalBoxSlot* RowSlot = Column->AddChildToVerticalBox(Row);
		RowSlot->SetHorizontalAlignment(HAlign_Center);
		RowSlot->SetPadding(FMargin(0.0f, 0.0f, 0.0f, Bottom));
	};

	TitleText = URootUIStyle::CreateText(*WidgetTree, FText::GetEmpty(), 26);
	URootUIStyle::ApplyTitle(*TitleText);
	AddRow(TitleText, 10.0f);
	CountText = URootUIStyle::CreateText(*WidgetTree, FText::GetEmpty(), 18);
	AddRow(CountText, 18.0f);

	UCanvasPanel* Gauge = WidgetTree->ConstructWidget<UCanvasPanel>();
	const auto AddBar = [this, Gauge](const FLinearColor& Color, const FVector2D& Size)
	{
		UImage* Bar = WidgetTree->ConstructWidget<UImage>();
		Bar->SetBrush(FSlateColorBrush(Color));
		UCanvasPanelSlot* BarSlot = Gauge->AddChildToCanvas(Bar);
		BarSlot->SetAnchors(FAnchors(0.0f, 0.5f));
		BarSlot->SetAlignment(FVector2D(0.5, 0.5));
		BarSlot->SetSize(Size);
		BarSlot->SetPosition(FVector2D(RootWindBarSize.X * 0.5, 0.0));
		return Bar;
	};
	AddBar(RootWindBarColor, RootWindBarSize);
	Zone = AddBar(RootWindZoneColor, FVector2D(RootWindBarSize.X * RootWindZoneHalf * 2.0, RootWindBarSize.Y));
	Needle = AddBar(RootWindNeedleColor, RootWindNeedleSize);
	USizeBox* GaugeBox = WidgetTree->ConstructWidget<USizeBox>();
	GaugeBox->SetWidthOverride(RootWindBarSize.X);
	GaugeBox->SetHeightOverride(RootWindNeedleSize.Y);
	GaugeBox->SetContent(Gauge);
	AddRow(GaugeBox, 18.0f);

	HintText = URootUIStyle::CreateText(*WidgetTree, FText::GetEmpty(), 18);
	AddRow(HintText, 0.0f);

	UCanvasPanelSlot* WindowSlot = Canvas->AddChildToCanvas(URootUIStyle::CreateWindow(*WidgetTree, *Column));
	WindowSlot->SetAnchors(FAnchors(0.5f, 0.72f));
	WindowSlot->SetAlignment(FVector2D(0.5, 0.5));
	WindowSlot->SetPosition(FVector2D::ZeroVector);
	WindowSlot->SetAutoSize(true);
}

void URootWindUpWidget::NativeConstruct()
{
	Super::NativeConstruct();

	TitleText->SetText(Title);
	StartTurn();
	SetKeyboardFocus();
}

void URootWindUpWidget::StartTurn()
{
	SwingTime = 0.0f;
	PauseTime = 0.0f;
	ZoneCenter = FMath::FRandRange(0.35f, 0.8f);
	CastChecked<UCanvasPanelSlot>(Zone->Slot)->SetPosition(FVector2D(RootWindBarSize.X * ZoneCenter, 0.0));
	CountText->SetText(FText::Format(LOCTEXT("Count", "태엽 감기 {0} / {1}"), FText::AsNumber(Turn + 1), FText::AsNumber(RootWindTurns)));
	HintText->SetText(FRootKeys::Describe(LOCTEXT("Hint", "바늘이 초록 칸에 왔을 때  {Interact}")));
}

float URootWindUpWidget::GetNeedlePosition() const
{
	return 0.5f - 0.5f * FMath::Cos(SwingTime / RootWindPeriods[FMath::Min(Turn, RootWindTurns - 1)] * UE_TWO_PI);
}

void URootWindUpWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	if (PauseTime <= 0.0f)
	{
		SwingTime += InDeltaTime;
		CastChecked<UCanvasPanelSlot>(Needle->Slot)->SetPosition(FVector2D(RootWindBarSize.X * GetNeedlePosition(), 0.0));
		return;
	}

	PauseTime -= InDeltaTime;
	if (PauseTime > 0.0f)
	{
		return;
	}
	if (++Turn < RootWindTurns)
	{
		StartTurn();
	}
	else if (OnFinished)
	{
		// 부른 쪽이 이 창을 닫으므로 다시 부르지 않게 비움
		const TFunction<void(float)> Callback = MoveTemp(OnFinished);
		OnFinished = nullptr;
		PauseTime = MAX_flt;
		Callback(Total / RootWindTurns);
	}
}

void URootWindUpWidget::StopNeedle()
{
	if (PauseTime > 0.0f)
	{
		return;
	}

	const float Score = RateNeedle(GetNeedlePosition(), ZoneCenter);
	Total += Score;
	PauseTime = RootWindPause;
	URootAudioSubsystem::Play(this, ERootSound::Craft, 0.6f, 0.08f);
	if (Score >= 1.0f)
	{
		HintText->SetText(LOCTEXT("Perfect", "딱 좋아요! 태엽이 팽팽합니다"));
	}
	else if (Score >= 0.5f)
	{
		HintText->SetText(LOCTEXT("Good", "괜찮아요. 조금 헐겁습니다"));
	}
	else
	{
		HintText->SetText(LOCTEXT("Slip", "태엽이 풀려 버렸어요"));
	}
}

FReply URootWindUpWidget::NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	StopNeedle();
	return FReply::Handled();
}

FReply URootWindUpWidget::NativeOnPreviewKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent)
{
	const FKey Key = InKeyEvent.GetKey();
	if (Key == FRootKeys::Get(ERootKey::Interact) || Key == EKeys::SpaceBar || Key == EKeys::Enter)
	{
		if (!InKeyEvent.IsRepeat())
		{
			StopNeedle();
		}
		return FReply::Handled();
	}
	return Super::NativeOnPreviewKeyDown(InGeometry, InKeyEvent);
}

#undef LOCTEXT_NAMESPACE
