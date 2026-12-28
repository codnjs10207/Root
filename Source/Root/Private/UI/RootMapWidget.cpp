#include "UI/RootMapWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Brushes/SlateRoundedBoxBrush.h"
#include "Components/Border.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/Image.h"
#include "Components/ProgressBar.h"
#include "Components/SizeBox.h"
#include "Components/Spacer.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/WrapBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Core/RootGameState.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Farming/RootCropData.h"
#include "Farming/RootFarmTile.h"
#include "GameFramework/Pawn.h"
#include "Inventory/RootItemData.h"
#include "Map/RootMapArea.h"
#include "UI/RootButton.h"
#include "UI/RootMapView.h"
#include "UI/RootUIMotion.h"
#include "UI/RootUIStyle.h"
#include "Weather/RootWeatherData.h"

#define LOCTEXT_NAMESPACE "RootMapWidget"

namespace
{
	// 영어에서는 구역 버튼이 네 줄이 되므로 그만큼 높이를 남겨 둠
	const FVector2D RootMapViewSize(1130.0, 750.0);
	constexpr float RootMapSideWidth = 380.0f;

	// 구역 버튼이 이 폭을 넘으면 다음 줄로 내려감. 창 이름과 닫기 버튼의 자리를 뺀 만큼
	constexpr float RootMapTabWidth = 1330.0f;
	constexpr float RootMapRefreshInterval = 0.5f;
	const FLinearColor RootMapNoteColor = FLinearColor::FromSRGBColor(FColor(190, 172, 140));

	FText DescribeWeather(const URootWeatherData* Weather)
	{
		return Weather ? Weather->DisplayName : LOCTEXT("Clear", "맑음");
	}

	// 농장 전체에서 작물 한 종류가 자라는 모습
	struct FRootCropSummary
	{
		URootCropData* Crop = nullptr;
		int32 Count = 0;
		int32 MatureCount = 0;

		// 아직 다 자라지 않은 것 가운데 가장 많이 자란 날수
		int32 BestGrownDays = 0;
	};
}

void URootMapWidget::NativeOnInitialized()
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
	UTextBlock* Title = URootUIStyle::CreateText(*WidgetTree, LOCTEXT("Title", "지도"), 30);
	URootUIStyle::ApplyTitle(*Title);
	UHorizontalBoxSlot* TitleSlot = TitleRow->AddChildToHorizontalBox(Title);
	TitleSlot->SetPadding(FMargin(0.0f, 0.0f, 36.0f, 0.0f));
	TitleSlot->SetVerticalAlignment(VAlign_Center);
	UWrapBox* Tabs = WidgetTree->ConstructWidget<UWrapBox>();
	Tabs->SetInnerSlotPadding(FVector2D(12.0, 8.0));
	Tabs->SetExplicitWrapSize(true);
	Tabs->SetWrapSize(RootMapTabWidth);
	TabRow = Tabs;
	TitleRow->AddChildToHorizontalBox(TabRow)->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
	TitleRow->AddChildToHorizontalBox(URootButton::Create(*WidgetTree, LOCTEXT("Close", "닫기"), 18, [this]()
	{
		if (OnClosed)
		{
			OnClosed();
		}
	}))->SetVerticalAlignment(VAlign_Top);

	UHorizontalBox* Body = WidgetTree->ConstructWidget<UHorizontalBox>();
	Column->AddChildToVerticalBox(Body);

	View = CreateWidget<URootMapView>(this, URootMapView::StaticClass());
	View->SetVisibility(ESlateVisibility::Visible);
	USizeBox* ViewBox = WidgetTree->ConstructWidget<USizeBox>();
	ViewBox->SetWidthOverride(RootMapViewSize.X);
	ViewBox->SetHeightOverride(RootMapViewSize.Y);
	ViewBox->SetContent(View);
	Body->AddChildToHorizontalBox(ViewBox)->SetPadding(FMargin(0.0f, 0.0f, 32.0f, 0.0f));

	USizeBox* SideBox = WidgetTree->ConstructWidget<USizeBox>();
	SideBox->SetWidthOverride(RootMapSideWidth);
	UVerticalBox* Side = WidgetTree->ConstructWidget<UVerticalBox>();
	SideBox->SetContent(Side);
	Body->AddChildToHorizontalBox(SideBox);
	CreateSide(*Side);
}

void URootMapWidget::CreateSide(UVerticalBox& Column)
{
	UVerticalBox* Info = WidgetTree->ConstructWidget<UVerticalBox>();
	AreaText = URootUIStyle::CreateText(*WidgetTree, FText::GetEmpty(), 22);
	URootUIStyle::ApplyTitle(*AreaText);
	Info->AddChildToVerticalBox(AreaText);
	StatusText = URootUIStyle::CreateText(*WidgetTree, FText::GetEmpty(), 16);
	Info->AddChildToVerticalBox(StatusText)->SetPadding(FMargin(0.0f, 10.0f, 0.0f, 0.0f));
	Column.AddChildToVerticalBox(URootUIStyle::CreatePanel(*WidgetTree, *Info, FLinearColor::FromSRGBColor(FColor(24, 17, 12, 220)),
		FLinearColor::FromSRGBColor(FColor(190, 140, 70)), 2.0f, FMargin(20.0f, 16.0f)));

	const auto AddHeader = [this, &Column](const FText& Text)
	{
		UTextBlock* Header = URootUIStyle::CreateText(*WidgetTree, Text, 19);
		URootUIStyle::ApplyTitle(*Header);
		Column.AddChildToVerticalBox(Header)->SetPadding(FMargin(0.0f, 18.0f, 0.0f, 8.0f));
	};

	AddHeader(LOCTEXT("TypeHeader", "표시할 것"));
	for (int32 Index = 0; Index < URootMapView::PinTypeCount; ++Index)
	{
		const ERootMapPinType Type = static_cast<ERootMapPinType>(Index);
		UHorizontalBox* Row = WidgetTree->ConstructWidget<UHorizontalBox>();
		UImage* Dot = WidgetTree->ConstructWidget<UImage>();
		Dot->SetBrush(FSlateRoundedBoxBrush(URootMapView::GetTypeColor(Type), 8.0f));
		URootUIStyle::SetImageSize(*Dot, FVector2D(16.0, 16.0));
		UHorizontalBoxSlot* DotSlot = Row->AddChildToHorizontalBox(Dot);
		DotSlot->SetPadding(FMargin(0.0f, 0.0f, 14.0f, 0.0f));
		DotSlot->SetVerticalAlignment(VAlign_Center);
		Row->AddChildToHorizontalBox(URootUIStyle::CreateText(*WidgetTree, URootMapView::GetTypeName(Type), 16))
			->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
		UTextBlock* CountText = URootUIStyle::CreateText(*WidgetTree, FText::GetEmpty(), 16);
		URootUIStyle::ApplyTitle(*CountText);
		// 거친 붓으로는 작은 숫자가 읽히지 않음
		URootUIStyle::ApplyText(*CountText);
		Row->AddChildToHorizontalBox(CountText);
		TypeCounts.Add(CountText);

		URootButton* Button = URootButton::CreateWithContent(*WidgetTree, *Row, FMargin(16.0f, 5.0f), [this, Type]()
		{
			View->SetTypeShown(Type, !View->IsTypeShown(Type));
			RefreshSide();
		});
		Column.AddChildToVerticalBox(Button)->SetPadding(FMargin(0.0f, 0.0f, 0.0f, 4.0f));
		TypeButtons.Add(Button);
	}

	AddHeader(LOCTEXT("CropHeader", "자라는 작물"));
	CropList = WidgetTree->ConstructWidget<UVerticalBox>();
	Column.AddChildToVerticalBox(CropList);

	Column.AddChildToVerticalBox(WidgetTree->ConstructWidget<USpacer>())->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
	UTextBlock* Note = URootUIStyle::CreateText(*WidgetTree, LOCTEXT("Note", "마우스 휠로 확대, 끌어서 이동"), 14);
	Note->SetColorAndOpacity(FSlateColor(RootMapNoteColor));
	Column.AddChildToVerticalBox(Note);
}

void URootMapWidget::NativeConstruct()
{
	Super::NativeConstruct();

	CreateAreaTabs();
	ShowArea(0);
	RefreshCrops();
}

void URootMapWidget::CreateAreaTabs()
{
	TabRow->ClearChildren();
	AreaButtons.Reset();
	Areas.Reset();

	const APawn* PlayerPawn = GetOwningPlayerPawn();
	ARootMapArea* CurrentArea = PlayerPawn ? ARootMapArea::FindAt(GetWorld(), PlayerPawn->GetActorLocation()) : nullptr;
	if (CurrentArea)
	{
		Areas.Add(CurrentArea);
	}
	for (ARootMapArea* Area : TActorRange<ARootMapArea>(GetWorld()))
	{
		Areas.AddUnique(Area);
	}

	for (int32 Index = 0; Index < Areas.Num(); ++Index)
	{
		URootButton* Button = URootButton::Create(*WidgetTree, Areas[Index]->GetAreaName(), 17, [this, Index]() { ShowArea(Index); });
		TabRow->AddChild(Button);
		AreaButtons.Add(Button);
	}
}

void URootMapWidget::ShowArea(int32 AreaIndex)
{
	if (!Areas.IsValidIndex(AreaIndex))
	{
		AreaText->SetText(LOCTEXT("NoArea", "지도에 없는 곳"));
		return;
	}

	for (int32 Index = 0; Index < AreaButtons.Num(); ++Index)
	{
		AreaButtons[Index]->SetSelected(Index == AreaIndex);
	}

	ARootMapArea* Area = Areas[AreaIndex];
	const APawn* PlayerPawn = GetOwningPlayerPawn();
	Area->CapturePicture(PlayerPawn ? PlayerPawn->GetActorLocation() : Area->GetActorLocation());
	AreaText->SetText(Area->GetAreaName());
	View->ShowArea(Area);
	URootUIMotion::Play(*View, ERootMotion::Fade);
	RefreshSide();
}

void URootMapWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	// 시계와 펫처럼 계속 바뀌는 것만 자주 갱신. 그림은 열 때 한 번 찍음
	RefreshTime += InDeltaTime;
	if (RefreshTime >= RootMapRefreshInterval)
	{
		RefreshTime = 0.0f;
		View->Refresh();
		RefreshSide();
	}
}

void URootMapWidget::RefreshSide()
{
	if (const ARootGameState* RootGameState = GetWorld()->GetGameState<ARootGameState>())
	{
		const int32 Minute = FMath::FloorToInt32(RootGameState->GetMinuteOfDay());
		const FText Clock = FText::FromString(FString::Printf(TEXT("%02d:%02d"), Minute / 60, Minute % 60));
		StatusText->SetText(FText::Format(LOCTEXT("Status", "{0}일째, {1}\n{2}. 내일은 {3} 예상"), RootGameState->GetCurrentDay(), Clock,
			DescribeWeather(RootGameState->GetCurrentWeather()), DescribeWeather(RootGameState->GetTomorrow().Weather)));
	}

	for (int32 Index = 0; Index < TypeButtons.Num(); ++Index)
	{
		const ERootMapPinType Type = static_cast<ERootMapPinType>(Index);
		TypeButtons[Index]->SetSelected(View->IsTypeShown(Type));
		TypeButtons[Index]->SetRenderOpacity(View->IsTypeShown(Type) ? 1.0f : 0.5f);
		TypeCounts[Index]->SetText(FText::AsNumber(View->CountPins(Type)));
	}
}

void URootMapWidget::RefreshCrops()
{
	TArray<FRootCropSummary> Summaries;
	for (const ARootFarmTile* Tile : TActorRange<ARootFarmTile>(GetWorld()))
	{
		const FRootFarmTileState State = Tile->GetState();
		if (!State.Crop)
		{
			continue;
		}

		FRootCropSummary* Summary = Summaries.FindByPredicate(
			[&State](const FRootCropSummary& Candidate) { return Candidate.Crop == State.Crop; });
		if (!Summary)
		{
			Summary = &Summaries.AddDefaulted_GetRef();
			Summary->Crop = State.Crop;
		}
		++Summary->Count;
		if (State.GrownDays >= State.Crop->GrowthDays)
		{
			++Summary->MatureCount;
		}
		else
		{
			Summary->BestGrownDays = FMath::Max(Summary->BestGrownDays, State.GrownDays);
		}
	}

	CropList->ClearChildren();
	if (Summaries.IsEmpty())
	{
		CropList->AddChildToVerticalBox(URootUIStyle::CreateText(*WidgetTree, LOCTEXT("NoCrops", "심은 작물이 없습니다"), 16));
	}
	for (const FRootCropSummary& Summary : Summaries)
	{
		const int32 DaysLeft = Summary.Crop->GrowthDays - Summary.BestGrownDays;
		const FText Progress = Summary.MatureCount > 0
			? FText::Format(LOCTEXT("Ready", "수확 {0}개"), Summary.MatureCount)
			: FText::Format(LOCTEXT("DaysLeft", "{0}일 남음"), DaysLeft);

		UHorizontalBox* NameRow = WidgetTree->ConstructWidget<UHorizontalBox>();
		NameRow->AddChildToHorizontalBox(URootUIStyle::CreateText(*WidgetTree,
			FText::Format(LOCTEXT("CropName", "{0} {1}칸"), Summary.Crop->DisplayName, Summary.Count), 16))
			->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
		NameRow->AddChildToHorizontalBox(URootUIStyle::CreateText(*WidgetTree, Progress, 15));

		UProgressBar* Bar = WidgetTree->ConstructWidget<UProgressBar>();
		URootUIStyle::ApplyProgressBar(*Bar);
		Bar->SetFillColorAndOpacity(URootMapView::GetTypeColor(ERootMapPinType::Crop));
		Bar->SetPercent(Summary.MatureCount > 0 ? 1.0f : static_cast<float>(Summary.BestGrownDays) / Summary.Crop->GrowthDays);
		USizeBox* BarBox = WidgetTree->ConstructWidget<USizeBox>();
		BarBox->SetHeightOverride(16.0f);
		BarBox->SetContent(Bar);

		UVerticalBox* TextColumn = WidgetTree->ConstructWidget<UVerticalBox>();
		TextColumn->AddChildToVerticalBox(NameRow);
		TextColumn->AddChildToVerticalBox(BarBox)->SetPadding(FMargin(0.0f, 5.0f, 0.0f, 0.0f));

		UHorizontalBox* Row = WidgetTree->ConstructWidget<UHorizontalBox>();
		UTexture2D* CropIcon = Summary.Crop->HarvestItem ? Summary.Crop->HarvestItem->Icon : nullptr;
		Row->AddChildToHorizontalBox(URootUIStyle::CreateImage(*WidgetTree, CropIcon, 44.0f))->SetPadding(FMargin(0.0f, 0.0f, 14.0f, 0.0f));
		Row->AddChildToHorizontalBox(TextColumn)->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
		CropList->AddChildToVerticalBox(Row)->SetPadding(FMargin(0.0f, 0.0f, 0.0f, 8.0f));
	}
}

#undef LOCTEXT_NAMESPACE
