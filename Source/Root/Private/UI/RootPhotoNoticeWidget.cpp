#include "UI/RootPhotoNoticeWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/Image.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Engine/GameInstance.h"
#include "Engine/Texture2D.h"
#include "Photo/RootPhotoLibrary.h"
#include "UI/RootUIStyle.h"

#define LOCTEXT_NAMESPACE "RootPhotoNoticeWidget"

namespace
{
	const FVector2D RootNoticePictureSize(272.0, 153.0);

	// 왼쪽 아래의 미니맵과 그 위에 뜨는 도전과제 알림보다 위
	const FVector2D RootNoticePosition(22.0, -540.0);

	constexpr float RootNoticeAngle = -4.0f;

	constexpr float RootFlashTime = 0.3f;
	constexpr float RootFlashOpacity = 0.75f;
	constexpr float RootNoticeTime = 2.6f;
	constexpr float RootNoticeArriveTime = 0.35f;
	constexpr float RootNoticeLeaveTime = 0.35f;
	constexpr double RootNoticeSlideDistance = 70.0;

	// 사진을 옮겨 담느라 화면이 잠깐 멈춰도 움직임이 건너뛰어지지 않게 하는 한도
	constexpr float RootNoticeMaxStep = 0.05f;
}

void URootPhotoNoticeWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	UCanvasPanel* Canvas = WidgetTree->ConstructWidget<UCanvasPanel>();
	WidgetTree->RootWidget = Canvas;

	Flash = WidgetTree->ConstructWidget<UImage>();
	UCanvasPanelSlot* FlashSlot = Canvas->AddChildToCanvas(Flash);
	FlashSlot->SetAnchors(FAnchors(0.0f, 0.0f, 1.0f, 1.0f));
	FlashSlot->SetOffsets(FMargin(0.0f));

	Picture = WidgetTree->ConstructWidget<UImage>();
	NoteText = URootUIStyle::CreateText(*WidgetTree, FText::GetEmpty(), 17);
	NoteText->SetColorAndOpacity(FSlateColor(FLinearColor::FromSRGBColor(FColor(74, 58, 38))));
	UVerticalBox* Column = WidgetTree->ConstructWidget<UVerticalBox>();
	Column->AddChildToVerticalBox(Picture);
	Column->AddChildToVerticalBox(NoteText)->SetPadding(FMargin(4.0f, 9.0f, 0.0f, 0.0f));

	Card = URootUIStyle::CreatePanel(*WidgetTree, *Column, FLinearColor::FromSRGBColor(FColor(239, 230, 210)),
		FLinearColor::FromSRGBColor(FColor(188, 174, 146)), 2.0f, FMargin(14.0f, 14.0f, 14.0f, 12.0f));
	Card->SetRenderTransformAngle(RootNoticeAngle);
	UCanvasPanelSlot* CardSlot = Canvas->AddChildToCanvas(Card);
	CardSlot->SetAnchors(FAnchors(0.0f, 1.0f));
	CardSlot->SetAlignment(FVector2D(0.0, 1.0));
	CardSlot->SetPosition(RootNoticePosition);
	CardSlot->SetAutoSize(true);

	SetVisibility(ESlateVisibility::Collapsed);
	SaveFailedHandle = URootPhotoLibrary::Get(*this).OnSaveFailed.AddUObject(this, &URootPhotoNoticeWidget::HandleSaveFailed);
}

void URootPhotoNoticeWidget::NativeDestruct()
{
	const UGameInstance* GameInstance = GetGameInstance();
	if (URootPhotoLibrary* Library = GameInstance ? GameInstance->GetSubsystem<URootPhotoLibrary>() : nullptr)
	{
		Library->OnSaveFailed.Remove(SaveFailedHandle);
	}

	Super::NativeDestruct();
}

void URootPhotoNoticeWidget::ShowPhoto(UTexture2D& Photo)
{
	URootUIStyle::SetImageRegion(*Picture, &Photo,
		URootPhotoLibrary::GetCrop(Photo, RootNoticePictureSize.X / RootNoticePictureSize.Y), RootNoticePictureSize);
	NoteText->SetText(LOCTEXT("Kept", "앨범에 넣었어요"));
	ShownTime = 0.0f;
	ApplyTime();
	SetVisibility(ESlateVisibility::HitTestInvisible);
}

void URootPhotoNoticeWidget::HideNow()
{
	SetVisibility(ESlateVisibility::Collapsed);
}

void URootPhotoNoticeWidget::HandleSaveFailed(int32 PhotoId)
{
	NoteText->SetText(LOCTEXT("SaveFailed", "사진을 저장하지 못했어요"));
}

void URootPhotoNoticeWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	ShownTime += FMath::Min(InDeltaTime, RootNoticeMaxStep);
	if (ShownTime >= RootNoticeTime)
	{
		HideNow();
		return;
	}
	ApplyTime();
}

void URootPhotoNoticeWidget::ApplyTime()
{
	Flash->SetColorAndOpacity(FLinearColor(1.0f, 1.0f, 1.0f, RootFlashOpacity * FMath::Square(1.0f - FMath::Min(ShownTime / RootFlashTime, 1.0f))));

	const float Arrival = 1.0f - FMath::Cube(1.0f - FMath::Clamp(ShownTime / RootNoticeArriveTime, 0.0f, 1.0f));
	const float Leaving = FMath::SmoothStep(RootNoticeTime - RootNoticeLeaveTime, RootNoticeTime, ShownTime);
	Card->SetRenderOpacity(Arrival * (1.0f - Leaving));
	Card->SetRenderTranslation(FVector2D(0.0, RootNoticeSlideDistance * (1.0 - Arrival + Leaving)));
}

#undef LOCTEXT_NAMESPACE
