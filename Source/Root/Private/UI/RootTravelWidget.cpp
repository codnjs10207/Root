#include "UI/RootTravelWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Brushes/SlateColorBrush.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/Image.h"
#include "Components/ProgressBar.h"
#include "Components/TextBlock.h"
#include "Engine/Texture2D.h"
#include "UI/RootUIStyle.h"
#include "UObject/ConstructorHelpers.h"

#define LOCTEXT_NAMESPACE "RootTravelWidget"

namespace
{
	// 맵을 이미 불러왔어도 화면이 번쩍 지나가지 않도록 바가 차는 데 걸리는 가장 짧은 시간
	constexpr float RootTravelTime = 3.2f;
	constexpr float RootTravelCurtainTime = 0.5f;

	// 맵을 아직 불러오는 동안 바가 멈춰서 기다리는 곳
	constexpr float RootTravelWaitProgress = 0.94f;

	// 화면의 아래쪽 가운데가 기준
	constexpr double RootTravelBarWidth = 1060.0;
	constexpr double RootTravelBarBottom = 166.0;
	const FVector2D RootTravelShipSize(104.0, 104.0);

	const FText& PickTip()
	{
		static const TArray<FText> Tips =
		{
			LOCTEXT("RelicTip", "광석을 캐면 가끔 유물이 함께 나옵니다. 박물관에 전시해 보세요."),
			LOCTEXT("PetTip", "펫은 세 마리까지 함께 다닐 수 있습니다. 여럿이면 한 마리의 공격력은 조금 낮아집니다."),
			LOCTEXT("GreenhouseTip", "온실 안의 작물은 나쁜 날씨의 영향을 받지 않습니다."),
			LOCTEXT("ForecastTip", "집의 통신기에서 내일 날씨를 미리 볼 수 있습니다."),
			LOCTEXT("ChestTip", "낡은 보물 상자는 열쇠로만 열립니다. 열쇠는 던전의 적이 떨어뜨립니다."),
			LOCTEXT("SmelterTip", "제련에 실패하면 재료가 사라집니다. 여유 있게 모은 뒤 강화하세요."),
			LOCTEXT("NightTip", "밤의 던전은 위험하지만 열쇠와 알이 조금 더 잘 나옵니다.")
		};
		return Tips[FMath::RandRange(0, Tips.Num() - 1)];
	}

	UCanvasPanelSlot& PlaceAtBottom(UCanvasPanel& Canvas, UWidget& Content, double X, double Bottom)
	{
		UCanvasPanelSlot* CanvasSlot = Canvas.AddChildToCanvas(&Content);
		CanvasSlot->SetAnchors(FAnchors(0.5f, 1.0f));
		CanvasSlot->SetAlignment(FVector2D(0.5, 0.5));
		CanvasSlot->SetPosition(FVector2D(X, -Bottom));
		CanvasSlot->SetAutoSize(true);
		return *CanvasSlot;
	}
}

URootTravelWidget::URootTravelWidget(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	static ConstructorHelpers::FObjectFinder<UTexture2D> PictureFinder(TEXT("/Game/Root/Art/UI/T_UI_Travel"));
	static ConstructorHelpers::FObjectFinder<UTexture2D> ShipFinder(TEXT("/Game/Root/Art/UI/T_UI_TravelShip"));
	PictureTexture = PictureFinder.Object;
	ShipTexture = ShipFinder.Object;
}

void URootTravelWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	UCanvasPanel* Canvas = WidgetTree->ConstructWidget<UCanvasPanel>();
	WidgetTree->RootWidget = Canvas;

	UImage* Picture = WidgetTree->ConstructWidget<UImage>();
	if (PictureTexture)
	{
		Picture->SetBrushFromTexture(PictureTexture);
	}
	else
	{
		Picture->SetBrush(FSlateColorBrush(FLinearColor(0.02f, 0.03f, 0.05f)));
	}
	UCanvasPanelSlot* PictureSlot = Canvas->AddChildToCanvas(Picture);
	PictureSlot->SetAnchors(FAnchors(0.0f, 0.0f, 1.0f, 1.0f));
	PictureSlot->SetOffsets(FMargin(0.0f));

	TitleText = URootUIStyle::CreateText(*WidgetTree, FText::GetEmpty(), 34);
	URootUIStyle::ApplyTitle(*TitleText);
	PlaceAtBottom(*Canvas, *TitleText, 0.0, 302.0);

	Bar = WidgetTree->ConstructWidget<UProgressBar>();
	URootUIStyle::ApplyProgressBar(*Bar);
	UCanvasPanelSlot& BarSlot = PlaceAtBottom(*Canvas, *Bar, 0.0, RootTravelBarBottom);
	BarSlot.SetAutoSize(false);
	BarSlot.SetSize(FVector2D(RootTravelBarWidth, 26.0));

	Ship = URootUIStyle::CreateImage(*WidgetTree, ShipTexture, RootTravelShipSize.X);
	PlaceAtBottom(*Canvas, *Ship, 0.0, RootTravelBarBottom + 66.0);

	PercentText = URootUIStyle::CreateText(*WidgetTree, FText::GetEmpty(), 24);
	PlaceAtBottom(*Canvas, *PercentText, RootTravelBarWidth * 0.5 + 60.0, RootTravelBarBottom);

	PlaceAtBottom(*Canvas, *URootUIStyle::CreateText(*WidgetTree, FText::Format(LOCTEXT("Tip", "도움말  {0}"), PickTip()), 18),
		0.0, 94.0);

	Curtain = WidgetTree->ConstructWidget<UImage>();
	Curtain->SetBrush(FSlateColorBrush(FLinearColor::Black));
	Curtain->SetRenderOpacity(0.0f);
	UCanvasPanelSlot* CurtainSlot = Canvas->AddChildToCanvas(Curtain);
	CurtainSlot->SetAnchors(FAnchors(0.0f, 0.0f, 1.0f, 1.0f));
	CurtainSlot->SetOffsets(FMargin(0.0f));

	ShowProgress(0.0f);
}

void URootTravelWidget::Start(const FText& Destination, TFunction<bool()> InIsReady, TFunction<void()> InOnArrived)
{
	TitleText->SetText(FText::Format(LOCTEXT("Title", "{0}으로 이동 중"), Destination));
	IsReady = MoveTemp(InIsReady);
	OnArrived = MoveTemp(InOnArrived);
}

void URootTravelWidget::ShowProgress(float Progress)
{
	Bar->SetPercent(Progress);
	PercentText->SetText(FText::Format(INVTEXT("{0}%"), FMath::FloorToInt32(Progress * 100.0f)));
	if (UCanvasPanelSlot* ShipSlot = Cast<UCanvasPanelSlot>(Ship->Slot))
	{
		ShipSlot->SetPosition(FVector2D(RootTravelBarWidth * (Progress - 0.5), -(RootTravelBarBottom + 66.0)));
	}
}

void URootTravelWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	if (!bFilled)
	{
		ElapsedTime += InDeltaTime;
		const float Progress = FMath::Min(ElapsedTime / RootTravelTime, 1.0f);
		bFilled = Progress >= 1.0f && (!IsReady || IsReady());
		ShowProgress(bFilled ? 1.0f : FMath::Min(Progress, RootTravelWaitProgress));
		return;
	}

	CurtainTime += InDeltaTime;
	Curtain->SetRenderOpacity(FMath::Min(CurtainTime / RootTravelCurtainTime, 1.0f));
	if (CurtainTime >= RootTravelCurtainTime && OnArrived)
	{
		// 이 창을 닫는 동작이므로 한 번만 부르고 먼저 비움
		const TFunction<void()> Arrive = MoveTemp(OnArrived);
		OnArrived = nullptr;
		Arrive();
	}
}

#undef LOCTEXT_NAMESPACE
