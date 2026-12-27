#include "UI/RootPoseWheelWidget.h"

#include "Audio/RootAudioSubsystem.h"
#include "Blueprint/WidgetLayoutLibrary.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/Image.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Engine/Texture2D.h"
#include "InputCoreTypes.h"
#include "Photo/RootPhotoPoser.h"
#include "UI/RootUIStyle.h"
#include "UObject/ConstructorHelpers.h"

#define LOCTEXT_NAMESPACE "RootPoseWheelWidget"

namespace
{
	// 그림을 만든 make_wheel.py의 수치와 같아야 함
	constexpr double RootPoseWheelSize = 760.0;
	constexpr double RootPoseHoleRadius = 160.0;

	// 아래의 단추 판을 가리지 않게 화면 가운데에서 위로 올림
	constexpr double RootPoseWheelRise = 100.0;

	// 주인공을 가리지 않게 옆으로 비키는 거리, 화면 가장자리의 여백, 화면 가운데에 비워 두는 폭의 절반.
	// 좁은 화면에서는 이만큼 비도록 판을 줄임
	constexpr double RootPoseWheelShift = 540.0;
	constexpr double RootPoseWheelMargin = 30.0;
	constexpr double RootPoseHeroRoom = 130.0;
	constexpr double RootPoseWheelMinScale = 0.6;
	constexpr double RootPoseIconRadius = 264.0;
	constexpr double RootPoseIconSize = 114.0;
	constexpr double RootPoseCrossSize = 60.0;

	// 이름판의 윗변이 화면 가운데에서 내려온 거리
	constexpr double RootPoseNameTop = 288.0;
	constexpr float RootPoseNameWidth = 190.0f;

	UTexture2D* FindPoseTexture(const TCHAR* Name)
	{
		const FString Path = FString::Printf(TEXT("/Game/Root/Art/UI/T_UI_Pose%s.T_UI_Pose%s"), Name, Name);
		return ConstructorHelpers::FObjectFinderOptional<UTexture2D>(*Path).Get();
	}

	// Offset은 둥근 판의 가운데에서 잰 자리
	void PlaceOnWheel(UCanvasPanel& Canvas, UWidget& Widget, const FVector2D& Offset, const FVector2D& Size)
	{
		UCanvasPanelSlot* CanvasSlot = Canvas.AddChildToCanvas(&Widget);
		CanvasSlot->SetAnchors(FAnchors(0.5f, 0.5f));
		CanvasSlot->SetAlignment(FVector2D(0.5, 0.5));
		CanvasSlot->SetPosition(Offset - FVector2D(0.0, RootPoseWheelRise));
		CanvasSlot->SetSize(Size);
	}
}

URootPoseWheelWidget::URootPoseWheelWidget(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	WheelTexture = FindPoseTexture(TEXT("Wheel"));
	ChosenTexture = FindPoseTexture(TEXT("WheelChosen"));
	CrossTexture = FindPoseTexture(TEXT("Cross"));
	for (const FRootPhotoPose& Pose : URootPhotoPoser::GetPoses())
	{
		PoseTextures.Add(FindPoseTexture(Pose.Asset));
	}
}

int32 URootPoseWheelWidget::GetCellCount()
{
	return URootPhotoPoser::GetPoses().Num() + 1;
}

int32 URootPoseWheelWidget::GetPoseAt(int32 Cell)
{
	const int32 ReleaseCell = GetCellCount() / 2;
	return Cell == ReleaseCell ? INDEX_NONE : Cell < ReleaseCell ? Cell : Cell - 1;
}

int32 URootPoseWheelWidget::GetCellOf(int32 PoseIndex)
{
	const int32 ReleaseCell = GetCellCount() / 2;
	return PoseIndex == INDEX_NONE ? ReleaseCell : PoseIndex < ReleaseCell ? PoseIndex : PoseIndex + 1;
}

void URootPoseWheelWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	UCanvasPanel* Canvas = WidgetTree->ConstructWidget<UCanvasPanel>();
	WidgetTree->RootWidget = Canvas;

	// 판의 밖에서도 마우스의 방향을 알 수 있게 화면 전체에서 받음
	UImage* PointArea = WidgetTree->ConstructWidget<UImage>();
	PointArea->SetColorAndOpacity(FLinearColor::Transparent);
	PointArea->SetVisibility(ESlateVisibility::Visible);
	UCanvasPanelSlot* AreaSlot = Canvas->AddChildToCanvas(PointArea);
	AreaSlot->SetAnchors(FAnchors(0.0f, 0.0f, 1.0f, 1.0f));
	AreaSlot->SetOffsets(FMargin(0.0f));

	// 판과 그림, 이름판을 함께 옆으로 옮김
	WheelCanvas = WidgetTree->ConstructWidget<UCanvasPanel>();
	WheelCanvas->SetVisibility(ESlateVisibility::HitTestInvisible);
	UCanvasPanelSlot* WheelSlot = Canvas->AddChildToCanvas(WheelCanvas);
	WheelSlot->SetAnchors(FAnchors(0.0f, 0.0f, 1.0f, 1.0f));
	WheelSlot->SetOffsets(FMargin(0.0f));

	const auto AddImage = [this](UTexture2D* Texture, const FVector2D& Offset, double Size)
	{
		UImage* Image = URootUIStyle::CreateImage(*WidgetTree, Texture, static_cast<float>(Size));
		Image->SetVisibility(ESlateVisibility::HitTestInvisible);
		PlaceOnWheel(*WheelCanvas, *Image, Offset, FVector2D(Size));
		return Image;
	};
	AddImage(WheelTexture, FVector2D::ZeroVector, RootPoseWheelSize);
	ChosenImage = AddImage(ChosenTexture, FVector2D::ZeroVector, RootPoseWheelSize);
	for (int32 Cell = 0; Cell < GetCellCount(); ++Cell)
	{
		const double Angle = UE_DOUBLE_TWO_PI * Cell / GetCellCount();
		const FVector2D Offset = FVector2D(FMath::Sin(Angle), -FMath::Cos(Angle)) * RootPoseIconRadius;
		const int32 PoseIndex = GetPoseAt(Cell);
		if (PoseIndex == INDEX_NONE)
		{
			AddImage(CrossTexture, Offset, RootPoseCrossSize);
		}
		else
		{
			AddImage(PoseTextures[PoseIndex], Offset, RootPoseIconSize);
		}
	}

	NameText = URootUIStyle::CreateText(*WidgetTree, FText::GetEmpty(), 22);
	NameText->SetColorAndOpacity(FSlateColor(URootUIStyle::GetTitleColor()));
	NameText->SetJustification(ETextJustify::Center);
	USizeBox* NameBox = WidgetTree->ConstructWidget<USizeBox>();
	NameBox->SetMinDesiredWidth(RootPoseNameWidth);
	NameBox->SetContent(NameText);
	UBorder* NamePlate = WidgetTree->ConstructWidget<UBorder>();
	NamePlate->SetContent(NameBox);
	NamePlate->SetVisibility(ESlateVisibility::HitTestInvisible);
	URootUIStyle::ApplyPlate(*NamePlate);
	UCanvasPanelSlot* NameSlot = WheelCanvas->AddChildToCanvas(NamePlate);
	NameSlot->SetAnchors(FAnchors(0.5f, 0.5f));
	NameSlot->SetAlignment(FVector2D(0.5, 0.0));
	NameSlot->SetPosition(FVector2D(0.0, RootPoseNameTop));
	NameSlot->SetAutoSize(true);
}

void URootPoseWheelWidget::Open(int32 PoseIndex, bool bOnLeft)
{
	const double ScreenWidth = UWidgetLayoutLibrary::GetViewportSize(this).X / FMath::Max(UWidgetLayoutLibrary::GetViewportScale(this), 0.01f);
	const double SideRoom = ScreenWidth * 0.5 - RootPoseWheelMargin;
	WheelScale = FMath::Clamp((SideRoom - RootPoseHeroRoom) / RootPoseWheelSize, RootPoseWheelMinScale, 1.0);
	WheelShift = FMath::Clamp(SideRoom - RootPoseWheelSize * WheelScale * 0.5, 0.0, RootPoseWheelShift) * (bOnLeft ? -1.0 : 1.0);

	// 화면 가운데를 기준으로 줄어들므로 판의 높이가 그대로이게 되돌림
	WheelCanvas->SetRenderScale(FVector2D(WheelScale));
	WheelCanvas->SetRenderTranslation(FVector2D(WheelShift, -RootPoseWheelRise * (1.0 - WheelScale)));

	StartCell = GetCellOf(PoseIndex);
	PointedCell = INDEX_NONE;
	PointAt(StartCell);
}

int32 URootPoseWheelWidget::FindCell(const FGeometry& Geometry, const FPointerEvent& MouseEvent) const
{
	const FVector2D Center = FVector2D(Geometry.GetLocalSize()) * 0.5 + FVector2D(WheelShift, -RootPoseWheelRise);
	const FVector2D Offset = (FVector2D(Geometry.AbsoluteToLocal(MouseEvent.GetScreenSpacePosition())) - Center) / WheelScale;
	if (Offset.SizeSquared() < FMath::Square(RootPoseHoleRadius))
	{
		return INDEX_NONE;
	}

	const double Turn = FMath::Atan2(Offset.X, -Offset.Y) / UE_DOUBLE_TWO_PI + 1.0;
	return FMath::RoundToInt32(Turn * GetCellCount()) % GetCellCount();
}

void URootPoseWheelWidget::PointAt(int32 Cell)
{
	if (Cell == PointedCell)
	{
		return;
	}

	PointedCell = Cell;
	const int32 PoseIndex = GetPoseAt(Cell);
	ChosenImage->SetRenderTransformAngle(360.0f * Cell / GetCellCount());
	NameText->SetText(PoseIndex == INDEX_NONE ? LOCTEXT("Release", "포즈 풀기") : URootPhotoPoser::GetPoses()[PoseIndex].Name);
}

FReply URootPoseWheelWidget::NativeOnMouseMove(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	const int32 FoundCell = FindCell(InGeometry, InMouseEvent);
	const int32 Cell = FoundCell == INDEX_NONE ? StartCell : FoundCell;
	if (Cell != PointedCell)
	{
		PointAt(Cell);
		URootAudioSubsystem::Play(this, ERootSound::Hover, 0.5f);
		if (OnPointed)
		{
			OnPointed(GetPoseAt(Cell));
		}
	}
	return FReply::Handled();
}

FReply URootPoseWheelWidget::NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	const int32 Cell = FindCell(InGeometry, InMouseEvent);
	if (Cell != INDEX_NONE && InMouseEvent.GetEffectingButton() == EKeys::LeftMouseButton)
	{
		URootAudioSubsystem::Play(this, ERootSound::Button, 0.7f);
		OnChosen(GetPoseAt(Cell));
	}
	else
	{
		OnCancelled();
	}
	return FReply::Handled();
}

#undef LOCTEXT_NAMESPACE
