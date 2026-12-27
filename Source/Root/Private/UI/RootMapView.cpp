#include "UI/RootMapView.h"

#include "Brushes/SlateRoundedBoxBrush.h"
#include "Building/RootBuildableData.h"
#include "Building/RootBuilding.h"
#include "Building/RootCabin.h"
#include "Building/RootGreenhouse.h"
#include "Building/RootStorageBox.h"
#include "Building/RootTreasureChest.h"
#include "Core/RootGameState.h"
#include "Crafting/RootWorkbench.h"
#include "Dungeon/RootMineral.h"
#include "Dungeon/RootPortal.h"
#include "Dungeon/RootPowerLine.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Farming/RootCropData.h"
#include "Farming/RootFarmGrid.h"
#include "Farming/RootFarmTile.h"
#include "Fonts/FontMeasure.h"
#include "Framework/Application/SlateApplication.h"
#include "GameFramework/Pawn.h"
#include "Inventory/RootItemData.h"
#include "Inventory/RootItemPickup.h"
#include "Inventory/RootSupplyCrate.h"
#include "Map/RootMapArea.h"
#include "Map/RootMapMarkerComponent.h"
#include "Pet/RootPet.h"
#include "Quest/RootGuideComponent.h"
#include "Quest/RootQuestComponent.h"
#include "Rendering/DrawElements.h"
#include "Rendering/SlateRenderer.h"
#include "Shop/RootMerchant.h"
#include "UI/RootUIStyle.h"
#include "UObject/ConstructorHelpers.h"

#define LOCTEXT_NAMESPACE "RootMapView"

namespace
{
	constexpr double RootMaxZoom = 6.0;
	constexpr double RootZoomStep = 1.25;

	constexpr float RootPinSize = 44.0f;
	constexpr float RootDotSize = 13.0f;
	constexpr float RootPlayerSize = 40.0f;
	constexpr float RootCompassSize = 124.0f;
	constexpr int32 RootPinFontSize = 13;
	constexpr int32 RootMapGridFontSize = 12;
	const FVector2D RootTipOffset(22.0, 22.0);

	// 격자 한 칸의 거리(cm). 화면에서 칸이 너무 촘촘하거나 넓지 않은 것을 고름
	constexpr double RootGridSteps[] = { 100.0, 200.0, 500.0, 1000.0, 2000.0, 5000.0 };
	constexpr double RootMinGridPixels = 78.0;

	const FLinearColor RootChartFill = FLinearColor::FromSRGBColor(FColor(14, 34, 40));
	const FLinearColor RootChartGrid = FLinearColor::FromSRGBColor(FColor(214, 172, 100, 46));
	const FLinearColor RootChartGold = FLinearColor::FromSRGBColor(FColor(214, 172, 100));
	const FLinearColor RootTipFill = FLinearColor::FromSRGBColor(FColor(24, 17, 12, 240));
	const FLinearColor RootLabelFill = FLinearColor::FromSRGBColor(FColor(24, 17, 12, 205));

	FVector2D MeasureText(const FText& Text, const FSlateFontInfo& Font)
	{
		return FVector2D(FSlateApplication::Get().GetRenderer()->GetFontMeasureService()->Measure(Text, Font));
	}

	// 판 하나를 그리는 동안의 자리와 층을 묶음
	struct FRootViewPainter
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

		void Box(const FVector2D& TopLeft, const FVector2D& Size, const FSlateBrush& Brush,
			const FLinearColor& Tint = FLinearColor::White) const
		{
			FSlateBrush FadedBrush = Brush;
			FadedBrush.OutlineSettings.Color = Fade(Brush.OutlineSettings.Color.GetSpecifiedColor());
			FSlateDrawElement::MakeBox(Elements, Layer, Geometry.ToPaintGeometry(Size, FSlateLayoutTransform(TopLeft)),
				&FadedBrush, ESlateDrawEffect::None, Fade(Brush.GetTint(FWidgetStyle()) * Tint));
		}

		void Picture(const FVector2D& Middle, double Size, UTexture2D* Texture, double Angle = 0.0) const
		{
			if (Texture)
			{
				FSlateBrush Brush;
				Brush.SetResourceObject(Texture);
				FSlateDrawElement::MakeRotatedBox(Elements, Layer,
					Geometry.ToPaintGeometry(FVector2D(Size), FSlateLayoutTransform(Middle - FVector2D(Size * 0.5))),
					&Brush, ESlateDrawEffect::None, static_cast<float>(FMath::DegreesToRadians(Angle)),
					TOptional<FVector2f>(), FSlateDrawElement::RelativeToElement, Fade(FLinearColor::White));
			}
		}

		void Line(const FVector2D& Start, const FVector2D& End, const FLinearColor& Color, float Thickness) const
		{
			const TArray<FVector2f> Points = { FVector2f(Start), FVector2f(End) };
			FSlateDrawElement::MakeLines(Elements, Layer, Geometry.ToPaintGeometry(), Points,
				ESlateDrawEffect::None, Fade(Color), true, Thickness);
		}

		void Text(const FVector2D& TopLeft, const FText& Content, const FSlateFontInfo& Font, const FLinearColor& Color) const
		{
			FSlateDrawElement::MakeText(Elements, Layer,
				Geometry.ToPaintGeometry(MeasureText(Content, Font), FSlateLayoutTransform(TopLeft)),
				Content, Font, ESlateDrawEffect::None, Fade(Color));
		}
	};

	void PaintGrid(FRootViewPainter& Painter, const FVector2D& PictureTopLeft, const FVector2D& PictureSize, const FVector2D& ViewSize,
		double PixelsPerUnit)
	{
		double Step = RootGridSteps[UE_ARRAY_COUNT(RootGridSteps) - 1];
		for (const double Candidate : RootGridSteps)
		{
			if (Candidate * PixelsPerUnit >= RootMinGridPixels)
			{
				Step = Candidate;
				break;
			}
		}

		const FSlateFontInfo Font = URootUIStyle::GetFont(RootMapGridFontSize);
		const double CellSize = Step * PixelsPerUnit;
		const int32 Columns = FMath::CeilToInt32(PictureSize.X / CellSize);
		for (int32 Index = 0; Index <= Columns; ++Index)
		{
			const double X = PictureTopLeft.X + Index * CellSize;
			if (X >= 0.0 && X <= ViewSize.X)
			{
				Painter.Line(FVector2D(X, 0.0), FVector2D(X, ViewSize.Y), RootChartGrid, 1.0f);
			}
			const double Middle = X + CellSize * 0.5;
			if (Index < Columns && Index < 26 && Middle > 30.0 && Middle < ViewSize.X - 10.0)
			{
				Painter.Text(FVector2D(Middle - 4.0, 8.0), FText::FromString(FString::Chr(static_cast<TCHAR>('A' + Index))), Font, RootChartGold);
			}
		}

		const int32 Rows = FMath::CeilToInt32(PictureSize.Y / CellSize);
		for (int32 Index = 0; Index <= Rows; ++Index)
		{
			const double Y = PictureTopLeft.Y + Index * CellSize;
			if (Y >= 0.0 && Y <= ViewSize.Y)
			{
				Painter.Line(FVector2D(0.0, Y), FVector2D(ViewSize.X, Y), RootChartGrid, 1.0f);
			}
			const double Middle = Y + CellSize * 0.5;
			if (Index < Rows && Middle > 30.0 && Middle < ViewSize.Y - 10.0)
			{
				Painter.Text(FVector2D(12.0, Middle - 9.0), FText::AsNumber(Index + 1), Font, RootChartGold);
			}
		}

		// 오른쪽 아래의 축척
		const FVector2D BarEnd = ViewSize - FVector2D(36.0, 34.0);
		const FVector2D BarStart = BarEnd - FVector2D(CellSize, 0.0);
		Painter.Line(BarStart, BarEnd, RootChartGold, 5.0f);
		const FText Length = FText::Format(LOCTEXT("Meters", "{0}m"), FText::AsNumber(FMath::RoundToInt32(Step / 100.0)));
		Painter.Text(FVector2D(BarEnd.X - MeasureText(Length, Font).X, BarEnd.Y - 26.0), Length, Font, RootChartGold);
	}

	void PaintTip(FRootViewPainter& Painter, const FRootMapPin& Pin, const FVector2D& Cursor, const FVector2D& ViewSize)
	{
		const FSlateFontInfo TitleFont = URootUIStyle::GetFont(17);
		const FSlateFontInfo BodyFont = URootUIStyle::GetFont(14);
		constexpr double LineHeight = 25.0;
		constexpr double TitleHeight = 32.0;
		const FVector2D TipPadding(18.0, 14.0);

		double Width = MeasureText(Pin.Name, TitleFont).X;
		for (const FText& Detail : Pin.Details)
		{
			Width = FMath::Max(Width, MeasureText(Detail, BodyFont).X);
		}
		const FVector2D Size(Width + TipPadding.X * 2.0, TitleHeight + LineHeight * Pin.Details.Num() + TipPadding.Y * 2.0);

		// 판 밖으로 나가지 않게 커서의 반대쪽에 놓음
		FVector2D TopLeft = Cursor + RootTipOffset;
		if (TopLeft.X + Size.X > ViewSize.X)
		{
			TopLeft.X = Cursor.X - RootTipOffset.X - Size.X;
		}
		if (TopLeft.Y + Size.Y > ViewSize.Y)
		{
			TopLeft.Y = Cursor.Y - RootTipOffset.Y - Size.Y;
		}

		static const FSlateRoundedBoxBrush Brush(RootTipFill, 2.0f, RootChartGold, 2.0f);
		Painter.Box(TopLeft, Size, Brush);
		++Painter.Layer;
		Painter.Text(TopLeft + TipPadding, Pin.Name, TitleFont, URootUIStyle::GetTitleColor());
		for (int32 Index = 0; Index < Pin.Details.Num(); ++Index)
		{
			Painter.Text(TopLeft + TipPadding + FVector2D(0.0, TitleHeight + LineHeight * Index), Pin.Details[Index], BodyFont,
				URootUIStyle::GetTextColor());
		}
	}

	// 밭의 칸 수를 세어 설명을 만듦
	void DescribeTiles(const TArray<FRootFarmTileState>& Tiles, TArray<FText>& OutDetails)
	{
		int32 Planted = 0;
		int32 Mature = 0;
		int32 Dry = 0;
		for (const FRootFarmTileState& Tile : Tiles)
		{
			if (Tile.Crop)
			{
				++Planted;
				const bool bMature = Tile.GrownDays >= Tile.Crop->GrowthDays;
				Mature += bMature ? 1 : 0;
				Dry += !bMature && !Tile.bWatered ? 1 : 0;
			}
		}

		OutDetails.Add(FText::Format(LOCTEXT("Planted", "밭 {0}칸 중 {1}칸에 작물"), Tiles.Num(), Planted));
		if (Mature > 0)
		{
			OutDetails.Add(FText::Format(LOCTEXT("Mature", "다 자란 작물 {0}개"), Mature));
		}
		if (Dry > 0)
		{
			OutDetails.Add(FText::Format(LOCTEXT("Dry", "윤활유가 필요한 작물 {0}개"), Dry));
		}
	}

	// 퀘스트의 할 일을 하러 가야 하는 곳. 정해진 곳이 없으면 nullptr
	UClass* GetQuestPlace(ERootQuestGoal Goal)
	{
		switch (Goal)
		{
		case ERootQuestGoal::OpenCrate:
			return ARootSupplyCrate::StaticClass();
		case ERootQuestGoal::Plant:
		case ERootQuestGoal::Water:
		case ERootQuestGoal::Harvest:
			return ARootFarmGrid::StaticClass();
		case ERootQuestGoal::Sleep:
			return ARootCabin::StaticClass();
		case ERootQuestGoal::UsePortal:
		case ERootQuestGoal::Mine:
		case ERootQuestGoal::DefeatEnemy:
		case ERootQuestGoal::RestorePower:
			return ARootPortal::StaticClass();
		case ERootQuestGoal::EvolvePet:
			return ARootPet::StaticClass();
		case ERootQuestGoal::Craft:
		case ERootQuestGoal::Upgrade:
			return ARootWorkbench::StaticClass();
		case ERootQuestGoal::Sell:
			return ARootMerchant::StaticClass();
		default:
			return nullptr;
		}
	}
}

URootMapView::URootMapView(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	static ConstructorHelpers::FObjectFinder<UTexture2D> ArrowFinder(TEXT("/Game/Root/Art/UI/T_UI_MinimapArrow"));
	static ConstructorHelpers::FObjectFinder<UTexture2D> CompassFinder(TEXT("/Game/Root/Art/UI/T_UI_Compass"));
	static ConstructorHelpers::FObjectFinder<UTexture2D> CabinFinder(TEXT("/Game/Root/Art/Icons/T_Icon_CabinUpgrade"));
	static ConstructorHelpers::FObjectFinder<UTexture2D> QuestFinder(TEXT("/Game/Root/Art/Icons/T_Icon_QuestNew"));
	ArrowTexture = ArrowFinder.Object;
	CompassTexture = CompassFinder.Object;
	CabinIcon = CabinFinder.Object;
	QuestIcon = QuestFinder.Object;

	for (int32 Index = 0; Index < PinTypeCount; ++Index)
	{
		// 꾸민 물건은 수가 많아 처음에는 꺼 둠
		TypeShown[Index] = Index != static_cast<int32>(ERootMapPinType::Decoration);
	}
}

FText URootMapView::GetTypeName(ERootMapPinType Type)
{
	switch (Type)
	{
	case ERootMapPinType::Facility:
		return LOCTEXT("Facility", "건물과 시설");
	case ERootMapPinType::Crop:
		return LOCTEXT("Crop", "밭과 작물");
	case ERootMapPinType::Mineral:
		return LOCTEXT("Mineral", "캘 수 있는 광석");
	case ERootMapPinType::Item:
		return LOCTEXT("Item", "상자와 떨어진 물건");
	case ERootMapPinType::Pet:
		return LOCTEXT("Pet", "펫");
	case ERootMapPinType::Quest:
		return LOCTEXT("Quest", "퀘스트 위치");
	default:
		return LOCTEXT("Decoration", "꾸민 물건");
	}
}

FLinearColor URootMapView::GetTypeColor(ERootMapPinType Type)
{
	static const FColor Colors[] =
	{
		FColor(98, 178, 250), FColor(126, 212, 84), FColor(196, 162, 250), FColor(240, 164, 72),
		FColor(250, 120, 62), FColor(255, 214, 70), FColor(226, 104, 130)
	};
	static_assert(UE_ARRAY_COUNT(Colors) == PinTypeCount);
	return FLinearColor::FromSRGBColor(Colors[static_cast<int32>(Type)]);
}

void URootMapView::ShowArea(ARootMapArea* NewArea)
{
	Area = NewArea;
	Zoom = 1.0;
	Center = FVector2D(0.5, 0.5);
	bDragging = false;
	Refresh();
}

int32 URootMapView::CountPins(ERootMapPinType Type) const
{
	int32 Count = 0;
	for (const FRootMapPin& Pin : Pins)
	{
		Count += Pin.Type == Type ? 1 : 0;
	}
	return Count;
}

void URootMapView::Refresh()
{
	Pins.Reset();
	if (!Area)
	{
		return;
	}

	for (const AActor* Actor : TActorRange<AActor>(GetWorld()))
	{
		if (!Actor->IsHidden() && Area->ContainsLocation(Actor->GetActorLocation()))
		{
			AddActorPin(*Actor);
		}
	}
	AddFieldPins();
	AddQuestPin();
}

FRootMapPin& URootMapView::AddPin(ERootMapPinType Type, const FVector& Location, const FText& Name, UTexture2D* Icon, bool bMajor)
{
	FRootMapPin& Pin = Pins.AddDefaulted_GetRef();
	Pin.Type = Type;
	Pin.Position = Area->GetMapPosition(Location);
	Pin.Name = Name;
	Pin.Icon = Icon;
	Pin.bMajor = bMajor;
	return Pin;
}

void URootMapView::AddActorPin(const AActor& Actor)
{
	const FVector Location = Actor.GetActorLocation();
	if (const ARootBuilding* Building = Cast<ARootBuilding>(&Actor))
	{
		const URootBuildableData* Data = Building->GetData();
		if (!Data)
		{
			return;
		}
		if (Data->IsFurniture())
		{
			AddPin(ERootMapPinType::Decoration, Location, Data->DisplayName, Data->GetIcon(), false);
			return;
		}

		const bool bContainer = Building->IsA<ARootStorageBox>() || Building->IsA<ARootTreasureChest>();
		const ARootGreenhouse* Greenhouse = Cast<ARootGreenhouse>(Building);
		FRootMapPin& Pin = AddPin(bContainer ? ERootMapPinType::Item : ERootMapPinType::Facility, Location, Data->DisplayName,
			Data->GetIcon(), Greenhouse != nullptr);
		if (Greenhouse)
		{
			Pin.Name = FText::Format(LOCTEXT("GreenhouseStage", "{0} {1}단계"), Data->DisplayName, Greenhouse->GetSavedStage() + 1);
			DescribeTiles(Greenhouse->GetTileStates(), Pin.Details);
			Pin.Details.Add(LOCTEXT("GreenhouseShelter", "날씨 피해를 막아 주는 곳"));
		}
		else if (bContainer)
		{
			Pin.Details.Add(FText::Format(LOCTEXT("Stored", "담긴 물건 {0}종류"), Building->GetStoredItems().Num()));
		}
		else if (Building->GetPowerDemand() > 0.0f)
		{
			Pin.Details.Add(FText::Format(LOCTEXT("Demand", "쓰는 전력 {0}"), FText::AsNumber(Building->GetPowerDemand())));
		}
		else if (Building->GetPowerSupply() > 0.0f)
		{
			Pin.Details.Add(FText::Format(LOCTEXT("Supply", "만드는 전력 {0}"), FText::AsNumber(Building->GetPowerSupply())));
		}
	}
	else if (const ARootMineral* Mineral = Cast<ARootMineral>(&Actor))
	{
		if (const URootItemData* Drop = Mineral->GetMainDrop(); Drop && !Mineral->IsMined())
		{
			AddPin(ERootMapPinType::Mineral, Location, Drop->DisplayName, Drop->Icon, false)
				.Details.Add(LOCTEXT("MineralDetail", "내일 아침에 다시 생깁니다"));
		}
	}
	else if (const ARootItemPickup* Pickup = Cast<ARootItemPickup>(&Actor))
	{
		if (const FRootItemStack Stack = Pickup->GetStack(); !Stack.IsEmpty())
		{
			AddPin(ERootMapPinType::Item, Location, Stack.Item->DisplayName, Stack.Item->Icon, false)
				.Details.Add(FText::Format(LOCTEXT("Pickup", "떨어진 물건 {0}개"), Stack.Count));
		}
	}
	else if (const ARootPet* Pet = Cast<ARootPet>(&Actor))
	{
		AddPin(ERootMapPinType::Pet, Location, Pet->GetPetName(), nullptr, false)
			.Details.Add(Pet->IsFollowing() ? LOCTEXT("Following", "따라다니는 중") : LOCTEXT("Staying", "이곳에 머무는 중"));
	}
	else if (Actor.IsA<ARootCabin>())
	{
		AddPin(ERootMapPinType::Facility, Location, LOCTEXT("Cabin", "오두막"), CabinIcon, true)
			.Details.Add(LOCTEXT("CabinDetail", "침대와 통신기, 거울이 있는 집"));
	}
	else if (!Actor.IsA<ARootFarmGrid>())
	{
		const URootMapMarkerComponent* Marker = Actor.FindComponentByClass<URootMapMarkerComponent>();
		if (Marker && Marker->IsShown())
		{
			const bool bCrate = Actor.IsA<ARootSupplyCrate>();
			AddPin(bCrate ? ERootMapPinType::Item : ERootMapPinType::Facility, Location, Marker->GetLabel(), nullptr, true);
		}
	}
}

void URootMapView::AddFieldPins()
{
	// 온실의 밭은 온실의 설명에 들어가므로 바깥의 밭만 작물별로 모음
	struct FField
	{
		URootCropData* Crop = nullptr;
		FVector Sum = FVector::ZeroVector;
		TArray<FRootFarmTileState> Tiles;
	};
	TArray<FField> Fields;
	for (const ARootFarmTile* Tile : TActorRange<ARootFarmTile>(GetWorld()))
	{
		if (!Area->ContainsLocation(Tile->GetActorLocation()) || (Tile->GetOwner() && Tile->GetOwner()->IsA<ARootGreenhouse>()))
		{
			continue;
		}

		const FRootFarmTileState State = Tile->GetState();
		FField* Field = Fields.FindByPredicate([&State](const FField& Candidate) { return Candidate.Crop == State.Crop; });
		if (!Field)
		{
			Field = &Fields.AddDefaulted_GetRef();
			Field->Crop = State.Crop;
		}
		Field->Sum += Tile->GetActorLocation();
		Field->Tiles.Add(State);
	}

	for (const FField& Field : Fields)
	{
		const FVector Middle = Field.Sum / Field.Tiles.Num();
		if (!Field.Crop)
		{
			AddPin(ERootMapPinType::Crop, Middle, LOCTEXT("EmptyField", "빈 밭"), nullptr, false)
				.Details.Add(FText::Format(LOCTEXT("EmptyTiles", "씨앗을 심을 수 있는 땅 {0}칸"), Field.Tiles.Num()));
			continue;
		}

		FRootMapPin& Pin = AddPin(ERootMapPinType::Crop, Middle, FText::Format(LOCTEXT("Field", "{0} 밭"), Field.Crop->DisplayName),
			Field.Crop->HarvestItem ? Field.Crop->HarvestItem->Icon : nullptr, true);
		DescribeTiles(Field.Tiles, Pin.Details);
	}
}

void URootMapView::AddQuestPin()
{
	const ARootGameState* RootGameState = GetWorld()->GetGameState<ARootGameState>();
	const URootGuideComponent* Guide = RootGameState ? RootGameState->GetGuide() : nullptr;
	const FRootGuideStep* GuideStep = Guide ? Guide->GetShownStep() : nullptr;
	const AActor* GuideTarget = Guide ? Guide->GetTarget() : nullptr;
	if (GuideStep && GuideTarget && Area->ContainsLocation(GuideTarget->GetActorLocation()))
	{
		AddPin(ERootMapPinType::Quest, GuideTarget->GetActorLocation(),
			URootGuideComponent::GetChapterName(GuideStep->Chapter), QuestIcon, true).Details.Add(GuideStep->Text);
		return;
	}

	const URootQuestData* Quest = RootGameState ? RootGameState->GetQuests()->GetCurrentQuest() : nullptr;
	if (!Quest || Quest->Objectives.IsEmpty())
	{
		return;
	}

	const FRootQuestObjective& Objective = Quest->Objectives[0];
	const AActor* Place = nullptr;
	if (Objective.Goal == ERootQuestGoal::RestorePower)
	{
		for (const ARootPowerLine* PowerLine : TActorRange<ARootPowerLine>(GetWorld()))
		{
			if (PowerLine->GetPowerId() == Objective.PowerId && Area->ContainsLocation(PowerLine->GetActorLocation()))
			{
				Place = PowerLine;
			}
		}
	}
	if (UClass* PlaceClass = Place ? nullptr : GetQuestPlace(Objective.Goal))
	{
		for (const AActor* Candidate : TActorRange<AActor>(GetWorld(), PlaceClass))
		{
			if (!Candidate->IsHidden() && Area->ContainsLocation(Candidate->GetActorLocation()))
			{
				Place = Candidate;
				break;
			}
		}
	}

	if (Place)
	{
		FRootMapPin& Pin = AddPin(ERootMapPinType::Quest, Place->GetActorLocation(),
			FText::Format(LOCTEXT("QuestPin", "퀘스트: {0}"), Quest->Title), QuestIcon, true);
		Pin.Details.Add(Objective.Text);
	}
}

FVector2D URootMapView::GetPictureSize(const FVector2D& ViewSize) const
{
	const FVector2D WorldSize(Area->GetSize().Y, Area->GetSize().X);
	const double FitScale = FMath::Min(ViewSize.X / WorldSize.X, ViewSize.Y / WorldSize.Y);
	return WorldSize * (FitScale * Zoom);
}

FVector2D URootMapView::ToView(const FVector2D& MapPosition, const FVector2D& ViewSize) const
{
	return ViewSize * 0.5 + (MapPosition - Center) * GetPictureSize(ViewSize);
}

void URootMapView::MoveCenter(const FVector2D& NewCenter, const FVector2D& ViewSize)
{
	// 그림이 판보다 작은 방향으로는 가운데에 두고, 큰 방향으로는 가장자리까지만 옮김
	const FVector2D HalfView = ViewSize * 0.5 / GetPictureSize(ViewSize);
	Center.X = HalfView.X >= 0.5 ? 0.5 : FMath::Clamp(NewCenter.X, HalfView.X, 1.0 - HalfView.X);
	Center.Y = HalfView.Y >= 0.5 ? 0.5 : FMath::Clamp(NewCenter.Y, HalfView.Y, 1.0 - HalfView.Y);
}

const FRootMapPin* URootMapView::FindHoveredPin(const FVector2D& ViewSize) const
{
	if (!Cursor || bDragging)
	{
		return nullptr;
	}

	const FRootMapPin* Nearest = nullptr;
	double NearestDistance = RootPinSize * 0.6;
	for (const FRootMapPin& Pin : Pins)
	{
		// 작은 점도 고르기 쉽도록 보이는 것보다 넓게 잡음
		const double Distance = FVector2D::Distance(ToView(Pin.Position, ViewSize), *Cursor);
		if (IsTypeShown(Pin.Type) && Distance <= NearestDistance)
		{
			Nearest = &Pin;
			NearestDistance = Distance;
		}
	}
	return Nearest;
}

int32 URootMapView::NativePaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry, const FSlateRect& MyCullingRect,
	FSlateWindowElementList& OutDrawElements, int32 LayerId, const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const
{
	const FVector2D ViewSize(AllottedGeometry.GetLocalSize());
	FRootViewPainter Painter{ AllottedGeometry, OutDrawElements, LayerId + 1, InWidgetStyle.GetColorAndOpacityTint().A };
	static const FSlateRoundedBoxBrush ChartBrush(RootChartFill, 0.0f, RootChartGold, 2.0f);
	Painter.Box(FVector2D::ZeroVector, ViewSize, ChartBrush);
	if (!Area || ViewSize.X < 1.0 || ViewSize.Y < 1.0)
	{
		return Painter.Layer;
	}

	OutDrawElements.PushClip(FSlateClippingZone(AllottedGeometry));

	const FVector2D PictureSize = GetPictureSize(ViewSize);
	const FVector2D PictureTopLeft = ToView(FVector2D::ZeroVector, ViewSize);
	++Painter.Layer;
	if (UTexture2D* Texture = Area->GetMapTexture())
	{
		FSlateBrush PictureBrush;
		PictureBrush.SetResourceObject(Texture);
		Painter.Box(PictureTopLeft, PictureSize, PictureBrush);
	}

	++Painter.Layer;
	PaintGrid(Painter, PictureTopLeft, PictureSize, ViewSize, PictureSize.X / Area->GetSize().Y);

	// 큰 표시가 작은 점에 가려지지 않게 점을 먼저 그림
	const FRootMapPin* Hovered = FindHoveredPin(ViewSize);
	const FSlateFontInfo PinFont = URootUIStyle::GetFont(RootPinFontSize);
	static const FSlateRoundedBoxBrush DotBrush(FLinearColor::White, RootDotSize * 0.5f, FLinearColor(0.01f, 0.008f, 0.006f), 1.5f);
	static const FSlateRoundedBoxBrush RingBrush(FLinearColor::White, RootPinSize * 0.5f);
	static const FSlateRoundedBoxBrush LabelBrush(RootLabelFill, 4.0f);
	++Painter.Layer;
	for (const FRootMapPin& Pin : Pins)
	{
		if (!Pin.bMajor && IsTypeShown(Pin.Type))
		{
			const double Size = &Pin == Hovered ? RootDotSize * 1.5 : RootDotSize;
			Painter.Box(ToView(Pin.Position, ViewSize) - FVector2D(Size * 0.5), FVector2D(Size), DotBrush, GetTypeColor(Pin.Type));
		}
	}

	for (const FRootMapPin& Pin : Pins)
	{
		if (!Pin.bMajor || !IsTypeShown(Pin.Type))
		{
			continue;
		}

		// 층을 표시마다 올려야 겹친 표시의 그림과 테두리가 섞이지 않음
		const FVector2D Middle = ToView(Pin.Position, ViewSize);
		const double Size = &Pin == Hovered ? RootPinSize * 1.12 : RootPinSize;
		++Painter.Layer;
		Painter.Box(Middle - FVector2D(Size * 0.5), FVector2D(Size), RingBrush, GetTypeColor(Pin.Type));
		++Painter.Layer;
		Painter.Box(Middle - FVector2D(Size * 0.5 - 3.0), FVector2D(Size - 6.0), RingBrush, RootChartFill);
		++Painter.Layer;
		if (Pin.Icon.IsValid())
		{
			Painter.Picture(Middle, Size * 0.72, Pin.Icon.Get());
		}
		else
		{
			Painter.Box(Middle - FVector2D(RootDotSize * 0.5), FVector2D(RootDotSize), DotBrush, GetTypeColor(Pin.Type));
		}

		const FVector2D LabelSize = MeasureText(Pin.Name, PinFont) + FVector2D(14.0, 6.0);
		const FVector2D LabelTopLeft = Middle + FVector2D(-LabelSize.X * 0.5, Size * 0.5 + 2.0);
		Painter.Box(LabelTopLeft, LabelSize, LabelBrush);
		++Painter.Layer;
		Painter.Text(LabelTopLeft + FVector2D(7.0, 3.0), Pin.Name, PinFont, URootUIStyle::GetTextColor());
	}

	const APawn* PlayerPawn = GetOwningPlayerPawn();
	++Painter.Layer;
	if (PlayerPawn && Area->ContainsLocation(PlayerPawn->GetActorLocation()))
	{
		Painter.Picture(ToView(Area->GetMapPosition(PlayerPawn->GetActorLocation()), ViewSize), RootPlayerSize, ArrowTexture,
			PlayerPawn->GetActorRotation().Yaw);
	}
	Painter.Picture(FVector2D(ViewSize.X - RootCompassSize * 0.5 - 22.0, RootCompassSize * 0.5 + 22.0), RootCompassSize, CompassTexture);

	if (Hovered)
	{
		++Painter.Layer;
		PaintTip(Painter, *Hovered, *Cursor, ViewSize);
	}

	OutDrawElements.PopClip();
	return Painter.Layer;
}

FReply URootMapView::NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	if (InMouseEvent.GetEffectingButton() != EKeys::LeftMouseButton)
	{
		return FReply::Unhandled();
	}

	bDragging = true;
	return FReply::Handled().CaptureMouse(TakeWidget());
}

FReply URootMapView::NativeOnMouseButtonUp(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	if (!bDragging || InMouseEvent.GetEffectingButton() != EKeys::LeftMouseButton)
	{
		return FReply::Unhandled();
	}

	bDragging = false;
	return FReply::Handled().ReleaseMouseCapture();
}

FReply URootMapView::NativeOnMouseMove(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	const FVector2D ViewSize(InGeometry.GetLocalSize());
	const FVector2D NewCursor(InGeometry.AbsoluteToLocal(InMouseEvent.GetScreenSpacePosition()));
	if (bDragging && Cursor && Area)
	{
		MoveCenter(Center - (NewCursor - *Cursor) / GetPictureSize(ViewSize), ViewSize);
	}
	Cursor = NewCursor;
	return FReply::Handled();
}

void URootMapView::NativeOnMouseLeave(const FPointerEvent& InMouseEvent)
{
	Super::NativeOnMouseLeave(InMouseEvent);

	Cursor.Reset();
}

FReply URootMapView::NativeOnMouseWheel(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	if (!Area)
	{
		return FReply::Unhandled();
	}

	// 커서 아래의 자리가 그대로 있도록 확대
	const FVector2D ViewSize(InGeometry.GetLocalSize());
	const FVector2D Offset = FVector2D(InGeometry.AbsoluteToLocal(InMouseEvent.GetScreenSpacePosition())) - ViewSize * 0.5;
	const FVector2D Anchor = Center + Offset / GetPictureSize(ViewSize);
	Zoom = FMath::Clamp(Zoom * FMath::Pow(RootZoomStep, InMouseEvent.GetWheelDelta()), 1.0, RootMaxZoom);
	MoveCenter(Anchor - Offset / GetPictureSize(ViewSize), ViewSize);
	return FReply::Handled();
}

#undef LOCTEXT_NAMESPACE
