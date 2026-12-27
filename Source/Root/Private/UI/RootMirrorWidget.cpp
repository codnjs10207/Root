#include "UI/RootMirrorWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Building/RootMirror.h"
#include "Components/Border.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/Image.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Core/RootGameState.h"
#include "Core/RootPlayerState.h"
#include "Engine/Texture2D.h"
#include "InputCoreTypes.h"
#include "Player/RootAppearanceComponent.h"
#include "Player/RootCharacter.h"
#include "Player/RootPlayerController.h"
#include "UI/RootButton.h"
#include "UI/RootColorWheelWidget.h"
#include "UI/RootUIMotion.h"
#include "UI/RootUIStyle.h"

#define LOCTEXT_NAMESPACE "RootMirrorWidget"

namespace
{
	constexpr float RootMirrorPictureSize = 64.0f;
	constexpr float RootMirrorNameWidth = 190.0f;
	constexpr float RootMirrorLockedOpacity = 0.35f;

	// 정면을 보는 방향과, 악세서리를 바꿀 때 등을 보이는 방향
	constexpr float RootFrontYaw = -12.0f;
	constexpr float RootBackYaw = 160.0f;
	constexpr float RootMaxYaw = 180.0f;
	constexpr float RootTurnSpeed = 9.0f;

	// 화면 너비의 이만큼을 끌면 반 바퀴를 돎
	constexpr float RootHalfTurnWidth = 0.22f;

	UHorizontalBoxSlot* PlaceInMirrorRow(UHorizontalBox& Row, UWidget* Widget, float RightPadding)
	{
		UHorizontalBoxSlot* RowSlot = Row.AddChildToHorizontalBox(Widget);
		RowSlot->SetPadding(FMargin(0.0f, 0.0f, RightPadding, 0.0f));
		RowSlot->SetVerticalAlignment(VAlign_Center);
		return RowSlot;
	}
}

void URootMirrorWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	UCanvasPanel* Canvas = WidgetTree->ConstructWidget<UCanvasPanel>();
	WidgetTree->RootWidget = Canvas;

	// 캔버스는 마우스를 받지 않으므로, 창 밖을 끌 수 있게 투명한 판을 깔아 둠
	UImage* DragArea = WidgetTree->ConstructWidget<UImage>();
	DragArea->SetColorAndOpacity(FLinearColor::Transparent);
	DragArea->SetVisibility(ESlateVisibility::Visible);
	UCanvasPanelSlot* DragSlot = Canvas->AddChildToCanvas(DragArea);
	DragSlot->SetAnchors(FAnchors(0.0f, 0.0f, 1.0f, 1.0f));
	DragSlot->SetOffsets(FMargin(0.0f));
}

void URootMirrorWidget::NativeConstruct()
{
	Super::NativeConstruct();

	const ARootCharacter* Character = GetOwningPlayerPawn<ARootCharacter>();
	if (!Mirror.IsValid() || !Character || !Rows.IsEmpty())
	{
		return;
	}

	Mirror->StartLook(*GetOwningPlayer());
	CreateWindow(*Character->GetAppearance());
	TargetYaw = RootFrontYaw;
	SetYaw(TargetYaw);
}

void URootMirrorWidget::NativeDestruct()
{
	if (Mirror.IsValid() && GetOwningPlayer())
	{
		Mirror->EndLook(*GetOwningPlayer());
	}

	Super::NativeDestruct();
}

ARootPlayerState* URootMirrorWidget::GetRootPlayerState() const
{
	const APlayerController* PlayerController = GetOwningPlayer();
	return PlayerController ? PlayerController->GetPlayerState<ARootPlayerState>() : nullptr;
}

void URootMirrorWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	if (!bDragging && !FMath::IsNearlyEqual(Yaw, TargetYaw, 0.1f))
	{
		SetYaw(FMath::FInterpTo(Yaw, TargetYaw, InDeltaTime, RootTurnSpeed));
	}
}

FReply URootMirrorWidget::NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	if (InMouseEvent.GetEffectingButton() != EKeys::LeftMouseButton)
	{
		return Super::NativeOnMouseButtonDown(InGeometry, InMouseEvent);
	}

	bDragging = true;
	return FReply::Handled().CaptureMouse(TakeWidget());
}

FReply URootMirrorWidget::NativeOnMouseButtonUp(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	if (!bDragging || InMouseEvent.GetEffectingButton() != EKeys::LeftMouseButton)
	{
		return Super::NativeOnMouseButtonUp(InGeometry, InMouseEvent);
	}

	// 손을 놓은 방향 그대로 있게 함
	bDragging = false;
	TargetYaw = Yaw;
	return FReply::Handled().ReleaseMouseCapture();
}

FReply URootMirrorWidget::NativeOnMouseMove(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	// 창 밖에서 손을 놓았으면 끌기를 끝냄
	bDragging = bDragging && InMouseEvent.IsMouseButtonDown(EKeys::LeftMouseButton);
	if (!bDragging)
	{
		return Super::NativeOnMouseMove(InGeometry, InMouseEvent);
	}

	const double HalfTurn = FMath::Max(InGeometry.GetAbsoluteSize().X * RootHalfTurnWidth, 1.0);
	const float Turned = static_cast<float>(InMouseEvent.GetCursorDelta().X / HalfTurn) * RootMaxYaw;
	SetYaw(FMath::Clamp(Yaw - Turned, -RootMaxYaw, RootMaxYaw));
	TargetYaw = Yaw;
	return FReply::Handled();
}

void URootMirrorWidget::CreateWindow(const URootAppearanceComponent& Appearance)
{
	UVerticalBox* Column = WidgetTree->ConstructWidget<UVerticalBox>();
	Window = URootUIStyle::CreateWindow(*WidgetTree, *Column);
	UCanvasPanelSlot* WindowSlot = CastChecked<UCanvasPanel>(WidgetTree->RootWidget)->AddChildToCanvas(Window);
	WindowSlot->SetAnchors(FAnchors(1.0f, 0.5f));
	WindowSlot->SetAlignment(FVector2D(1.0, 0.5));
	WindowSlot->SetPosition(FVector2D(-60.0, 0.0));
	WindowSlot->SetAutoSize(true);

	Column->AddChildToVerticalBox(CreateTitleRow());
	AddRow(*Column, LOCTEXT("Hat", "모자"), &FRootAppearance::HeadDecor, MakeOptions(Appearance.GetHeadDecors()), RootFrontYaw);
	AddRow(*Column, LOCTEXT("Body", "몸 색상"), &FRootAppearance::BodyColor,
		MakeOptions(Appearance.GetBodyColors(), URootAppearanceComponent::GetBodyPlateColor()), RootFrontYaw,
		&FRootAppearance::CustomBodyColor);
	AddRow(*Column, LOCTEXT("Eye", "눈빛 색상"), &FRootAppearance::EyeColor,
		MakeOptions(Appearance.GetEyeColors(), FLinearColor::White), RootFrontYaw,
		&FRootAppearance::CustomEyeColor);
	AddRow(*Column, LOCTEXT("Accessory", "악세서리"), &FRootAppearance::BackDecor, MakeOptions(Appearance.GetBackDecors()), RootBackYaw);

	UVerticalBoxSlot* ResetSlot = Column->AddChildToVerticalBox(
		URootButton::Create(*WidgetTree, LOCTEXT("Reset", "처음 모습으로"), 17, [this]() { Reset(); }));
	ResetSlot->SetHorizontalAlignment(HAlign_Right);
	ResetSlot->SetPadding(FMargin(0.0f, 30.0f, 0.0f, 0.0f));
}

UWidget* URootMirrorWidget::CreateTitleRow()
{
	UHorizontalBox* Line = WidgetTree->ConstructWidget<UHorizontalBox>();
	UTextBlock* Title = URootUIStyle::CreateText(*WidgetTree, LOCTEXT("Title", "거울"), 28);
	URootUIStyle::ApplyTitle(*Title);
	PlaceInMirrorRow(*Line, Title, 0.0f)->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
	PlaceInMirrorRow(*Line, URootButton::Create(*WidgetTree, LOCTEXT("Close", "닫기"), 18, [this]()
	{
		if (ARootPlayerController* PlayerController = Cast<ARootPlayerController>(GetOwningPlayer()))
		{
			PlayerController->CloseModal();
		}
	}), 0.0f);
	return Line;
}

void URootMirrorWidget::AddRow(UVerticalBox& Column, const FText& Title, int32 FRootAppearance::* Value, TArray<FOption> Options,
	float ViewYaw, FColor FRootAppearance::* CustomColor)
{
	const int32 RowIndex = Rows.Num();
	UHorizontalBox* Line = WidgetTree->ConstructWidget<UHorizontalBox>();
	Column.AddChildToVerticalBox(Line)->SetPadding(FMargin(0.0f, 24.0f, 0.0f, 0.0f));

	UTextBlock* TitleText = URootUIStyle::CreateText(*WidgetTree, Title, 22);
	URootUIStyle::ApplyTitle(*TitleText);
	PlaceInMirrorRow(*Line, TitleText, 36.0f)->SetSize(FSlateChildSize(ESlateSizeRule::Fill));

	AddArrow(*Line, LOCTEXT("Previous", "◀"), RowIndex, -1);

	UImage* Picture = WidgetTree->ConstructWidget<UImage>();
	URootUIStyle::SetImageSize(*Picture, FVector2D(RootMirrorPictureSize));
	UWidget* PictureSlot = URootUIStyle::CreateSlot(*WidgetTree, *Picture);
	if (CustomColor)
	{
		PictureSlot = URootButton::CreateWithContent(*WidgetTree, *PictureSlot, FMargin(0.0f),
			[this, RowIndex]() { OpenColorWheel(RowIndex); });
		PictureSlot->SetToolTip(URootUIStyle::CreateToolTip(*WidgetTree, LOCTEXT("PickColor", "눌러서 색 직접 고르기"), FText::GetEmpty()));
	}
	PlaceInMirrorRow(*Line, PictureSlot, 0.0f);

	UTextBlock* NameText = URootUIStyle::CreateText(*WidgetTree, FText::GetEmpty(), 18);
	NameText->SetJustification(ETextJustify::Center);
	NameText->SetAutoWrapText(true);
	USizeBox* NameBox = WidgetTree->ConstructWidget<USizeBox>();
	NameBox->SetWidthOverride(RootMirrorNameWidth);
	NameBox->AddChild(NameText);
	PlaceInMirrorRow(*Line, NameBox, 0.0f);

	AddArrow(*Line, LOCTEXT("Next", "▶"), RowIndex, 1);

	FRow& Row = Rows.AddDefaulted_GetRef();
	Row.Value = Value;
	Row.Options = MoveTemp(Options);
	Row.NameText = NameText;
	Row.Picture = Picture;
	Row.ViewYaw = ViewYaw;
	Row.CustomColor = CustomColor;
	if (const ARootPlayerState* RootPlayerState = GetRootPlayerState())
	{
		Row.ShownIndex = RootPlayerState->GetAppearance().*Value;
	}
	ShowOption(Row);
}

void URootMirrorWidget::AddArrow(UHorizontalBox& Line, const FText& Arrow, int32 RowIndex, int32 Step)
{
	PlaceInMirrorRow(Line, URootButton::Create(*WidgetTree, Arrow, 20,
		[this, RowIndex, Step]() { ShowNext(RowIndex, Step); }), Step < 0 ? 10.0f : 0.0f);
}

TArray<URootMirrorWidget::FOption> URootMirrorWidget::MakeOptions(const TArray<FRootColorOption>& Colors, const FLinearColor& Tint)
{
	TArray<FOption> Options;
	for (const FRootColorOption& Color : Colors)
	{
		Options.Add({ Color.Name, nullptr, Color.Color * Tint, Color.RequiredExhibits });
	}
	return Options;
}

TArray<URootMirrorWidget::FOption> URootMirrorWidget::MakeOptions(const TArray<FRootDecorOption>& Decors)
{
	TArray<FOption> Options;
	for (const FRootDecorOption& Decor : Decors)
	{
		// 아무것도 달지 않는 항목은 빈칸으로 보임
		const FLinearColor Color = Decor.Icon ? FLinearColor::White : FLinearColor::Transparent;
		Options.Add({ Decor.Name, Decor.Icon, Color, Decor.RequiredExhibits });
	}
	return Options;
}

bool URootMirrorWidget::IsUnlocked(const FOption& Option) const
{
	const ARootGameState* RootGameState = GetWorld()->GetGameState<ARootGameState>();
	return Option.RequiredExhibits <= 0 || (RootGameState && RootGameState->GetExhibits().Num() >= Option.RequiredExhibits);
}

void URootMirrorWidget::ShowNext(int32 RowIndex, int32 Step)
{
	FRow& Row = Rows[RowIndex];
	ARootPlayerState* RootPlayerState = GetRootPlayerState();
	if (!RootPlayerState || Row.Options.IsEmpty())
	{
		return;
	}

	Row.ShownIndex = (Row.ShownIndex + Step + Row.Options.Num()) % Row.Options.Num();
	ShowOption(Row);
	if (!IsUnlocked(Row.Options[Row.ShownIndex]))
	{
		return;
	}

	FRootAppearance Appearance = RootPlayerState->GetAppearance();
	Appearance.*Row.Value = Row.ShownIndex;
	if (Row.CustomColor)
	{
		Appearance.*Row.CustomColor = FColor(0, 0, 0, 0);
	}
	RootPlayerState->SetAppearance(Appearance);
	ShowOption(Row);
	TargetYaw = Row.ViewYaw;
	PlayPose();
}

void URootMirrorWidget::PlayPose() const
{
	if (Mirror.IsValid())
	{
		Mirror->PlayPose(*GetOwningPlayer());
	}
}

void URootMirrorWidget::OpenColorWheel(int32 RowIndex)
{
	ColorWheel = CreateWidget<URootColorWheelWidget>(this);
	ColorWheel->SetInitialColor(Rows[RowIndex].Picture->GetColorAndOpacity().ToFColor(true));
	ColorWheel->OnColorChanged = [this, RowIndex](const FColor& Color) { SetCustomColor(RowIndex, Color); };
	ColorWheel->OnColorPicked = [this]() { PlayPose(); };
	ColorWheel->OnClosed = [this]() { CloseColorWheel(); };

	// 캐릭터를 가리지 않게, 고르는 동안 거울 창이 있던 자리에 놓음
	URootUIMotion::Show(*Window, false);
	UCanvasPanelSlot* WheelSlot = CastChecked<UCanvasPanel>(WidgetTree->RootWidget)->AddChildToCanvas(ColorWheel);
	WheelSlot->SetAnchors(FAnchors(1.0f, 0.5f));
	WheelSlot->SetAlignment(FVector2D(1.0, 0.5));
	WheelSlot->SetPosition(FVector2D(-90.0, 0.0));
	WheelSlot->SetAutoSize(true);
	URootUIMotion::Play(*ColorWheel, ERootMotion::Fade);
	TargetYaw = Rows[RowIndex].ViewYaw;
}

void URootMirrorWidget::CloseColorWheel()
{
	if (ColorWheel)
	{
		URootUIMotion::Show(*ColorWheel, false);
		ColorWheel = nullptr;
		URootUIMotion::Show(*Window, true, ESlateVisibility::Visible);
	}
}

void URootMirrorWidget::SetCustomColor(int32 RowIndex, const FColor& Color)
{
	FRow& Row = Rows[RowIndex];
	if (ARootPlayerState* RootPlayerState = GetRootPlayerState())
	{
		FRootAppearance Appearance = RootPlayerState->GetAppearance();
		Row.ShownIndex = Appearance.*Row.Value;
		Appearance.*Row.CustomColor = Color.WithAlpha(MAX_uint8);
		RootPlayerState->SetAppearance(Appearance);
		ShowOption(Row);
	}
}

void URootMirrorWidget::ShowOption(const FRow& Row) const
{
	if (!Row.Options.IsValidIndex(Row.ShownIndex))
	{
		return;
	}

	const ARootPlayerState* RootPlayerState = GetRootPlayerState();
	const bool bShowsChosen = RootPlayerState && RootPlayerState->GetAppearance().*Row.Value == Row.ShownIndex;
	if (Row.CustomColor && bShowsChosen && (RootPlayerState->GetAppearance().*Row.CustomColor).A > 0)
	{
		Row.Picture->SetColorAndOpacity(FLinearColor::FromSRGBColor(RootPlayerState->GetAppearance().*Row.CustomColor));
		Row.Picture->SetRenderOpacity(1.0f);
		Row.NameText->SetText(LOCTEXT("Custom", "직접 고른 색"));
		return;
	}

	const FOption& Option = Row.Options[Row.ShownIndex];
	const bool bUnlocked = IsUnlocked(Option);
	Row.Picture->SetBrushResourceObject(Option.Icon);
	Row.Picture->SetColorAndOpacity(Option.Color);
	Row.Picture->SetRenderOpacity(bUnlocked ? 1.0f : RootMirrorLockedOpacity);
	Row.NameText->SetText(bUnlocked ? Option.Name : FText::Format(LOCTEXT("Locked", "{0}\n유물 {1}종 전시하면 열림"),
		Option.Name, FText::AsNumber(Option.RequiredExhibits)));
}

void URootMirrorWidget::Reset()
{
	ARootPlayerState* RootPlayerState = GetRootPlayerState();
	if (!RootPlayerState)
	{
		return;
	}

	const FRootAppearance Appearance;
	RootPlayerState->SetAppearance(Appearance);
	for (FRow& Row : Rows)
	{
		Row.ShownIndex = Appearance.*Row.Value;
		ShowOption(Row);
	}
	TargetYaw = RootFrontYaw;
}

void URootMirrorWidget::SetYaw(float NewYaw)
{
	Yaw = NewYaw;
	if (Mirror.IsValid() && GetOwningPlayerPawn())
	{
		Mirror->TurnViewer(*GetOwningPlayerPawn(), Yaw);
	}
}

#undef LOCTEXT_NAMESPACE
