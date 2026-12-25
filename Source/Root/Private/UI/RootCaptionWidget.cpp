#include "UI/RootCaptionWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/TextBlock.h"
#include "UI/RootUIStyle.h"

void URootCaptionWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	UCanvasPanel* Canvas = WidgetTree->ConstructWidget<UCanvasPanel>();
	WidgetTree->RootWidget = Canvas;

	CaptionText = URootUIStyle::CreateText(*WidgetTree, FText::GetEmpty(), 18);
	CaptionText->SetShadowOffset(FVector2D(1.0, 2.0));
	CaptionText->SetShadowColorAndOpacity(FLinearColor(0.0f, 0.0f, 0.0f, 0.7f));
	UCanvasPanelSlot* CaptionSlot = Canvas->AddChildToCanvas(CaptionText);
	CaptionSlot->SetAnchors(FAnchors(1.0f, 1.0f));
	CaptionSlot->SetAlignment(FVector2D(1.0, 1.0));
	CaptionSlot->SetPosition(FVector2D(-48.0, -40.0));
	CaptionSlot->SetAutoSize(true);
	SetVisibility(ESlateVisibility::HitTestInvisible);
}

void URootCaptionWidget::SetCaption(const FText& Caption)
{
	CaptionText->SetText(Caption);
}
