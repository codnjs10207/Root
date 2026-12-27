#include "UI/RootVoyageWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Brushes/SlateColorBrush.h"
#include "Components/Border.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/Image.h"
#include "Components/SizeBox.h"
#include "Components/Overlay.h"
#include "Components/OverlaySlot.h"
#include "Components/Spacer.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Core/RootGameState.h"
#include "Core/RootLanguage.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "Festival/RootFestival.h"
#include "GameFramework/Pawn.h"
#include "Player/RootPlayerController.h"
#include "Travel/RootSkyDock.h"
#include "UI/RootButton.h"
#include "UI/RootUIStyle.h"
#include "UObject/ConstructorHelpers.h"
#include "Weather/RootWeatherData.h"

#define LOCTEXT_NAMESPACE "RootVoyageWidget"

namespace
{
	const FVector2D RootChartSize(1130.0, 804.0);
	const FVector2D RootDestinationSize(380.0, 270.0);
	const FVector2D RootBannerSize(380.0, 120.0);
	const FLinearColor RootFactNameColor = FLinearColor::FromSRGBColor(FColor(190, 176, 150));
	const FLinearColor RootFactLineColor = FLinearColor::FromSRGBColor(FColor(96, 70, 40));
}

URootVoyageWidget::URootVoyageWidget(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	static ConstructorHelpers::FObjectFinder<UTexture2D> FarmChartFinder(TEXT("/Game/Root/Art/UI/T_UI_ChartFromFarm"));
	static ConstructorHelpers::FObjectFinder<UTexture2D> PlazaChartFinder(TEXT("/Game/Root/Art/UI/T_UI_ChartFromPlaza"));
	static ConstructorHelpers::FObjectFinder<UTexture2D> EnglishFarmChartFinder(TEXT("/Game/Root/Art/UI/T_UI_ChartFromFarm_EN"));
	static ConstructorHelpers::FObjectFinder<UTexture2D> EnglishPlazaChartFinder(TEXT("/Game/Root/Art/UI/T_UI_ChartFromPlaza_EN"));
	static ConstructorHelpers::FObjectFinder<UTexture2D> FarmPictureFinder(TEXT("/Game/Root/Art/UI/T_UI_PlaceFarm"));
	static ConstructorHelpers::FObjectFinder<UTexture2D> PlazaPictureFinder(TEXT("/Game/Root/Art/UI/T_UI_PlacePlaza"));
	FarmChart = FarmChartFinder.Object;
	PlazaChart = PlazaChartFinder.Object;
	EnglishFarmChart = EnglishFarmChartFinder.Object;
	EnglishPlazaChart = EnglishPlazaChartFinder.Object;
	FarmPicture = FarmPictureFinder.Object;
	PlazaPicture = PlazaPictureFinder.Object;
	for (const TCHAR* Name : {TEXT("Lantern"), TEXT("Race"), TEXT("Harvest"), TEXT("Ball")})
	{
		const FString Path = FString::Printf(TEXT("/Game/Root/Art/UI/T_UI_Festival%s.T_UI_Festival%s"), Name, Name);
		FestivalBanners.Add(ConstructorHelpers::FObjectFinderOptional<UTexture2D>(*Path).Get());
	}
}

void URootVoyageWidget::SetDock(ARootSkyDock* NewDock)
{
	Dock = NewDock;
}

void URootVoyageWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	UCanvasPanel* Canvas = WidgetTree->ConstructWidget<UCanvasPanel>();
	WidgetTree->RootWidget = Canvas;

	UVerticalBox* Column = WidgetTree->ConstructWidget<UVerticalBox>();
	UCanvasPanelSlot* WindowSlot = Canvas->AddChildToCanvas(URootUIStyle::CreateWindow(*WidgetTree, *Column));
	WindowSlot->SetAnchors(FAnchors(0.5f, 0.5f));
	WindowSlot->SetAlignment(FVector2D(0.5, 0.5));
	WindowSlot->SetPosition(FVector2D::ZeroVector);
	WindowSlot->SetAutoSize(true);

	UHorizontalBox* TitleRow = WidgetTree->ConstructWidget<UHorizontalBox>();
	Column->AddChildToVerticalBox(TitleRow)->SetPadding(FMargin(0.0f, 0.0f, 0.0f, 14.0f));
	UTextBlock* Title = URootUIStyle::CreateText(*WidgetTree, LOCTEXT("Title", "항해 지도"), 30);
	URootUIStyle::ApplyTitle(*Title);
	UHorizontalBoxSlot* TitleSlot = TitleRow->AddChildToHorizontalBox(Title);
	TitleSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
	TitleSlot->SetVerticalAlignment(VAlign_Center);
	TitleRow->AddChildToHorizontalBox(URootButton::Create(*WidgetTree, LOCTEXT("Close", "닫기"), 18, [this]()
	{
		if (ARootPlayerController* PlayerController = GetOwningPlayer<ARootPlayerController>())
		{
			PlayerController->CloseModal();
		}
	}));

	UHorizontalBox* Body = WidgetTree->ConstructWidget<UHorizontalBox>();
	Column->AddChildToVerticalBox(Body);
	Chart = WidgetTree->ConstructWidget<UImage>();
	Body->AddChildToHorizontalBox(Chart)->SetPadding(FMargin(0.0f, 0.0f, 34.0f, 0.0f));

	USizeBox* SideBox = WidgetTree->ConstructWidget<USizeBox>();
	SideBox->SetWidthOverride(RootDestinationSize.X);
	Side = WidgetTree->ConstructWidget<UVerticalBox>();
	SideBox->SetContent(Side);
	Body->AddChildToHorizontalBox(SideBox);
}

void URootVoyageWidget::NativeConstruct()
{
	Super::NativeConstruct();

	if (Dock.IsValid())
	{
		const bool bEnglish = FRootLanguage::IsEnglish();
		UTexture2D* ChartTexture = Dock->GetPlace() == ERootSkyPlace::Farm
			? (bEnglish ? EnglishFarmChart : FarmChart)
			: (bEnglish ? EnglishPlazaChart : PlazaChart);
		if (ChartTexture)
		{
			Chart->SetBrushFromTexture(ChartTexture);
		}
		URootUIStyle::SetImageSize(*Chart, RootChartSize);
		FillSide();
	}
}

void URootVoyageWidget::AddFact(const FText& Name, const FText& Value)
{
	UHorizontalBox* Row = WidgetTree->ConstructWidget<UHorizontalBox>();
	UTextBlock* NameText = URootUIStyle::CreateText(*WidgetTree, Name, 16);
	NameText->SetColorAndOpacity(FSlateColor(RootFactNameColor));
	Row->AddChildToHorizontalBox(NameText)->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
	Row->AddChildToHorizontalBox(URootUIStyle::CreateText(*WidgetTree, Value, 16));
	Side->AddChildToVerticalBox(Row)->SetPadding(FMargin(0.0f, 9.0f, 0.0f, 6.0f));

	UImage* Line = WidgetTree->ConstructWidget<UImage>();
	Line->SetBrush(FSlateColorBrush(RootFactLineColor));
	URootUIStyle::SetImageSize(*Line, FVector2D(RootDestinationSize.X, 1.0));
	Side->AddChildToVerticalBox(Line);
}

void URootVoyageWidget::AddFestivalBanner()
{
	const ARootGameState* RootGameState = GetWorld()->GetGameState<ARootGameState>();
	const int32 Today = RootGameState ? RootGameState->GetCurrentDay() : 0;
	const ERootFestival Festival = RootFestival::GetUpcoming(Today);
	if (Festival == ERootFestival::None)
	{
		return;
	}

	UOverlay* Banner = WidgetTree->ConstructWidget<UOverlay>();
	UImage* Picture = WidgetTree->ConstructWidget<UImage>();
	if (UTexture2D* PictureTexture = FestivalBanners[static_cast<int32>(Festival) - 1])
	{
		Picture->SetBrushFromTexture(PictureTexture);
	}
	URootUIStyle::SetImageSize(*Picture, RootBannerSize);
	Banner->AddChildToOverlay(Picture);

	// 그림의 왼쪽은 글을 놓도록 어둡게 비워 둠
	const int32 DaysLeft = RootFestival::GetDaysLeft(Today);
	UVerticalBox* Texts = WidgetTree->ConstructWidget<UVerticalBox>();
	Texts->AddChildToVerticalBox(URootUIStyle::CreateText(*WidgetTree, DaysLeft == 0 ? LOCTEXT("FestivalToday", "오늘!")
		: FText::Format(LOCTEXT("FestivalDays", "D-{0}"), FText::AsNumber(DaysLeft)), 17));
	UTextBlock* NameText = URootUIStyle::CreateText(*WidgetTree, RootFestival::GetName(Festival), 24);
	URootUIStyle::ApplyTitle(*NameText);
	Texts->AddChildToVerticalBox(NameText);
	Texts->AddChildToVerticalBox(URootUIStyle::CreateText(*WidgetTree, RootFestival::GetSlogan(Festival), 15));
	UOverlaySlot* TextSlot = Banner->AddChildToOverlay(Texts);
	TextSlot->SetVerticalAlignment(VAlign_Center);
	TextSlot->SetPadding(FMargin(18.0f, 0.0f, 0.0f, 0.0f));
	Side->AddChildToVerticalBox(Banner)->SetPadding(FMargin(0.0f, 10.0f, 0.0f, 0.0f));
}

void URootVoyageWidget::FillSide()
{
	Side->ClearChildren();
	const bool bToPlaza = Dock->GetPlace() == ERootSkyPlace::Farm;

	UImage* Picture = WidgetTree->ConstructWidget<UImage>();
	if (UTexture2D* PictureTexture = bToPlaza ? PlazaPicture : FarmPicture)
	{
		Picture->SetBrushFromTexture(PictureTexture);
	}
	URootUIStyle::SetImageSize(*Picture, RootDestinationSize);
	Side->AddChildToVerticalBox(Picture);
	if (bToPlaza)
	{
		AddFestivalBanner();
	}

	UTextBlock* NameText = URootUIStyle::CreateText(*WidgetTree,
		bToPlaza ? LOCTEXT("Plaza", "중앙 관제소 광장") : LOCTEXT("Farm", "거신의 머리 농장"), 24);
	URootUIStyle::ApplyTitle(*NameText);
	Side->AddChildToVerticalBox(NameText)->SetPadding(FMargin(0.0f, 20.0f, 0.0f, 10.0f));
	UTextBlock* Detail = URootUIStyle::CreateText(*WidgetTree, bToPlaza
		? LOCTEXT("PlazaDetail", "의뢰 게시판과 가게가 모인 하늘섬.\n박물관에 유물을 전시할 수 있습니다.")
		: LOCTEXT("FarmDetail", "관리자의 집과 밭이 있는 곳.\n거신이 오늘도 천천히 걷고 있습니다."), 15);
	Side->AddChildToVerticalBox(Detail)->SetPadding(FMargin(0.0f, 0.0f, 0.0f, 14.0f));

	AddFact(LOCTEXT("Distance", "거리"), LOCTEXT("DistanceValue", "128km"));
	if (!bToPlaza)
	{
		const ARootGameState* RootGameState = GetWorld()->GetGameState<ARootGameState>();
		const URootWeatherData* Weather = RootGameState ? RootGameState->GetCurrentWeather() : nullptr;
		AddFact(LOCTEXT("FarmSky", "농장의 하늘"), Weather ? Weather->DisplayName : LOCTEXT("Clear", "맑음"));
	}
	AddFact(LOCTEXT("MyShip", "타고 갈 배"), Dock->HasFerry() ? ARootSkyDock::GetFerryName() : Dock->GetShipName());

	Side->AddChildToVerticalBox(WidgetTree->ConstructWidget<USpacer>())->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
	if (bToPlaza && (Dock->GetNextStage() || Dock->CanPaintGold()))
	{
		Side->AddChildToVerticalBox(URootButton::Create(*WidgetTree, LOCTEXT("Improve", "하늘선 작업장"), 18, [this]()
		{
			ARootPlayerController* PlayerController = GetOwningPlayer<ARootPlayerController>();
			if (PlayerController && Dock.IsValid())
			{
				PlayerController->CloseModal();
				Dock->OpenBuildMenu(PlayerController->GetPawn());
			}
		}))->SetPadding(FMargin(0.0f, 0.0f, 0.0f, 12.0f));
	}

	URootButton* DepartButton = URootButton::Create(*WidgetTree, LOCTEXT("Depart", "출발"), 26, [this, bToPlaza]()
	{
		if (ARootPlayerController* PlayerController = GetOwningPlayer<ARootPlayerController>())
		{
			PlayerController->StartVoyage(bToPlaza ? ERootSkyPlace::Plaza : ERootSkyPlace::Farm);
		}
	});
	const bool bClosed = bToPlaza && RootFestival::IsPreparing(GetWorld());
	if (bClosed)
	{
		UTextBlock* ClosedText = URootUIStyle::CreateText(*WidgetTree, FText::Format(
			LOCTEXT("Closed", "축제를 준비하고 있어 아침 {0}시까지 갈 수 없습니다."), FText::AsNumber(RootFestival::OpeningHour)), 15);
		Side->AddChildToVerticalBox(ClosedText)->SetPadding(FMargin(0.0f, 0.0f, 0.0f, 10.0f));
	}
	DepartButton->SetSelected(!bClosed);
	DepartButton->SetIsEnabled(!bClosed);
	Side->AddChildToVerticalBox(DepartButton);
}

#undef LOCTEXT_NAMESPACE
