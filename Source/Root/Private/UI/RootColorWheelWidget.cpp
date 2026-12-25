#include "UI/RootColorWheelWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/Image.h"
#include "Components/SizeBox.h"
#include "Components/Spacer.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Engine/Texture2D.h"
#include "InputCoreTypes.h"
#include "UI/RootButton.h"
#include "UI/RootUIStyle.h"

#define LOCTEXT_NAMESPACE "RootColorWheelWidget"

namespace
{
	constexpr float RootWheelSize = 330.0f;
	constexpr float RootRingHandleSize = 44.0f;
	constexpr float RootDiscHandleSize = 24.0f;
	constexpr int32 RootRingPixels = 512;
	constexpr int32 RootDiscPixels = 192;

	// 고리의 바깥 반지름을 1로 한 크기
	constexpr float RootRingInner = 0.69f;
	constexpr float RootDiscRadius = 0.58f;

	const FVector2D RootChipSize(56.0, 32.0);

	// 노랑과 주황을 넓게 보여 주는 고리. 오른쪽에서 시계 반대 방향으로 잰 각도마다의 색조
	constexpr int32 RootHueKeyCount = 7;
	constexpr float RootHueAngles[RootHueKeyCount] = { 0.0f, 120.0f, 165.0f, 210.0f, 270.0f, 325.0f, 360.0f };
	constexpr float RootHueStep = 60.0f;

	float AngleToHue(float Angle)
	{
		for (int32 Key = 1; Key < RootHueKeyCount; ++Key)
		{
			if (Angle <= RootHueAngles[Key])
			{
				return RootHueStep * (Key - 1 + (Angle - RootHueAngles[Key - 1]) / (RootHueAngles[Key] - RootHueAngles[Key - 1]));
			}
		}
		return 0.0f;
	}

	float HueToAngle(float Hue)
	{
		const int32 Key = FMath::Clamp(FMath::FloorToInt32(Hue / RootHueStep), 0, RootHueKeyCount - 2);
		return FMath::Lerp(RootHueAngles[Key], RootHueAngles[Key + 1], Hue / RootHueStep - Key);
	}

	float PositionToHue(const FVector2D& Position)
	{
		const double Angle = FMath::RadiansToDegrees(FMath::Atan2(-Position.Y, Position.X));
		return AngleToHue(static_cast<float>(Angle < 0.0 ? Angle + 360.0 : Angle));
	}

	// 반지름이 1인 원과 가로세로 -1~1인 네모를 빈틈없이 맞바꿈
	FVector2D DiscToSquare(const FVector2D& Disc)
	{
		const double Root = 2.0 * UE_DOUBLE_SQRT_2;
		const double Difference = Disc.X * Disc.X - Disc.Y * Disc.Y;
		const auto Convert = [](double Base, double Offset)
		{
			return 0.5 * (FMath::Sqrt(FMath::Max(Base + Offset, 0.0)) - FMath::Sqrt(FMath::Max(Base - Offset, 0.0)));
		};
		return FVector2D(
			FMath::Clamp(Convert(2.0 + Difference, Root * Disc.X), -1.0, 1.0),
			FMath::Clamp(Convert(2.0 - Difference, Root * Disc.Y), -1.0, 1.0));
	}

	FVector2D SquareToDisc(const FVector2D& Square)
	{
		return FVector2D(
			Square.X * FMath::Sqrt(1.0 - Square.Y * Square.Y / 2.0),
			Square.Y * FMath::Sqrt(1.0 - Square.X * Square.X / 2.0));
	}

	// 화면에 보이는 색 그대로 계산함
	FColor MakeScreenColor(float Hue, float Saturation, float Brightness)
	{
		return FLinearColor(Hue, Saturation, Brightness).HSVToLinearRGB().ToFColor(false);
	}

	UTexture2D* CreateWheelTexture(int32 Size)
	{
		UTexture2D* Texture = UTexture2D::CreateTransient(Size, Size, PF_B8G8R8A8);
		Texture->SRGB = true;
		Texture->AddressX = TA_Clamp;
		Texture->AddressY = TA_Clamp;
		return Texture;
	}

	// GetPixel은 가운데가 0이고 가장자리가 1인 위치의 색을 반환
	void PaintTexture(UTexture2D& Texture, TFunctionRef<FColor(const FVector2D&)> GetPixel)
	{
		const int32 Size = Texture.GetSizeX();
		FTexture2DMipMap& Mip = Texture.GetPlatformData()->Mips[0];
		FColor* Pixels = static_cast<FColor*>(Mip.BulkData.Lock(LOCK_READ_WRITE));
		for (int32 Y = 0; Y < Size; ++Y)
		{
			for (int32 X = 0; X < Size; ++X)
			{
				Pixels[Y * Size + X] = GetPixel((FVector2D(X, Y) + 0.5) * 2.0 / Size - 1.0);
			}
		}
		Mip.BulkData.Unlock();
		Texture.UpdateResource();
	}

	// 가장자리의 한 픽셀을 옅게 해서 계단처럼 보이지 않게 함
	uint8 GetEdgeAlpha(double DistanceInside, int32 TextureSize)
	{
		return static_cast<uint8>(FMath::Clamp(DistanceInside * TextureSize / 2.0 + 0.5, 0.0, 1.0) * 255.0);
	}
}

void URootColorWheelWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	RingTexture = CreateWheelTexture(RootRingPixels);
	DiscTexture = CreateWheelTexture(RootDiscPixels);
	PaintRing();

	UVerticalBox* Column = WidgetTree->ConstructWidget<UVerticalBox>();
	WidgetTree->RootWidget = URootUIStyle::CreateWindow(*WidgetTree, *Column);
	Column->AddChildToVerticalBox(CreateHeader())->SetPadding(FMargin(0.0f, 0.0f, 0.0f, 16.0f));

	UCanvasPanel* Wheel = WidgetTree->ConstructWidget<UCanvasPanel>();
	USizeBox* WheelBox = WidgetTree->ConstructWidget<USizeBox>();
	WheelBox->SetWidthOverride(RootWheelSize);
	WheelBox->SetHeightOverride(RootWheelSize);
	WheelBox->AddChild(Wheel);
	Column->AddChildToVerticalBox(WheelBox)->SetHorizontalAlignment(HAlign_Center);

	RingImage = WidgetTree->ConstructWidget<UImage>();
	RingImage->SetBrushFromTexture(RingTexture);
	Wheel->AddChildToCanvas(RingImage)->SetSize(FVector2D(RootWheelSize));

	UImage* DiscImage = WidgetTree->ConstructWidget<UImage>();
	DiscImage->SetBrushFromTexture(DiscTexture);
	UCanvasPanelSlot* DiscSlot = Wheel->AddChildToCanvas(DiscImage);
	DiscSlot->SetAlignment(FVector2D(0.5));
	DiscSlot->SetPosition(FVector2D(RootWheelSize / 2.0f));
	DiscSlot->SetSize(FVector2D(RootWheelSize * RootDiscRadius));

	RingHandle = CreateHandle(*Wheel, RootRingHandleSize);
	DiscHandle = CreateHandle(*Wheel, RootDiscHandleSize);

	UVerticalBoxSlot* CloseSlot = Column->AddChildToVerticalBox(
		URootButton::Create(*WidgetTree, LOCTEXT("Done", "확인"), 18, [this]()
		{
			if (OnClosed)
			{
				OnClosed();
			}
		}));
	CloseSlot->SetHorizontalAlignment(HAlign_Right);
	CloseSlot->SetPadding(FMargin(0.0f, 16.0f, 0.0f, 0.0f));

	ShowColor(InitialColor);
}

UWidget* URootColorWheelWidget::CreateHeader()
{
	UHorizontalBox* Line = WidgetTree->ConstructWidget<UHorizontalBox>();
	UTextBlock* Title = URootUIStyle::CreateText(*WidgetTree, LOCTEXT("Title", "색상"), 24);
	URootUIStyle::ApplyTitle(*Title);
	UHorizontalBoxSlot* TitleSlot = Line->AddChildToHorizontalBox(Title);
	TitleSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
	TitleSlot->SetVerticalAlignment(VAlign_Center);

	OldChip = CreateChip(InitialColor);
	NewChip = CreateChip(InitialColor);
	UHorizontalBoxSlot* OldSlot = Line->AddChildToHorizontalBox(URootButton::CreateWithContent(*WidgetTree, *OldChip, FMargin(4.0f), [this]()
	{
		ShowColor(InitialColor);
		if (OnColorChanged)
		{
			OnColorChanged(InitialColor);
		}
	}));
	OldSlot->SetPadding(FMargin(0.0f, 0.0f, 8.0f, 0.0f));
	OldSlot->SetVerticalAlignment(VAlign_Center);
	Line->AddChildToHorizontalBox(NewChip)->SetVerticalAlignment(VAlign_Center);
	return Line;
}

UImage* URootColorWheelWidget::CreateChip(const FColor& Color) const
{
	UImage* Chip = WidgetTree->ConstructWidget<UImage>();
	URootUIStyle::SetImageSize(*Chip, RootChipSize);
	Chip->SetColorAndOpacity(FLinearColor::FromSRGBColor(Color));
	return Chip;
}

UBorder* URootColorWheelWidget::CreateHandle(UCanvasPanel& Canvas, float Size) const
{
	UBorder* Handle = URootUIStyle::CreatePanel(*WidgetTree, *WidgetTree->ConstructWidget<USpacer>(),
		FLinearColor::White, FLinearColor::White, Size / 2.0f, FMargin(0.0f));
	Handle->SetVisibility(ESlateVisibility::HitTestInvisible);
	UCanvasPanelSlot* HandleSlot = Canvas.AddChildToCanvas(Handle);
	HandleSlot->SetAlignment(FVector2D(0.5));
	HandleSlot->SetSize(FVector2D(Size));
	return Handle;
}

void URootColorWheelWidget::SetInitialColor(const FColor& Color)
{
	InitialColor = Color;
	OldChip->SetColorAndOpacity(FLinearColor::FromSRGBColor(Color));
	ShowColor(Color);
}

FVector2D URootColorWheelWidget::GetWheelPosition(const FPointerEvent& MouseEvent) const
{
	const FGeometry& Geometry = RingImage->GetCachedGeometry();
	const FVector2D HalfSize = FVector2D(Geometry.GetLocalSize()) / 2.0;
	const FVector2D Local(Geometry.AbsoluteToLocal(MouseEvent.GetScreenSpacePosition()));
	return HalfSize.X > 0.0 ? (Local - HalfSize) / HalfSize.X : FVector2D::ZeroVector;
}

FReply URootColorWheelWidget::NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	if (InMouseEvent.GetEffectingButton() == EKeys::LeftMouseButton)
	{
		const FVector2D Position = GetWheelPosition(InMouseEvent);
		const double Distance = Position.Size();
		DraggedPart = Distance <= RootDiscRadius ? EPart::Disc
			: Distance >= RootRingInner && Distance <= 1.0 ? EPart::Ring
			: EPart::None;
		if (DraggedPart != EPart::None)
		{
			Pick(Position);
			return FReply::Handled().CaptureMouse(TakeWidget());
		}
	}

	// 창 뒤에 있는 캐릭터가 돌아가지 않게 막음
	return FReply::Handled();
}

FReply URootColorWheelWidget::NativeOnMouseButtonUp(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	if (DraggedPart == EPart::None || InMouseEvent.GetEffectingButton() != EKeys::LeftMouseButton)
	{
		return FReply::Handled();
	}

	DraggedPart = EPart::None;
	if (OnColorPicked)
	{
		OnColorPicked();
	}
	return FReply::Handled().ReleaseMouseCapture();
}

FReply URootColorWheelWidget::NativeOnMouseMove(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	if (DraggedPart != EPart::None)
	{
		Pick(GetWheelPosition(InMouseEvent));
	}
	return FReply::Handled();
}

void URootColorWheelWidget::NativeOnMouseCaptureLost(const FCaptureLostEvent& CaptureLostEvent)
{
	Super::NativeOnMouseCaptureLost(CaptureLostEvent);

	DraggedPart = EPart::None;
}

void URootColorWheelWidget::Pick(const FVector2D& Position)
{
	if (DraggedPart == EPart::Ring)
	{
		Hue = PositionToHue(Position);
		PaintDisc();
	}
	else
	{
		// 원 밖으로 끌면 가장 가까운 가장자리의 색을 고름
		const FVector2D Disc = Position / RootDiscRadius;
		const FVector2D Square = DiscToSquare(Disc / FMath::Max(Disc.Size(), 1.0));
		Saturation = static_cast<float>((Square.X + 1.0) / 2.0);
		Brightness = static_cast<float>((1.0 - Square.Y) / 2.0);
	}

	UpdateHandles();
	if (OnColorChanged)
	{
		OnColorChanged(GetColor());
	}
}

FColor URootColorWheelWidget::GetColor() const
{
	return MakeScreenColor(Hue, Saturation, Brightness);
}

void URootColorWheelWidget::ShowColor(const FColor& Color)
{
	const FLinearColor Hsv = Color.ReinterpretAsLinear().LinearRGBToHSV();
	Hue = Hsv.R;
	Saturation = Hsv.G;
	Brightness = Hsv.B;
	PaintDisc();
	UpdateHandles();
}

void URootColorWheelWidget::PaintRing()
{
	PaintTexture(*RingTexture, [](const FVector2D& Position)
	{
		const double Distance = Position.Size();
		FColor Color = MakeScreenColor(PositionToHue(Position), 1.0f, 1.0f);
		Color.A = GetEdgeAlpha(FMath::Min(1.0 - Distance, Distance - RootRingInner), RootRingPixels);
		return Color;
	});
}

void URootColorWheelWidget::PaintDisc()
{
	PaintTexture(*DiscTexture, [this](const FVector2D& Position)
	{
		const double Distance = Position.Size();
		const FVector2D Square = DiscToSquare(Position / FMath::Max(Distance, 1.0));
		FColor Color = MakeScreenColor(Hue, static_cast<float>((Square.X + 1.0) / 2.0), static_cast<float>((1.0 - Square.Y) / 2.0));
		Color.A = GetEdgeAlpha(1.0 - Distance, RootDiscPixels);
		return Color;
	});
}

void URootColorWheelWidget::UpdateHandles()
{
	constexpr float HalfWheel = RootWheelSize / 2.0f;
	const double Angle = FMath::DegreesToRadians(HueToAngle(Hue));
	const FVector2D RingPosition = FVector2D(FMath::Cos(Angle), -FMath::Sin(Angle)) * (1.0 + RootRingInner) / 2.0;
	const FVector2D DiscPosition = SquareToDisc(FVector2D(Saturation * 2.0 - 1.0, 1.0 - Brightness * 2.0)) * RootDiscRadius;
	CastChecked<UCanvasPanelSlot>(RingHandle->Slot)->SetPosition((RingPosition + 1.0) * HalfWheel);
	CastChecked<UCanvasPanelSlot>(DiscHandle->Slot)->SetPosition((DiscPosition + 1.0) * HalfWheel);

	const FLinearColor Color = FLinearColor::FromSRGBColor(GetColor());
	const FLinearColor PureColor = FLinearColor::FromSRGBColor(MakeScreenColor(Hue, 1.0f, 1.0f));
	URootUIStyle::SetPanelColors(*RingHandle, PureColor, FLinearColor::White, RootRingHandleSize / 2.0f);
	URootUIStyle::SetPanelColors(*DiscHandle, Color, FLinearColor::White, RootDiscHandleSize / 2.0f);
	NewChip->SetColorAndOpacity(Color);
}

#undef LOCTEXT_NAMESPACE
