#include "UI/RootMapWidget.h"

#include "Blueprint/WidgetTree.h"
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

#define LOCTEXT_NAMESPACE "RootMapWidget"

void URootMapWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	URootUIStyle::ApplyFonts(*WidgetTree);
	URootUIStyle::ApplyWindow(*AreaText);
	URootUIStyle::ApplyTitle(*AreaText);

	DefaultBrush = MapImage->GetBrush();

	// 위쪽이 월드의 +X이므로 Yaw만큼 돌리면 바라보는 방향이 됨
	PlayerText = AddMarkerText();
	PlayerText->SetText(INVTEXT("▲"));
	PlayerText->SetColorAndOpacity(FSlateColor(PlayerColor));
}

void URootMapWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	Refresh();
}

void URootMapWidget::Refresh()
{
	const APawn* PlayerPawn = GetOwningPlayerPawn();
	ARootMapArea* NewArea = nullptr;
	for (ARootMapArea* Candidate : TActorRange<ARootMapArea>(GetWorld()))
	{
		if (PlayerPawn && Candidate->ContainsLocation(PlayerPawn->GetActorLocation()))
		{
			NewArea = Candidate;
			break;
		}
	}

	if (NewArea != Area || !NewArea)
	{
		Area = NewArea;
		AreaText->SetText(Area ? Area->GetAreaName() : LOCTEXT("NoArea", "지도에 없는 곳"));
		MapImage->SetBrush(DefaultBrush);
		if (Area && Area->GetMapTexture())
		{
			MapImage->SetBrushFromTexture(Area->GetMapTexture());
		}
	}

	UpdateMarkers();
}

void URootMapWidget::UpdateMarkers()
{
	int32 MarkerCount = 0;
	if (Area)
	{
		for (const AActor* Actor : TActorRange<AActor>(GetWorld()))
		{
			const URootMapMarkerComponent* Marker = Actor->FindComponentByClass<URootMapMarkerComponent>();
			if (!Marker || !Marker->IsShown() || !Area->ContainsLocation(Actor->GetActorLocation()))
			{
				continue;
			}

			UTextBlock* MarkerText = GetMarkerText(MarkerCount++);
			MarkerText->SetText(FText::Format(INVTEXT("● {0}"), Marker->GetLabel()));
			MarkerText->SetColorAndOpacity(FSlateColor(Marker->GetColor()));
			MarkerText->SetVisibility(ESlateVisibility::HitTestInvisible);
			PlaceMarker(*MarkerText, Area->GetMapPosition(Actor->GetActorLocation()));
		}
	}

	for (int32 Index = MarkerCount; Index < MarkerTexts.Num(); ++Index)
	{
		MarkerTexts[Index]->SetVisibility(ESlateVisibility::Collapsed);
	}

	const APawn* PlayerPawn = GetOwningPlayerPawn();
	const bool bShowPlayer = Area && PlayerPawn;
	PlayerText->SetVisibility(bShowPlayer ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	if (bShowPlayer)
	{
		PlaceMarker(*PlayerText, Area->GetMapPosition(PlayerPawn->GetActorLocation()));
		PlayerText->SetRenderTransformAngle(PlayerPawn->GetActorRotation().Yaw);
	}
}

UTextBlock* URootMapWidget::GetMarkerText(int32 Index)
{
	if (!MarkerTexts.IsValidIndex(Index))
	{
		MarkerTexts.Add(AddMarkerText());
	}

	return MarkerTexts[Index];
}

UTextBlock* URootMapWidget::AddMarkerText()
{
	UTextBlock* MarkerText = WidgetTree->ConstructWidget<UTextBlock>();

	FSlateFontInfo Font = MarkerText->GetFont();
	Font.Size = MarkerFontSize;
	MarkerText->SetFont(Font);
	URootUIStyle::ApplyText(*MarkerText);
	MapCanvas->AddChildToCanvas(MarkerText)->SetAutoSize(true);
	return MarkerText;
}

void URootMapWidget::PlaceMarker(UTextBlock& MarkerText, const FVector2D& MapPosition)
{
	// 앵커를 비율로 옮기면 지도 위젯의 크기를 몰라도 됨
	UCanvasPanelSlot* CanvasSlot = CastChecked<UCanvasPanelSlot>(MarkerText.Slot);
	CanvasSlot->SetAnchors(FAnchors(MapPosition.X, MapPosition.Y));
	CanvasSlot->SetAlignment(FVector2D(0.5, 0.5));
	CanvasSlot->SetPosition(FVector2D::ZeroVector);
}

#undef LOCTEXT_NAMESPACE
