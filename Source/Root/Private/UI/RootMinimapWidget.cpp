#include "UI/RootMinimapWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Brushes/SlateRoundedBoxBrush.h"
#include "Components/Border.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/Image.h"
#include "Components/TextBlock.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Pawn.h"
#include "Map/RootMapArea.h"
#include "Map/RootMapMarkerComponent.h"
#include "UI/RootUIStyle.h"
#include "UObject/ConstructorHelpers.h"

#define LOCTEXT_NAMESPACE "RootMinimapWidget"

namespace
{
	constexpr double RootMinimapSize = 280.0;

	// 톱니 테두리의 안쪽에서 그림이 보이는 폭
	constexpr double RootMinimapViewSize = 232.0;

	// 미니맵의 폭에 들어오는 월드의 거리(cm)
	constexpr double RootMinimapWorldWidth = 4500.0;
	constexpr double RootMinimapDotSize = 12.0;

	// 이 시간이 지나면 새로 지은 건물이 보이도록 그림을 다시 찍음
	constexpr float RootMinimapPictureAge = 60.0f;

	// 표시가 테두리에 걸치지 않게 하는 여유
	constexpr double RootMinimapEdge = 10.0;

	void CenterInCanvas(UCanvasPanelSlot& CanvasSlot, const FVector2D& Size)
	{
		CanvasSlot.SetAnchors(FAnchors(0.5f, 0.5f));
		CanvasSlot.SetAlignment(FVector2D(0.5, 0.5));
		CanvasSlot.SetPosition(FVector2D::ZeroVector);
		CanvasSlot.SetSize(Size);
	}
}

URootMinimapWidget::URootMinimapWidget(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	static ConstructorHelpers::FObjectFinder<UTexture2D> FrameFinder(TEXT("/Game/Root/Art/UI/T_UI_MinimapFrame"));
	static ConstructorHelpers::FObjectFinder<UTexture2D> ArrowFinder(TEXT("/Game/Root/Art/UI/T_UI_MinimapArrow"));
	FrameTexture = FrameFinder.Object;
	ArrowTexture = ArrowFinder.Object;
}

void URootMinimapWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	UCanvasPanel* Canvas = WidgetTree->ConstructWidget<UCanvasPanel>();
	WidgetTree->RootWidget = Canvas;
	SetVisibility(ESlateVisibility::HitTestInvisible);

	// 둥근 테두리에 맞춰 그림의 바깥을 잘라 낼 수 없으므로 둥근 붓에 그림의 일부만 담아 그림
	MapImage = WidgetTree->ConstructWidget<UImage>();
	CenterInCanvas(*Canvas->AddChildToCanvas(MapImage), FVector2D(RootMinimapViewSize));

	MarkerCanvas = WidgetTree->ConstructWidget<UCanvasPanel>();
	CenterInCanvas(*Canvas->AddChildToCanvas(MarkerCanvas), FVector2D(RootMinimapViewSize));

	PlayerArrow = WidgetTree->ConstructWidget<UImage>();
	if (ArrowTexture)
	{
		PlayerArrow->SetBrushFromTexture(ArrowTexture);
	}
	CenterInCanvas(*Canvas->AddChildToCanvas(PlayerArrow), FVector2D(28.0));

	UImage* Frame = WidgetTree->ConstructWidget<UImage>();
	if (FrameTexture)
	{
		Frame->SetBrushFromTexture(FrameTexture);
	}
	CenterInCanvas(*Canvas->AddChildToCanvas(Frame), FVector2D(RootMinimapSize));

	AreaText = URootUIStyle::CreateText(*WidgetTree, FText::GetEmpty(), 16);
	UBorder* NamePlate = WidgetTree->ConstructWidget<UBorder>();
	NamePlate->SetContent(AreaText);
	URootUIStyle::ApplyPlate(*NamePlate);
	UCanvasPanelSlot* NameSlot = Canvas->AddChildToCanvas(NamePlate);
	NameSlot->SetAnchors(FAnchors(0.5f, 1.0f));
	NameSlot->SetAlignment(FVector2D(0.5, 1.0));
	NameSlot->SetPosition(FVector2D::ZeroVector);
	NameSlot->SetAutoSize(true);
}

void URootMinimapWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	if (const APawn* PlayerPawn = GetOwningPlayerPawn())
	{
		UpdateArea(*PlayerPawn);
		UpdateMarkers(*PlayerPawn);
		PlayerArrow->SetRenderTransformAngle(static_cast<float>(PlayerPawn->GetActorRotation().Yaw));
	}
}

void URootMinimapWidget::UpdateArea(const APawn& PlayerPawn)
{
	const FVector Location = PlayerPawn.GetActorLocation();
	ARootMapArea* NewArea = ARootMapArea::FindAt(GetWorld(), Location);
	if (NewArea != Area || AreaText->GetText().IsEmpty())
	{
		Area = NewArea;
		AreaText->SetText(Area ? Area->GetAreaName() : LOCTEXT("NoArea", "지도에 없는 곳"));
	}

	if (Area)
	{
		Area->CapturePicture(Location, RootMinimapPictureAge);
	}

	const FLinearColor Backdrop(0.012f, 0.02f, 0.03f, 0.88f);
	FSlateRoundedBoxBrush Brush(Backdrop, static_cast<float>(RootMinimapViewSize * 0.5));
	UTexture2D* Texture = Area ? Area->GetSmallMapTexture() : nullptr;
	if (Texture)
	{
		// 플레이어를 가운데로 하는 네모만 보여 줌
		const FVector2D Center = Area->GetMapPosition(Location);
		const FVector2D HalfView(RootMinimapWorldWidth * 0.5 / Area->GetSize().Y, RootMinimapWorldWidth * 0.5 / Area->GetSize().X);
		Brush.SetResourceObject(Texture);
		Brush.TintColor = FSlateColor(FLinearColor::White);
		Brush.SetUVRegion(FBox2f(FVector2f(Center - HalfView), FVector2f(Center + HalfView)));
	}
	MapImage->SetBrush(Brush);
}

void URootMinimapWidget::UpdateMarkers(const APawn& PlayerPawn)
{
	int32 MarkerCount = 0;
	const FVector PlayerLocation = PlayerPawn.GetActorLocation();
	const double PixelsPerUnit = RootMinimapViewSize / RootMinimapWorldWidth;
	for (const AActor* Actor : TActorRange<AActor>(GetWorld()))
	{
		const URootMapMarkerComponent* Marker = Actor->FindComponentByClass<URootMapMarkerComponent>();
		if (!Marker || !Marker->IsShown() || !Area || !Area->ContainsLocation(Actor->GetActorLocation()))
		{
			continue;
		}

		const FVector Offset = Actor->GetActorLocation() - PlayerLocation;
		const FVector2D MapOffset = FVector2D(Offset.Y, -Offset.X) * PixelsPerUnit;
		if (MapOffset.Size() > RootMinimapViewSize * 0.5 - RootMinimapEdge)
		{
			continue;
		}

		UImage* Dot = GetMarker(MarkerCount++);
		Dot->SetColorAndOpacity(Marker->GetColor());
		Dot->SetVisibility(ESlateVisibility::HitTestInvisible);
		CastChecked<UCanvasPanelSlot>(Dot->Slot)->SetPosition(MapOffset);
	}

	for (int32 Index = MarkerCount; Index < Markers.Num(); ++Index)
	{
		Markers[Index]->SetVisibility(ESlateVisibility::Collapsed);
	}
}

UImage* URootMinimapWidget::GetMarker(int32 Index)
{
	if (!Markers.IsValidIndex(Index))
	{
		UImage* Dot = WidgetTree->ConstructWidget<UImage>();
		Dot->SetBrush(FSlateRoundedBoxBrush(FLinearColor::White, static_cast<float>(RootMinimapDotSize * 0.5),
			FLinearColor(0.01f, 0.008f, 0.006f), 1.5f));
		CenterInCanvas(*MarkerCanvas->AddChildToCanvas(Dot), FVector2D(RootMinimapDotSize));
		Markers.Add(Dot);
	}

	return Markers[Index];
}

#undef LOCTEXT_NAMESPACE
