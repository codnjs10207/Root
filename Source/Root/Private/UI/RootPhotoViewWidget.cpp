#include "UI/RootPhotoViewWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/Image.h"
#include "Components/ScaleBox.h"
#include "Components/TextBlock.h"
#include "Engine/Texture2D.h"
#include "InputCoreTypes.h"
#include "Photo/RootPhotoLibrary.h"
#include "UI/RootButton.h"
#include "UI/RootUIStyle.h"

#define LOCTEXT_NAMESPACE "RootPhotoViewWidget"

namespace
{
	const FMargin RootPhotoViewMargin(120.0f, 60.0f, 120.0f, 120.0f);
	constexpr float RootPhotoViewDarkness = 0.88f;
	constexpr float RootPhotoViewBottom = 34.0f;
}

void URootPhotoViewWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	SetIsFocusable(true);

	UCanvasPanel* Canvas = WidgetTree->ConstructWidget<UCanvasPanel>();
	WidgetTree->RootWidget = Canvas;

	UImage* Backdrop = WidgetTree->ConstructWidget<UImage>();
	Backdrop->SetColorAndOpacity(FLinearColor(0.0f, 0.0f, 0.0f, RootPhotoViewDarkness));
	UCanvasPanelSlot* BackdropSlot = Canvas->AddChildToCanvas(Backdrop);
	BackdropSlot->SetAnchors(FAnchors(0.0f, 0.0f, 1.0f, 1.0f));
	BackdropSlot->SetOffsets(FMargin(0.0f));

	Picture = URootUIStyle::CreateImage(*WidgetTree, nullptr, 1.0f);
	UScaleBox* PictureBox = WidgetTree->ConstructWidget<UScaleBox>();
	PictureBox->SetStretch(EStretch::ScaleToFit);
	PictureBox->SetContent(Picture);
	UCanvasPanelSlot* PictureSlot = Canvas->AddChildToCanvas(PictureBox);
	PictureSlot->SetAnchors(FAnchors(0.0f, 0.0f, 1.0f, 1.0f));
	PictureSlot->SetOffsets(RootPhotoViewMargin);

	UHorizontalBox* Row = WidgetTree->ConstructWidget<UHorizontalBox>();
	Row->AddChildToHorizontalBox(URootButton::Create(*WidgetTree, LOCTEXT("Newer", "이전"), 18, [this]() { Step(-1); }));
	DateText = URootUIStyle::CreateText(*WidgetTree, FText::GetEmpty(), 20);
	UHorizontalBoxSlot* DateSlot = Row->AddChildToHorizontalBox(DateText);
	DateSlot->SetPadding(FMargin(30.0f, 0.0f));
	DateSlot->SetVerticalAlignment(VAlign_Center);
	Row->AddChildToHorizontalBox(URootButton::Create(*WidgetTree, LOCTEXT("Older", "다음"), 18, [this]() { Step(1); }));
	Row->AddChildToHorizontalBox(URootButton::Create(*WidgetTree, LOCTEXT("Close", "닫기"), 18, [this]() { Close(); }))
		->SetPadding(FMargin(30.0f, 0.0f, 0.0f, 0.0f));
	UCanvasPanelSlot* RowSlot = Canvas->AddChildToCanvas(Row);
	RowSlot->SetAnchors(FAnchors(0.5f, 1.0f));
	RowSlot->SetAlignment(FVector2D(0.5, 1.0));
	RowSlot->SetPosition(FVector2D(0.0, -RootPhotoViewBottom));
	RowSlot->SetAutoSize(true);
}

void URootPhotoViewWidget::NativeConstruct()
{
	Super::NativeConstruct();

	SetKeyboardFocus();
}

void URootPhotoViewWidget::ShowPhoto(int32 NewPhotoId)
{
	PhotoId = NewPhotoId;
	DateText->SetText(URootPhotoLibrary::DescribeDate(PhotoId));
	URootPhotoLibrary::Get(*this).Load(PhotoId, ERootPhotoSize::Full,
		[WeakThis = TWeakObjectPtr<URootPhotoViewWidget>(this), NewPhotoId](UTexture2D* Texture)
		{
			// 읽는 동안 다음 사진으로 넘겼을 수 있음
			if (WeakThis.IsValid() && WeakThis->PhotoId == NewPhotoId)
			{
				const FVector2D Size = Texture ? FVector2D(Texture->GetSizeX(), Texture->GetSizeY()) : FVector2D::UnitVector;
				URootUIStyle::SetImageRegion(*WeakThis->Picture, Texture, FBox2f(FVector2f::ZeroVector, FVector2f::One()), Size);
			}
		});
}

void URootPhotoViewWidget::Step(int32 Count)
{
	const TArray<int32>& Photos = URootPhotoLibrary::Get(*this).GetPhotos();
	const int32 Index = Photos.IndexOfByKey(PhotoId);
	if (Index != INDEX_NONE && Photos.IsValidIndex(Index + Count))
	{
		ShowPhoto(Photos[Index + Count]);
	}
}

void URootPhotoViewWidget::Close()
{
	if (OnClosed)
	{
		OnClosed(PhotoId);
	}
}

FReply URootPhotoViewWidget::NativeOnPreviewKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent)
{
	const FKey Key = InKeyEvent.GetKey();
	if (Key == EKeys::Left)
	{
		Step(-1);
	}
	else if (Key == EKeys::Right)
	{
		Step(1);
	}
	else if (Key == EKeys::Escape && !InKeyEvent.IsRepeat())
	{
		Close();
	}
	return FReply::Handled();
}

FReply URootPhotoViewWidget::NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	Close();
	return FReply::Handled();
}

#undef LOCTEXT_NAMESPACE
