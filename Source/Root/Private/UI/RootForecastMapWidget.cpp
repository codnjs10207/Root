#include "UI/RootForecastMapWidget.h"

#include "Brushes/SlateRoundedBoxBrush.h"
#include "Engine/Texture2D.h"
#include "Fonts/SlateFontInfo.h"
#include "Rendering/DrawElements.h"
#include "Styling/CoreStyle.h"
#include "UI/RootUIStyle.h"
#include "UObject/ConstructorHelpers.h"
#include "Weather/RootWeatherData.h"

#define LOCTEXT_NAMESPACE "RootForecastMapWidget"

namespace
{
	const FLinearColor RootMapFill = FLinearColor::FromSRGBColor(FColor(9, 36, 24));
	const FLinearColor RootMapGrid = FLinearColor::FromSRGBColor(FColor(16, 56, 38));
	const FLinearColor RootMapContour = FLinearColor::FromSRGBColor(FColor(26, 88, 58));
	const FLinearColor RootMapDim = FLinearColor::FromSRGBColor(FColor(74, 170, 112));
	const FLinearColor RootMapLine = FLinearColor::FromSRGBColor(FColor(120, 255, 170));
	const FLinearColor RootMapGold = FLinearColor::FromSRGBColor(FColor(255, 214, 110));

	constexpr float RootMapGridSize = 50.0f;
	constexpr int32 RootContourHills = 5;
	constexpr int32 RootContourRings = 5;
	constexpr int32 RootContourPoints = 48;

	// 길을 다 그리는 데 걸리는 시간(초)
	constexpr float RootRouteDrawTime = 2.6f;
	constexpr int32 RootRouteDashes = 18;

	// 거신의 보폭(km). 걸음 수를 계산할 때 사용
	constexpr float RootStrideLength = 1.9f;

	// 그림에서 하루의 길이 차지하는 비율. 방향이 어느 쪽이든 그림 안에 들어오게 함
	const FVector2f RootRouteSpan(0.62f, 0.52f);

	// 그림 하나를 그리는 동안의 자리와 층을 묶음
	struct FRootMapPainter
	{
		const FGeometry& Geometry;
		FSlateWindowElementList& Elements;
		int32 Layer;

		// 창이 사라질 때 직접 그린 그림도 함께 옅어지게 함
		float Opacity;

		FLinearColor Fade(const FLinearColor& Color) const
		{
			return Color.CopyWithNewOpacity(Color.A * Opacity);
		}

		void Line(const TArray<FVector2f>& Points, const FLinearColor& Color, float Thickness) const
		{
			FSlateDrawElement::MakeLines(Elements, Layer, Geometry.ToPaintGeometry(), Points, ESlateDrawEffect::None, Fade(Color), true, Thickness);
		}

		void Box(const FVector2f& TopLeft, const FVector2f& Size, const FSlateBrush& Brush, const FLinearColor& Tint) const
		{
			FSlateDrawElement::MakeBox(Elements, Layer,
				Geometry.ToPaintGeometry(Size, FSlateLayoutTransform(TopLeft)), &Brush, ESlateDrawEffect::None, Fade(Tint));
		}

		void Dot(const FVector2f& Center, float Radius, const FLinearColor& Color) const
		{
			static const FSlateRoundedBoxBrush DotBrush(FLinearColor::White, 1000.0f);
			Box(Center - FVector2f(Radius), FVector2f(Radius * 2.0f), DotBrush, Color);
		}

		void Circle(const FVector2f& Center, const FVector2f& Radius, const FLinearColor& Color, float Thickness) const
		{
			TArray<FVector2f> Points;
			for (int32 Index = 0; Index <= RootContourPoints; ++Index)
			{
				const float Angle = UE_TWO_PI * Index / RootContourPoints;
				Points.Add(Center + FVector2f(FMath::Cos(Angle), FMath::Sin(Angle)) * Radius);
			}
			Line(Points, Color, Thickness);
		}

		void Text(const FVector2f& Position, const FText& Content, int32 FontSize, const FLinearColor& Color) const
		{
			FSlateDrawElement::MakeText(Elements, Layer, Geometry.ToPaintGeometry(FVector2f(400.0f, 40.0f), FSlateLayoutTransform(Position)),
				Content, URootUIStyle::GetFont(FontSize), ESlateDrawEffect::None, Fade(Color));
		}
	};

	void PaintContours(const FRootMapPainter& Painter, const FVector2f& Size, int32 Seed)
	{
		FRandomStream Random(Seed);
		for (int32 Hill = 0; Hill < RootContourHills; ++Hill)
		{
			const FVector2f Center(
				Size.X * (Hill + Random.FRandRange(0.2f, 0.8f)) / RootContourHills, Size.Y * Random.FRandRange(0.15f, 0.85f));
			const float Radius = Random.FRandRange(90.0f, 170.0f);
			const float Phase = Random.FRandRange(0.0f, UE_TWO_PI);
			for (int32 Ring = 1; Ring <= RootContourRings; ++Ring)
			{
				TArray<FVector2f> Points;
				for (int32 Index = 0; Index <= RootContourPoints; ++Index)
				{
					const float Angle = UE_TWO_PI * Index / RootContourPoints;
					const float Wave = 1.0f + 0.09f * FMath::Sin(Angle * 3.0f + Phase) + 0.05f * FMath::Sin(Angle * 5.0f - Phase);
					Points.Add(Center + FVector2f(FMath::Cos(Angle) * 1.35f, FMath::Sin(Angle) * 0.8f) * Radius * Wave * Ring / RootContourRings);
				}
				Painter.Line(Points, RootMapContour, 1.5f);
			}
		}
	}

	// 한곳에 머무는 날. 걸어갈 길 대신 거신 둘레로 퍼지는 원을 그림
	void PaintSettled(FRootMapPainter& Painter, const FVector2f& Size, const URootWeatherData* Region, UTexture2D* TitanTexture, float Time)
	{
		const FVector2f Center = Size * 0.5f;
		for (int32 Index = 0; Index < 3; ++Index)
		{
			const float Pulse = FMath::Frac(Time * 0.25f + Index / 3.0f);
			Painter.Circle(Center + FVector2f(0.0f, 50.0f), FVector2f(200.0f, 90.0f) * Pulse, RootMapGold.CopyWithNewOpacity(1.0f - Pulse), 2.0f);
		}
		++Painter.Layer;
		if (TitanTexture)
		{
			FSlateBrush TitanBrush;
			TitanBrush.SetResourceObject(TitanTexture);
			TitanBrush.ImageSize = FVector2D(110.0, 130.0);
			Painter.Box(Center - FVector2f(55.0f, 80.0f), FVector2f(110.0f, 130.0f), TitanBrush, FLinearColor::White);
		}
		const FText RegionName = Region ? Region->RegionName : LOCTEXT("ClearRegion", "맑은 고원");
		Painter.Text(FVector2f(24.0f, 20.0f), FText::Format(LOCTEXT("Settled", "{0}에 정착 중, 이동하지 않음"), RegionName), 17, RootMapGold);
	}

	// 북쪽이 위인 그림에서의 방향
	FVector2f GetMapDirection(float Heading)
	{
		const float Angle = FMath::DegreesToRadians(Heading);
		return FVector2f(FMath::Sin(Angle), -FMath::Cos(Angle));
	}
}

URootForecastMapWidget::URootForecastMapWidget(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	static ConstructorHelpers::FObjectFinder<UTexture2D> TitanFinder(TEXT("/Game/Root/Art/Icons/T_Icon_Titan"));
	TitanTexture = TitanFinder.Object;
}

void URootForecastMapWidget::SetForecast(const FRootForecast& Today, const FRootForecast& Tomorrow, int32 Seed)
{
	Forecast = Tomorrow;
	PreviousHeading = Today.Heading;
	ContourSeed = Seed;
	ElapsedTime = 0.0f;
	SetClipping(EWidgetClipping::ClipToBounds);
}

void URootForecastMapWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	ElapsedTime += InDeltaTime;
}

int32 URootForecastMapWidget::NativePaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry, const FSlateRect& MyCullingRect,
	FSlateWindowElementList& OutDrawElements, int32 LayerId, const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const
{
	const FVector2f Size(AllottedGeometry.GetLocalSize());
	const float Progress = FMath::Clamp(ElapsedTime / RootRouteDrawTime, 0.0f, 1.0f);
	const FSlateBrush& WhiteBrush = *FCoreStyle::Get().GetBrush("WhiteBrush");

	FRootMapPainter Painter{ AllottedGeometry, OutDrawElements, LayerId, InWidgetStyle.GetColorAndOpacityTint().A };
	Painter.Box(FVector2f::ZeroVector, Size, WhiteBrush, RootMapFill);
	++Painter.Layer;
	for (float X = RootMapGridSize; X < Size.X; X += RootMapGridSize)
	{
		Painter.Line({ FVector2f(X, 0.0f), FVector2f(X, Size.Y) }, RootMapGrid, 1.0f);
	}
	for (float Y = RootMapGridSize; Y < Size.Y; Y += RootMapGridSize)
	{
		Painter.Line({ FVector2f(0.0f, Y), FVector2f(Size.X, Y) }, RootMapGrid, 1.0f);
	}
	PaintContours(Painter, Size, ContourSeed);
	++Painter.Layer;

	if (Forecast.Distance <= 0.0f)
	{
		PaintSettled(Painter, Size, SettledRegion, TitanTexture, ElapsedTime);
		return Super::NativePaint(Args, AllottedGeometry, MyCullingRect, OutDrawElements, Painter.Layer + 1, InWidgetStyle, bParentEnabled);
	}

	// 길의 가운데를 그림의 가운데에 맞추고, 가로나 세로가 넘치지 않는 길이로 그림
	const FVector2f Direction = GetMapDirection(Forecast.Heading);
	const FVector2f Side(-Direction.Y, Direction.X);
	const float Length = FMath::Min(
		Size.X * RootRouteSpan.X / FMath::Max(FMath::Abs(Direction.X), 0.01f),
		Size.Y * RootRouteSpan.Y / FMath::Max(FMath::Abs(Direction.Y), 0.01f));
	const FVector2f Start = Size * 0.5f - Direction * Length * 0.5f;
	const FVector2f End = Start + Direction * Length;
	const auto GetRoutePoint = [&](float Alpha)
	{
		return Start + Direction * Length * Alpha + Side * FMath::Sin(Alpha * UE_TWO_PI) * Length * 0.06f;
	};

	// 도착하는 곳의 날씨. 맑으면 노란색
	const FLinearColor RegionColor = Forecast.Weather ? Forecast.Weather->SunColor * FLinearColor(0.3f, 0.75f, 1.0f) : RootMapGold;
	const FVector2f RegionRadius(130.0f, 88.0f);
	static const FSlateRoundedBoxBrush RegionBrush(FLinearColor::White, 88.0f);
	Painter.Box(End - RegionRadius, RegionRadius * 2.0f, RegionBrush, RegionColor.CopyWithNewOpacity(0.14f * Progress));

	// 어제부터 걸어온 자국
	const FVector2f Trail = GetMapDirection(PreviousHeading);
	for (int32 Index = 1; Index <= 10; ++Index)
	{
		Painter.Dot(Start - Trail * Index * 13.0f, 2.5f, RootMapDim);
	}

	const float DrawnDashes = Progress * RootRouteDashes;
	for (int32 Index = 0; Index < FMath::CeilToInt32(DrawnDashes); ++Index)
	{
		const float From = static_cast<float>(Index) / RootRouteDashes;
		const float To = (Index + 0.62f * FMath::Min(DrawnDashes - Index, 1.0f)) / RootRouteDashes;
		Painter.Line({ GetRoutePoint(From), GetRoutePoint(To) }, RootMapLine, 4.0f);
		Painter.Dot(GetRoutePoint(From) + Side * (Index % 2 == 0 ? 13.0f : -13.0f), 4.5f, RootMapDim);
	}
	++Painter.Layer;

	// 거리를 재는 자
	const FVector2f Below = Side.Y >= 0.0f ? Side : -Side;
	const FVector2f RulerStart = Start + Below * 62.0f;
	const FVector2f RulerEnd = RulerStart + Direction * Length * Progress;
	Painter.Line({ RulerStart, RulerEnd }, RootMapGold, 2.0f);
	for (int32 Index = 0; Index <= 10 && Index <= Progress * 10.0f; ++Index)
	{
		const FVector2f Mark = RulerStart + Direction * Length * Index / 10.0f;
		const float HalfMark = Index % 5 == 0 ? 10.0f : 5.0f;
		Painter.Line({ Mark - Side * HalfMark, Mark + Side * HalfMark }, RootMapGold, 2.0f);
	}

	Painter.Dot(Start, 9.0f, RootMapLine);
	Painter.Dot(GetRoutePoint(Progress), 8.0f, RootMapGold);
	if (Progress >= 1.0f)
	{
		// 도착 지점에서 퍼지는 신호
		const float Pulse = FMath::Frac(ElapsedTime * 0.6f);
		Painter.Circle(End, FVector2f(14.0f + 30.0f * Pulse), RootMapGold.CopyWithNewOpacity(1.0f - Pulse), 2.0f);
	}

	if (TitanTexture)
	{
		FSlateBrush TitanBrush;
		TitanBrush.SetResourceObject(TitanTexture);
		TitanBrush.ImageSize = FVector2D(110.0, 130.0);

		// 걸을 때처럼 좌우로 조금씩 흔들림
		const float Sway = FMath::Sin(ElapsedTime * 4.0f) * 3.0f;
		Painter.Box(Start + FVector2f(-55.0f + Sway, -138.0f), FVector2f(110.0f, 130.0f), TitanBrush, FLinearColor::White);
	}

	FNumberFormattingOptions OneDecimal;
	OneDecimal.SetMinimumFractionalDigits(1);
	OneDecimal.SetMaximumFractionalDigits(1);
	Painter.Text(Start + FVector2f(14.0f, 6.0f), LOCTEXT("Start", "지금"), 12, RootMapLine);
	Painter.Text(RulerStart + Direction * Length * 0.5f + Below * 16.0f,
		FText::Format(LOCTEXT("Distance", "예상 거리 {0}km"), FText::AsNumber(Forecast.Distance * Progress, &OneDecimal)), 17, RootMapGold);

	// 왼쪽 위의 계산 창
	const FVector2f PanelPosition(16.0f, 14.0f);
	Painter.Box(PanelPosition, FVector2f(230.0f, 86.0f), WhiteBrush, FLinearColor(0.002f, 0.01f, 0.006f, 0.92f));
	++Painter.Layer;
	const int32 StepCount = FMath::RoundToInt32(Forecast.Distance / RootStrideLength);
	Painter.Text(PanelPosition + FVector2f(12.0f, 8.0f), FText::Format(LOCTEXT("Stride", "보폭 {0}km x {1}걸음"),
		FText::AsNumber(RootStrideLength, &OneDecimal), FText::AsNumber(FMath::RoundToInt32(StepCount * Progress))), 12, RootMapLine);
	Painter.Text(PanelPosition + FVector2f(12.0f, 32.0f), FText::Format(LOCTEXT("Heading", "방향 {0}도"),
		FText::AsNumber(FMath::RoundToInt32(Forecast.Heading))), 12, RootMapLine);
	Painter.Text(PanelPosition + FVector2f(12.0f, 56.0f),
		Progress >= 1.0f ? LOCTEXT("Done", "계산 완료") : LOCTEXT("Working", "계산하는 중..."), 12, RootMapGold);

	return Super::NativePaint(Args, AllottedGeometry, MyCullingRect, OutDrawElements, Painter.Layer + 1, InWidgetStyle, bParentEnabled);
}

#undef LOCTEXT_NAMESPACE
