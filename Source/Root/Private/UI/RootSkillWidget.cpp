#include "UI/RootSkillWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Brushes/SlateColorBrush.h"
#include "Components/Border.h"
#include "Components/ButtonSlot.h"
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
#include "Core/RootPlayerState.h"
#include "Engine/Texture2D.h"
#include "Player/RootPlayerController.h"
#include "Rendering/DrawElements.h"
#include "Skill/RootSkillComponent.h"
#include "Styling/SlateTypes.h"
#include "UI/RootButton.h"
#include "UI/RootPromptWidget.h"
#include "UI/RootUIMotion.h"
#include "UI/RootUIStyle.h"
#include "UObject/ConstructorHelpers.h"

#define LOCTEXT_NAMESPACE "RootSkillWidget"

namespace
{
	const FVector2D RootSkillWindowSize(1240.0, 772.0);
	const FVector2D RootSkillMapPosition(0.0, 70.0);
	const FVector2D RootSkillMapSize(820.0, 640.0);
	const FVector2D RootSkillDetailPosition(888.0, 92.0);
	const FVector2D RootSkillDetailSize(346.0, 596.0);
	constexpr float RootSkillDividerX = 846.0f;

	// 1이면 1280x720처럼 창이 줄어들 때 선이 사라짐
	constexpr float RootSkillDividerWidth = 1.5f;
	constexpr float RootSkillFootHeight = 52.0f;

	// 톱니까지 들어가는 크기. 둥근 틀은 그 안에서 지름 96
	constexpr float RootSkillNodeSize = 114.0f;
	constexpr float RootSkillIconSize = 64.0f;
	constexpr float RootHubSize = 140.0f;
	const FVector2D RootBranchPlateSize(120.0, 56.0);

	// 오른쪽 설명 칸의 큰 아이콘
	constexpr float RootDetailNodeSize = 150.0f;
	constexpr float RootDetailIconSize = 84.0f;
	constexpr float RootDetailBodyHeight = 102.0f;

	// 덩굴의 잎과 전구가 틀에 가려지지 않게 피하는 거리
	constexpr double RootSkillNodeRadius = 58.0;
	constexpr double RootHubRadius = 66.0;
	constexpr double RootPlateMargin = 4.0;

	// 틀의 가장자리에 가운데를 맞춘 톱니. 안쪽 절반은 틀 밑에 들어감
	constexpr float RootSkillToothRadius = 48.0f;
	constexpr float RootHubToothRadius = 59.0f;
	const FVector2f RootToothSize(12.0f, 16.0f);

	// 더 늘리면 톱니가 서로 붙어 보임
	constexpr int32 RootMaxHubTeeth = 20;

	const FVector2D RootHubPosition(410.0, 316.0);
	constexpr float RootTrunkThickness = 8.0f;
	constexpr float RootTwigThickness = 6.5f;
	constexpr float RootStrandThickness = 3.0f;
	constexpr float RootStalkThickness = 2.5f;

	// 덩굴은 곡선을 따라 물결치고, 잎이나 전구가 일정한 거리마다 좌우로 번갈아 달림
	constexpr int32 RootVinePoints = 48;
	constexpr double RootVineWaveRate = 0.13;
	constexpr double RootStemWave = 2.2;
	constexpr double RootStrandWave = 4.0;
	constexpr double RootFirstLeaf = 10.0;
	constexpr double RootLeafSpacing = 12.0;

	FLinearColor MakeSkillColor(uint8 Red, uint8 Green, uint8 Blue, uint8 Alpha = 255)
	{
		return FLinearColor::FromSRGBColor(FColor(Red, Green, Blue, Alpha));
	}

	const FLinearColor RootSkillShadeColor = MakeSkillColor(10, 15, 24, 100);
	const FLinearColor RootSkillNoteColor = MakeSkillColor(163, 151, 124);
	const FLinearColor RootSkillBodyColor = MakeSkillColor(230, 216, 184);
	const FLinearColor RootSkillDividerColor = MakeSkillColor(109, 82, 49);

	// 줄기를 그리는 순서. 어두운 가장자리 위에 바탕, 밝은 곳, 빛을 점점 가늘게 겹침
	struct FRootStemLayer
	{
		float Width;
		float Offset;
	};
	constexpr FRootStemLayer RootStemLayers[] = { { 1.0f, 0.0f }, { 0.72f, 0.0f }, { 0.42f, -0.06f }, { 0.14f, -0.16f } };

	// 농장 테두리의 덩굴과 같은 초록, 그리고 아직 찍지 않아 시든 색
	const FLinearColor RootVineColors[] = {
		MakeSkillColor(16, 35, 26), MakeSkillColor(47, 107, 64), MakeSkillColor(74, 148, 85), MakeSkillColor(131, 197, 124) };
	const FLinearColor RootDryVineColors[] = {
		MakeSkillColor(25, 26, 24), MakeSkillColor(69, 70, 62), MakeSkillColor(92, 92, 81), MakeSkillColor(119, 118, 106) };

	// 마우스를 올리면 원래 밝기로 돌아오는 틀
	const FLinearColor RootSkillRestColor = MakeSkillColor(228, 228, 228);
	const FLinearColor RootSkillDimIconColor(1.0f, 1.0f, 1.0f, 0.7f);

	struct FRootSkillBranch
	{
		FText Name;

		// 마인드맵에서 이름판의 가운데
		FVector2D Position;
	};

	struct FRootSkillInfo
	{
		ERootSkill Skill;
		int32 Branch;
		const TCHAR* Icon;

		// 마인드맵에서 아이콘의 가운데
		FVector2D Position;

		// 덩굴이 휘면서 향하는 점. 줄기가 뻗던 방향으로 나오게 둠
		FVector2D Bend;

		// 위로 뻗은 스킬은 덩굴이 이름을 가리지 않게 이름을 위에 둠
		bool bNameAbove;

		FText Name;
		FText Summary;
		FText Description;
		FText BonusName;
	};

	const TArray<FRootSkillBranch>& GetSkillBranches()
	{
		static const TArray<FRootSkillBranch> Branches = {
			{ LOCTEXT("Farming", "농사"), FVector2D(252.0, 244.0) },
			{ LOCTEXT("Combat", "전투"), FVector2D(568.0, 244.0) },
			{ LOCTEXT("Exploration", "탐험"), FVector2D(410.0, 458.0) }
		};
		return Branches;
	}

	const TArray<FRootSkillInfo>& GetSkillInfos()
	{
		static const TArray<FRootSkillInfo> Infos = {
			{ ERootSkill::HarvestYield, 0, TEXT("T_UI_SkillHarvestYield"), FVector2D(208.0, 104.0), FVector2D(192.0, 217.0), true,
				LOCTEXT("HarvestYield", "수확량"),
				LOCTEXT("HarvestYieldSummary", "작물을 거둘 때 더 많이 얻습니다"),
				LOCTEXT("HarvestYieldDetail", "작물을 거둘 때 더 많이 얻습니다. 딱 떨어지지 않는 만큼은 그 확률로 하나를 더 줍니다."),
				LOCTEXT("HarvestYieldBonus", "지금 수확량") },
			{ ERootSkill::RareChance, 0, TEXT("T_UI_SkillRareChance"), FVector2D(88.0, 300.0), FVector2D(181.0, 212.0), false,
				LOCTEXT("RareChance", "희귀 작물 확률"),
				LOCTEXT("RareChanceSummary", "희귀한 작물이 더 자주 나옵니다"),
				LOCTEXT("RareChanceDetail", "작물을 거둘 때 희귀한 작물이 함께 나올 확률이 올라갑니다. 희귀한 작물이 있는 작물에만 통합니다."),
				LOCTEXT("RareChanceBonus", "지금 나올 확률") },
			{ ERootSkill::AttackPower, 1, TEXT("T_UI_SkillAttackPower"), FVector2D(612.0, 104.0), FVector2D(628.0, 217.0), true,
				LOCTEXT("AttackPower", "공격력"),
				LOCTEXT("AttackPowerSummary", "무기로 주는 피해가 커집니다"),
				LOCTEXT("AttackPowerDetail", "모든 무기로 주는 피해가 커집니다. 무기를 바꾸거나 강화해도 그대로 더해집니다."),
				LOCTEXT("AttackPowerBonus", "지금 공격력") },
			{ ERootSkill::Defense, 1, TEXT("T_UI_SkillDefense"), FVector2D(732.0, 300.0), FVector2D(639.0, 212.0), false,
				LOCTEXT("Defense", "방어력"),
				LOCTEXT("DefenseSummary", "받는 피해가 줄어듭니다"),
				LOCTEXT("DefenseDetail", "받는 피해가 줄어듭니다. 방패를 들고 막으면 거기에서 한 번 더 줄어듭니다."),
				LOCTEXT("DefenseBonus", "지금 피해 감소") },
			{ ERootSkill::MoveSpeed, 2, TEXT("T_UI_SkillMoveSpeed"), FVector2D(262.0, 532.0), FVector2D(410.0, 532.0), false,
				LOCTEXT("MoveSpeed", "이동 속도"),
				LOCTEXT("MoveSpeedSummary", "걷고 달리는 속도가 빨라집니다"),
				LOCTEXT("MoveSpeedDetail", "걷고 달리는 속도가 빨라집니다. 농장, 던전, 광장 어디에서나 통합니다."),
				LOCTEXT("MoveSpeedBonus", "지금 이동 속도") },
			{ ERootSkill::BatteryEfficiency, 2, TEXT("T_UI_SkillBatteryEfficiency"), FVector2D(558.0, 532.0), FVector2D(410.0, 532.0), false,
				LOCTEXT("BatteryEfficiency", "배터리 효율"),
				LOCTEXT("BatteryEfficiencySummary", "배터리가 천천히 닳습니다"),
				LOCTEXT("BatteryEfficiencyDetail", "공격, 대시, 방패에 쓰는 배터리가 줄어듭니다. 던전에 더 오래 머물 수 있습니다."),
				LOCTEXT("BatteryEfficiencyBonus", "지금 배터리 절약") }
		};
		return Infos;
	}

	FText DescribeBonus(float Bonus)
	{
		return FText::Format(LOCTEXT("Bonus", "+{0}"), FText::AsPercent(Bonus));
	}

	FText DescribeRank(int32 Rank, int32 MaxRank)
	{
		return FText::Format(LOCTEXT("RankValue", "{0} / {1}"), FText::AsNumber(Rank), FText::AsNumber(MaxRank));
	}

	UCanvasPanelSlot* PlaceAt(UCanvasPanel& Canvas, UWidget& Widget, const FVector2D& Position, const FVector2D& Size)
	{
		UCanvasPanelSlot* CanvasSlot = Canvas.AddChildToCanvas(&Widget);
		CanvasSlot->SetPosition(Position);
		CanvasSlot->SetSize(Size);
		return CanvasSlot;
	}

	void PlaceCentered(UCanvasPanel& Canvas, UWidget& Widget, const FVector2D& Center, const FVector2D& Size)
	{
		PlaceAt(Canvas, Widget, Center - Size * 0.5, Size);
	}

	UTextBlock* CreateColoredText(UWidgetTree& WidgetTree, const FText& Text, int32 FontSize, const FLinearColor& Color)
	{
		UTextBlock* TextBlock = URootUIStyle::CreateText(WidgetTree, Text, FontSize);
		TextBlock->SetColorAndOpacity(FSlateColor(Color));
		return TextBlock;
	}

	UTextBlock* CreateTitleText(UWidgetTree& WidgetTree, const FText& Text, int32 FontSize)
	{
		UTextBlock* TextBlock = URootUIStyle::CreateText(WidgetTree, Text, FontSize);
		URootUIStyle::ApplyTitle(*TextBlock);
		return TextBlock;
	}

	bool IsInsideCircle(const FVector2D& Point, const FVector2D& Center, double Radius)
	{
		return FVector2D::DistSquared(Point, Center) <= FMath::Square(Radius);
	}

	bool IsInsidePlate(const FVector2D& Point, const FVector2D& Center)
	{
		const FVector2D Distance = (Point - Center).GetAbs();
		return Distance.X <= RootBranchPlateSize.X * 0.5 + RootPlateMargin && Distance.Y <= RootBranchPlateSize.Y * 0.5 + RootPlateMargin;
	}

	// 찍지 않은 스킬에는 톱니가 없고, 찍을 때마다 두 개씩 늘어남
	int32 GetSkillTeeth(int32 Rank)
	{
		return Rank > 0 ? 4 + Rank * 2 : 0;
	}

	int32 GetHubTeeth(int32 Level)
	{
		return FMath::Min(5 + Level, RootMaxHubTeeth);
	}

	// 생성자에서만 부를 것
	UTexture2D* FindSkillTexture(const TCHAR* Name)
	{
		const FString Path = FString::Printf(TEXT("/Game/Root/Art/UI/%s.%s"), Name, Name);
		return ConstructorHelpers::FObjectFinderOptional<UTexture2D>(*Path).Get();
	}

	FSlateBrush MakeSkillBrush(UTexture2D* Texture, const FVector2D& Size, const FLinearColor& Tint = FLinearColor::White)
	{
		FSlateBrush Brush;
		Brush.SetResourceObject(Texture);
		Brush.SetImageSize(Size);
		Brush.DrawAs = Texture ? ESlateBrushDrawType::Image : ESlateBrushDrawType::NoDrawType;
		Brush.TintColor = FSlateColor(Tint);
		return Brush;
	}

	void StyleNode(URootButton& Button, UTexture2D* Frame)
	{
		const FSlateBrush Hovered = MakeSkillBrush(Frame, FVector2D(RootSkillNodeSize));
		FButtonStyle Style = Button.GetStyle();
		Style.SetNormal(MakeSkillBrush(Frame, FVector2D(RootSkillNodeSize), RootSkillRestColor));
		Style.SetHovered(Hovered);
		Style.SetPressed(Hovered);
		Style.SetNormalPadding(FMargin(0.0f));
		Style.SetPressedPadding(FMargin(0.0f));
		Button.SetStyle(Style);
	}

	void DrawStem(FSlateWindowElementList& OutDrawElements, int32 LayerId, const FGeometry& Geometry, const TArray<FVector2f>& Points,
		float Thickness, TConstArrayView<FLinearColor> Colors, float Opacity)
	{
		for (int32 Index = 0; Index < UE_ARRAY_COUNT(RootStemLayers); ++Index)
		{
			const FRootStemLayer& Layer = RootStemLayers[Index];
			TArray<FVector2f> LayerPoints = Points;
			for (FVector2f& Point : LayerPoints)
			{
				Point += FVector2f(Layer.Offset * Thickness);
			}
			FSlateDrawElement::MakeLines(OutDrawElements, LayerId + Index, Geometry.ToPaintGeometry(), MoveTemp(LayerPoints),
				ESlateDrawEffect::None, Colors[Index].CopyWithNewOpacity(Opacity), true, Layer.Width * Thickness);
		}
	}
}

URootSkillMachineWidget::URootSkillMachineWidget(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	ToothBrush = MakeSkillBrush(FindSkillTexture(TEXT("T_UI_SkillTooth")), FVector2D(RootToothSize.Y));
	LeafBrush = MakeSkillBrush(FindSkillTexture(TEXT("T_UI_SkillLeaf")), FVector2D(1.0f));
	DryLeafBrush = MakeSkillBrush(FindSkillTexture(TEXT("T_UI_SkillLeafDry")), FVector2D(1.0f));
	BulbBrush = MakeSkillBrush(FindSkillTexture(TEXT("T_UI_SkillBulb")), FVector2D(1.0f));
	DarkBulbBrush = MakeSkillBrush(FindSkillTexture(TEXT("T_UI_SkillBulbOff")), FVector2D(1.0f));
}

void URootSkillMachineWidget::AddVine(const FVector2D& Start, const FVector2D& Bend, const FVector2D& End, bool bTrunk,
	TFunctionRef<bool(const FVector2D&)> IsHidden)
{
	// 덩굴마다 물결과 잎의 순서가 다르게 보이게 함
	const int32 Seed = Vines.Num();
	FVine& Vine = Vines.AddDefaulted_GetRef();
	Vine.bTrunk = bTrunk;

	const auto GetPoint = [&Start, &Bend, &End](int32 Index)
	{
		const double Alpha = static_cast<double>(FMath::Clamp(Index, 0, RootVinePoints)) / RootVinePoints;
		return FMath::Lerp(FMath::Lerp(Start, Bend, Alpha), FMath::Lerp(Bend, End, Alpha), Alpha);
	};

	double Length = 0.0;
	double NextLeaf = RootFirstLeaf;
	int32 LeafIndex = Seed;
	for (int32 Index = 0; Index <= RootVinePoints; ++Index)
	{
		const FVector2D Point = GetPoint(Index);
		const FVector2D Along = (GetPoint(Index + 1) - GetPoint(Index - 1)).GetSafeNormal();
		const FVector2D Side(-Along.Y, Along.X);
		Length += FVector2D::Distance(Point, GetPoint(Index - 1));

		const double Wave = FMath::Sin(Length * RootVineWaveRate + Seed);
		const FVector2D StemPoint = Point + Side * Wave * RootStemWave;
		Vine.Stem.Add(FVector2f(StemPoint));
		Vine.Strand.Add(FVector2f(Point - Side * Wave * RootStrandWave));

		if (Length < NextLeaf)
		{
			continue;
		}
		NextLeaf += RootLeafSpacing;
		++LeafIndex;
		if (IsHidden(Point))
		{
			continue;
		}

		// 세 번에 한 번은 잎 대신 크고 작은 전구 두 개
		const FVector2D Outward = LeafIndex % 2 != 0 ? Side : -Side;
		if (LeafIndex % 3 == 0)
		{
			Vine.Bulbs.Add({ FVector2f(StemPoint), FVector2f(StemPoint + Outward * 12.0 + Along * 3.0), 17.0f });
			Vine.Bulbs.Add({ FVector2f(StemPoint), FVector2f(StemPoint + Outward * 7.0 + Along * 10.0), 13.0f });
		}
		else
		{
			const FVector2D Direction = Outward + Along * 0.7;
			Vine.Leaves.Add({ FVector2f(StemPoint), static_cast<float>(FMath::Atan2(Direction.Y, Direction.X)),
				15.0f + LeafIndex * 7 % 5 });
		}
	}
}

void URootSkillMachineWidget::SetVineLit(int32 VineIndex, bool bLit)
{
	if (Vines.IsValidIndex(VineIndex))
	{
		Vines[VineIndex].bLit = bLit;
		Invalidate(EInvalidateWidgetReason::Paint);
	}
}

int32 URootSkillMachineWidget::AddGear(const FVector2D& Center, float Radius, float Scale)
{
	return Gears.Add({ FVector2f(Center), Radius, Scale, 0 });
}

void URootSkillMachineWidget::SetTeeth(int32 GearIndex, int32 Teeth)
{
	if (Gears.IsValidIndex(GearIndex))
	{
		Gears[GearIndex].Teeth = Teeth;
		Invalidate(EInvalidateWidgetReason::Paint);
	}
}

int32 URootSkillMachineWidget::NativePaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry, const FSlateRect& MyCullingRect,
	FSlateWindowElementList& OutDrawElements, int32 LayerId, const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const
{
	// 창이 나타나고 사라질 때 직접 그린 덩굴과 톱니도 함께 옅어지게 함
	const float Opacity = InWidgetStyle.GetColorAndOpacityTint().A;
	const FLinearColor Tint(1.0f, 1.0f, 1.0f, Opacity);
	constexpr int32 LayerCount = UE_ARRAY_COUNT(RootStemLayers);
	const int32 StemLayer = LayerId + LayerCount;
	const int32 LeafLayer = StemLayer + LayerCount;
	const int32 BulbLayer = LeafLayer + 1;
	const int32 ToothLayer = BulbLayer + 1;
	for (const FVine& Vine : Vines)
	{
		const TConstArrayView<FLinearColor> Colors = Vine.bLit ? RootVineColors : RootDryVineColors;
		DrawStem(OutDrawElements, LayerId, AllottedGeometry, Vine.Strand, RootStrandThickness, Colors, Opacity);
		for (const FBulb& Bulb : Vine.Bulbs)
		{
			DrawStem(OutDrawElements, LayerId, AllottedGeometry, { Bulb.Root, Bulb.Position }, RootStalkThickness, Colors, Opacity);
		}
		DrawStem(OutDrawElements, StemLayer, AllottedGeometry, Vine.Stem, Vine.bTrunk ? RootTrunkThickness : RootTwigThickness,
			Colors, Opacity);

		// 잎 그림은 아래 끝이 줄기에 붙고 위를 향하므로 90도를 더 돌림
		for (const FLeaf& Leaf : Vine.Leaves)
		{
			const FVector2f Size(Leaf.Length * 2.0f / 3.0f, Leaf.Length);
			const FVector2f Position = Leaf.Position - FVector2f(Size.X * 0.5f, Size.Y);
			const FSlateRenderTransform Rotation(FQuat2f(Leaf.Angle + UE_HALF_PI));
			FSlateDrawElement::MakeBox(OutDrawElements, LeafLayer,
				AllottedGeometry.ToPaintGeometry(Size, FSlateLayoutTransform(Position), Rotation, FVector2f(0.5f, 1.0f)),
				Vine.bLit ? &LeafBrush : &DryLeafBrush, ESlateDrawEffect::None, Tint);
		}
		for (const FBulb& Bulb : Vine.Bulbs)
		{
			const FVector2f Size(Bulb.Size);
			FSlateDrawElement::MakeBox(OutDrawElements, BulbLayer,
				AllottedGeometry.ToPaintGeometry(Size, FSlateLayoutTransform(Bulb.Position - Size * 0.5f)),
				Vine.bLit ? &BulbBrush : &DarkBulbBrush, ESlateDrawEffect::None, Tint);
		}
	}

	// 톱니 하나를 틀의 위쪽에 놓고, 틀의 가운데를 축으로 돌려 가며 고르게 두름
	for (const FGear& Gear : Gears)
	{
		const FVector2f Size = RootToothSize * Gear.Scale;
		const FVector2f Position = Gear.Center - FVector2f(Size.X * 0.5f, Gear.Radius + Size.Y * 0.5f);
		const FVector2f Pivot(0.5f, (Gear.Radius + Size.Y * 0.5f) / Size.Y);
		for (int32 Index = 0; Index < Gear.Teeth; ++Index)
		{
			const FSlateRenderTransform Rotation(FQuat2f(UE_TWO_PI * Index / Gear.Teeth));
			FSlateDrawElement::MakeBox(OutDrawElements, ToothLayer,
				AllottedGeometry.ToPaintGeometry(Size, FSlateLayoutTransform(Position), Rotation, Pivot), &ToothBrush,
				ESlateDrawEffect::None, Tint);
		}
	}

	return Super::NativePaint(Args, AllottedGeometry, MyCullingRect, OutDrawElements, ToothLayer + 1,
		InWidgetStyle, bParentEnabled);
}

URootSkillWidget::URootSkillWidget(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	DimFrame = FindSkillTexture(TEXT("T_UI_SkillRingDim"));
	LearnedFrame = FindSkillTexture(TEXT("T_UI_SkillRing"));
	DimPlate = FindSkillTexture(TEXT("T_UI_SkillPlateDim"));
	LitPlate = FindSkillTexture(TEXT("T_UI_SkillPlate"));
	SelectedDimFrame = FindSkillTexture(TEXT("T_UI_SkillRingDimSelected"));
	SelectedLearnedFrame = FindSkillTexture(TEXT("T_UI_SkillRingSelected"));
	for (const FRootSkillInfo& Info : GetSkillInfos())
	{
		SkillIcons.Add(FindSkillTexture(Info.Icon));
	}
}

void URootSkillWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	UCanvasPanel* Screen = WidgetTree->ConstructWidget<UCanvasPanel>();
	WidgetTree->RootWidget = Screen;

	// 뒤의 화면을 살짝 어둡게 해서 창이 돋보이게 함
	UImage* Shade = WidgetTree->ConstructWidget<UImage>();
	Shade->SetColorAndOpacity(RootSkillShadeColor);
	Shade->SetVisibility(ESlateVisibility::HitTestInvisible);
	UCanvasPanelSlot* ShadeSlot = Screen->AddChildToCanvas(Shade);
	ShadeSlot->SetAnchors(FAnchors(0.0f, 0.0f, 1.0f, 1.0f));
	ShadeSlot->SetOffsets(FMargin(0.0f));

	UCanvasPanel* Canvas = WidgetTree->ConstructWidget<UCanvasPanel>();
	USizeBox* Box = WidgetTree->ConstructWidget<USizeBox>();
	Box->SetWidthOverride(RootSkillWindowSize.X);
	Box->SetHeightOverride(RootSkillWindowSize.Y);
	Box->SetContent(Canvas);
	UCanvasPanelSlot* WindowSlot = Screen->AddChildToCanvas(URootUIStyle::CreateWindow(*WidgetTree, *Box));
	WindowSlot->SetAnchors(FAnchors(0.5f, 0.5f));
	WindowSlot->SetAlignment(FVector2D(0.5, 0.5));
	WindowSlot->SetPosition(FVector2D::ZeroVector);
	WindowSlot->SetAutoSize(true);

	CreateHeader(*Canvas);
	CreateMap(*Canvas);
	CreateDetail(*Canvas);
	CreateFooter(*Canvas);

	Prompt = CreateWidget<URootPromptWidget>(this, URootPromptWidget::StaticClass());
	UCanvasPanelSlot* PromptSlot = Screen->AddChildToCanvas(Prompt);
	PromptSlot->SetAnchors(FAnchors(0.0f, 0.0f, 1.0f, 1.0f));
	PromptSlot->SetOffsets(FMargin(0.0f));
}

void URootSkillWidget::NativeConstruct()
{
	Super::NativeConstruct();

	if (URootSkillComponent* Skills = GetSkills())
	{
		Skills->OnSkillsChanged.RemoveAll(this);
		Skills->OnSkillsChanged.AddUObject(this, &URootSkillWidget::Refresh);
	}
	Refresh();
}

void URootSkillWidget::NativeDestruct()
{
	if (URootSkillComponent* Skills = GetSkills())
	{
		Skills->OnSkillsChanged.RemoveAll(this);
	}

	Super::NativeDestruct();
}

URootSkillComponent* URootSkillWidget::GetSkills() const
{
	const ARootPlayerState* RootPlayerState = GetOwningPlayerState<ARootPlayerState>();
	return RootPlayerState ? RootPlayerState->GetSkills() : nullptr;
}

void URootSkillWidget::CreateHeader(UCanvasPanel& Canvas)
{
	UHorizontalBox* Row = WidgetTree->ConstructWidget<UHorizontalBox>();
	PlaceAt(Canvas, *Row, FVector2D(6.0, -5.0), FVector2D(RootSkillWindowSize.X - 6.0, 58.0));

	UHorizontalBoxSlot* TitleSlot = Row->AddChildToHorizontalBox(CreateTitleText(*WidgetTree, LOCTEXT("Title", "스킬"), 38));
	TitleSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
	TitleSlot->SetVerticalAlignment(VAlign_Center);
	Row->AddChildToHorizontalBox(CreateColoredText(*WidgetTree, LOCTEXT("Points", "남은 포인트"), 17, RootSkillNoteColor))
		->SetVerticalAlignment(VAlign_Center);
	PointText = CreateTitleText(*WidgetTree, FText::GetEmpty(), 25);
	UHorizontalBoxSlot* PointSlot = Row->AddChildToHorizontalBox(PointText);
	PointSlot->SetVerticalAlignment(VAlign_Center);
	PointSlot->SetPadding(FMargin(12.0f, 0.0f, 0.0f, 0.0f));
}

void URootSkillWidget::CreateMap(UCanvasPanel& Canvas)
{
	UCanvasPanel* Map = WidgetTree->ConstructWidget<UCanvasPanel>();
	PlaceAt(Canvas, *Map, RootSkillMapPosition, RootSkillMapSize);

	Machine = CreateWidget<URootSkillMachineWidget>(this, URootSkillMachineWidget::StaticClass());
	Machine->SetVisibility(ESlateVisibility::HitTestInvisible);
	PlaceAt(*Map, *Machine, FVector2D::ZeroVector, RootSkillMapSize);

	// 줄기가 먼저라서 덩굴의 번호가 갈래의 번호와 같음
	const TArray<FRootSkillBranch>& Branches = GetSkillBranches();
	for (const FRootSkillBranch& Branch : Branches)
	{
		Machine->AddVine(RootHubPosition, (RootHubPosition + Branch.Position) * 0.5, Branch.Position, true, [&Branch](const FVector2D& Point)
		{
			return IsInsideCircle(Point, RootHubPosition, RootHubRadius) || IsInsidePlate(Point, Branch.Position);
		});
	}

	const TArray<FRootSkillInfo>& Infos = GetSkillInfos();
	for (const FRootSkillInfo& Info : Infos)
	{
		const FVector2D& Branch = Branches[Info.Branch].Position;
		Machine->AddVine(Branch, Info.Bend, Info.Position, false, [&Branch, &Info](const FVector2D& Point)
		{
			return IsInsidePlate(Point, Branch) || IsInsideCircle(Point, Info.Position, RootSkillNodeRadius);
		});
	}

	const auto AddFrame = [this, Map](UWidget& Content, const FVector2D& Center, const FVector2D& Size)
	{
		// 내용을 넣은 뒤에 정한 정렬은 무시됨
		UBorder* Frame = WidgetTree->ConstructWidget<UBorder>();
		Frame->SetPadding(FMargin(0.0f));
		Frame->SetHorizontalAlignment(HAlign_Center);
		Frame->SetVerticalAlignment(VAlign_Center);
		Frame->SetContent(&Content);
		PlaceCentered(*Map, *Frame, Center, Size);
		return Frame;
	};
	for (const FRootSkillBranch& Branch : Branches)
	{
		UTextBlock* NameText = URootUIStyle::CreateText(*WidgetTree, Branch.Name, 17);
		UBorder* Plate = AddFrame(*NameText, Branch.Position, RootBranchPlateSize);
		BranchPlates.Add(Plate);
		BranchNames.Add(NameText);
	}

	UVerticalBox* Hub = WidgetTree->ConstructWidget<UVerticalBox>();
	Hub->AddChildToVerticalBox(CreateColoredText(*WidgetTree, LOCTEXT("Level", "레벨"), 14, RootSkillNoteColor))
		->SetHorizontalAlignment(HAlign_Center);
	LevelText = CreateTitleText(*WidgetTree, FText::GetEmpty(), 33);
	UVerticalBoxSlot* LevelSlot = Hub->AddChildToVerticalBox(LevelText);
	LevelSlot->SetHorizontalAlignment(HAlign_Center);
	LevelSlot->SetPadding(FMargin(0.0f, -10.0f, 0.0f, 0.0f));
	UBorder* HubFrame = AddFrame(*Hub, RootHubPosition, FVector2D(RootHubSize));
	HubFrame->SetBrush(MakeSkillBrush(LearnedFrame, FVector2D(RootHubSize)));
	HubGear = Machine->AddGear(RootHubPosition, RootHubToothRadius, RootHubSize / RootSkillNodeSize);

	for (int32 Index = 0; Index < Infos.Num(); ++Index)
	{
		CreateSkillNode(*Map, Index);
	}
}

void URootSkillWidget::CreateSkillNode(UCanvasPanel& Map, int32 SkillIndex)
{
	const FRootSkillInfo& Info = GetSkillInfos()[SkillIndex];
	FSkillNode& Node = Nodes.AddDefaulted_GetRef();
	Node.VineIndex = GetSkillBranches().Num() + SkillIndex;
	Node.GearIndex = Machine->AddGear(Info.Position, RootSkillToothRadius, 1.0f);

	Node.Icon = URootUIStyle::CreateImage(*WidgetTree, SkillIcons[SkillIndex], RootSkillIconSize);
	Node.Button = URootButton::CreateWithContent(*WidgetTree, *Node.Icon, FMargin(0.0f), [this, SkillIndex]() { Select(SkillIndex); });
	if (UButtonSlot* IconSlot = Cast<UButtonSlot>(Node.Icon->Slot))
	{
		IconSlot->SetHorizontalAlignment(HAlign_Center);
	}
	Node.Button->SetToolTip(URootUIStyle::CreateToolTip(*WidgetTree, Info.Name, Info.Summary));
	PlaceCentered(Map, *Node.Button, Info.Position, FVector2D(RootSkillNodeSize));

	UVerticalBox* Label = WidgetTree->ConstructWidget<UVerticalBox>();
	Node.NameText = URootUIStyle::CreateText(*WidgetTree, Info.Name, 17);
	Node.RankText = CreateColoredText(*WidgetTree, FText::GetEmpty(), 14, RootSkillNoteColor);
	Label->AddChildToVerticalBox(Node.NameText)->SetHorizontalAlignment(HAlign_Center);
	UVerticalBoxSlot* RankSlot = Label->AddChildToVerticalBox(Node.RankText);
	RankSlot->SetHorizontalAlignment(HAlign_Center);
	RankSlot->SetPadding(FMargin(0.0f, -4.0f, 0.0f, 0.0f));

	// 글꼴은 글자 위에 빈틈이 있어 아래에 놓는 이름은 틀에 더 붙임
	const double LabelDistance = RootSkillNodeSize * 0.5 + (Info.bNameAbove ? 5.0 : -3.0);
	UCanvasPanelSlot* LabelSlot = Map.AddChildToCanvas(Label);
	LabelSlot->SetPosition(Info.Position + FVector2D(0.0, Info.bNameAbove ? -LabelDistance : LabelDistance));
	LabelSlot->SetAlignment(FVector2D(0.5, Info.bNameAbove ? 1.0 : 0.0));
	LabelSlot->SetAutoSize(true);
}

void URootSkillWidget::CreateDetail(UCanvasPanel& Canvas)
{
	UImage* Divider = WidgetTree->ConstructWidget<UImage>();
	Divider->SetBrush(FSlateColorBrush(RootSkillDividerColor));
	PlaceAt(Canvas, *Divider, FVector2D(RootSkillDividerX, RootSkillDetailPosition.Y), FVector2D(RootSkillDividerWidth, RootSkillDetailSize.Y));

	UTextBlock* Hint = CreateColoredText(*WidgetTree,
		LOCTEXT("Hint", "스킬 아이콘을 누르면 여기에 자세한 설명이 나옵니다."), 16, RootSkillNoteColor);
	Hint->SetAutoWrapText(true);
	Hint->SetJustification(ETextJustify::Center);
	Hint->SetLineHeightPercentage(1.2f);
	PlaceAt(Canvas, *Hint, RootSkillDetailPosition, RootSkillDetailSize);
	DetailHint = Hint;

	UVerticalBox* Column = WidgetTree->ConstructWidget<UVerticalBox>();
	PlaceAt(Canvas, *Column, RootSkillDetailPosition, RootSkillDetailSize);
	DetailContent = Column;

	// 남는 높이를 위에 더 나누어 제목이 위로 쏠리지 않게 함
	const auto AddGap = [this, Column](float Share)
	{
		FSlateChildSize GapSize(ESlateSizeRule::Fill);
		GapSize.Value = Share;
		Column->AddChildToVerticalBox(WidgetTree->ConstructWidget<USpacer>())->SetSize(GapSize);
	};
	AddGap(1.0f);

	UCanvasPanel* Emblem = WidgetTree->ConstructWidget<UCanvasPanel>();
	const FVector2D EmblemCenter(RootSkillDetailSize.X * 0.5, RootDetailNodeSize * 0.5);
	const float EmblemScale = RootDetailNodeSize / RootSkillNodeSize;
	DetailMachine = CreateWidget<URootSkillMachineWidget>(this, URootSkillMachineWidget::StaticClass());
	PlaceAt(*Emblem, *DetailMachine, FVector2D::ZeroVector, FVector2D(RootSkillDetailSize.X, RootDetailNodeSize));
	DetailGear = DetailMachine->AddGear(EmblemCenter, RootSkillToothRadius * EmblemScale, EmblemScale);
	DetailFrame = WidgetTree->ConstructWidget<UImage>();
	PlaceCentered(*Emblem, *DetailFrame, EmblemCenter, FVector2D(RootDetailNodeSize));
	DetailIcon = WidgetTree->ConstructWidget<UImage>();
	PlaceCentered(*Emblem, *DetailIcon, EmblemCenter, FVector2D(RootDetailIconSize));
	USizeBox* EmblemBox = WidgetTree->ConstructWidget<USizeBox>();
	EmblemBox->SetHeightOverride(RootDetailNodeSize);
	EmblemBox->SetContent(Emblem);
	Column->AddChildToVerticalBox(EmblemBox);

	DetailName = CreateTitleText(*WidgetTree, FText::GetEmpty(), 31);
	UVerticalBoxSlot* NameSlot = Column->AddChildToVerticalBox(DetailName);
	NameSlot->SetHorizontalAlignment(HAlign_Center);
	NameSlot->SetPadding(FMargin(0.0f, 6.0f, 0.0f, 0.0f));
	DetailBranch = CreateColoredText(*WidgetTree, FText::GetEmpty(), 15, RootSkillNoteColor);
	UVerticalBoxSlot* BranchSlot = Column->AddChildToVerticalBox(DetailBranch);
	BranchSlot->SetHorizontalAlignment(HAlign_Center);
	BranchSlot->SetPadding(FMargin(0.0f, 4.0f, 0.0f, 0.0f));
	DetailBody = CreateColoredText(*WidgetTree, FText::GetEmpty(), 16, RootSkillBodyColor);
	DetailBody->SetAutoWrapText(true);
	DetailBody->SetJustification(ETextJustify::Center);
	DetailBody->SetLineHeightPercentage(1.2f);

	// 설명의 줄 수가 달라도 아이콘과 제목이 움직이지 않게 세 줄의 자리를 비워 둠
	USizeBox* BodyBox = WidgetTree->ConstructWidget<USizeBox>();
	BodyBox->SetMinDesiredHeight(RootDetailBodyHeight);
	BodyBox->SetContent(DetailBody);
	Column->AddChildToVerticalBox(BodyBox)->SetPadding(FMargin(0.0f, 18.0f, 0.0f, 0.0f));
	AddGap(0.4f);

	UImage* FactLine = WidgetTree->ConstructWidget<UImage>();
	FSlateColorBrush FactLineBrush(RootSkillDividerColor);
	FactLineBrush.SetImageSize(FVector2D(RootSkillDetailSize.X, RootSkillDividerWidth));
	FactLine->SetBrush(FactLineBrush);
	Column->AddChildToVerticalBox(FactLine)->SetPadding(FMargin(0.0f, 0.0f, 0.0f, 12.0f));

	UTextBlock* RowName = nullptr;
	AddFact(*Column, RowName, RankText);
	RowName->SetText(LOCTEXT("Rank", "단계"));
	AddFact(*Column, BonusName, BonusText);
	NextRow = AddFact(*Column, RowName, NextText);
	RowName->SetText(LOCTEXT("NextRank", "다음 단계"));
	NextText->SetColorAndOpacity(FSlateColor(URootUIStyle::GetTitleColor()));
	TeaRow = AddFact(*Column, RowName, TeaText);
	RowName->SetText(LOCTEXT("Tea", "오늘 마신 차"));

	LearnButton = URootButton::Create(*WidgetTree, FText::GetEmpty(), 17, [this]() { LearnSelected(); });
	Column->AddChildToVerticalBox(LearnButton)->SetPadding(FMargin(0.0f, 18.0f, 0.0f, 0.0f));
}

UWidget* URootSkillWidget::AddFact(UVerticalBox& Column, UTextBlock*& OutName, UTextBlock*& OutValue)
{
	UHorizontalBox* Row = WidgetTree->ConstructWidget<UHorizontalBox>();
	OutName = CreateColoredText(*WidgetTree, FText::GetEmpty(), 16, RootSkillNoteColor);
	OutValue = URootUIStyle::CreateText(*WidgetTree, FText::GetEmpty(), 16);
	Row->AddChildToHorizontalBox(OutName)->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
	Row->AddChildToHorizontalBox(OutValue);
	Column.AddChildToVerticalBox(Row)->SetPadding(FMargin(0.0f, 5.0f));
	return Row;
}

void URootSkillWidget::CreateFooter(UCanvasPanel& Canvas)
{
	UHorizontalBox* Row = WidgetTree->ConstructWidget<UHorizontalBox>();
	PlaceAt(Canvas, *Row, FVector2D(0.0, RootSkillWindowSize.Y - RootSkillFootHeight), FVector2D(RootSkillWindowSize.X, RootSkillFootHeight));

	ExperienceText = CreateColoredText(*WidgetTree, FText::GetEmpty(), 15, RootSkillNoteColor);
	UHorizontalBoxSlot* ExperienceSlot = Row->AddChildToHorizontalBox(ExperienceText);
	ExperienceSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
	ExperienceSlot->SetVerticalAlignment(VAlign_Center);
	ExperienceSlot->SetPadding(FMargin(8.0f, 0.0f));

	const auto AddButton = [this, Row](URootButton* Button, float MinWidth)
	{
		USizeBox* ButtonBox = WidgetTree->ConstructWidget<USizeBox>();
		ButtonBox->SetMinDesiredWidth(MinWidth);
		ButtonBox->SetContent(Button);
		Row->AddChildToHorizontalBox(ButtonBox)->SetPadding(FMargin(14.0f, 0.0f, 0.0f, 0.0f));
	};
	ResetButton = URootButton::Create(*WidgetTree, FText::GetEmpty(), 17, [this]() { AskReset(); });
	AddButton(ResetButton, 290.0f);
	AddButton(URootButton::Create(*WidgetTree, LOCTEXT("Close", "닫기"), 17, [this]()
	{
		if (ARootPlayerController* PlayerController = GetOwningPlayer<ARootPlayerController>())
		{
			PlayerController->CloseModal();
		}
	}), 130.0f);
}

void URootSkillWidget::Select(int32 SkillIndex)
{
	if (SelectedIndex != SkillIndex)
	{
		URootUIMotion::Play(*DetailContent, ERootMotion::Fade);
	}
	SelectedIndex = SkillIndex;
	Refresh();
}

void URootSkillWidget::LearnSelected()
{
	URootSkillComponent* Skills = GetSkills();
	if (Skills && Nodes.IsValidIndex(SelectedIndex) && Skills->Learn(GetSkillInfos()[SelectedIndex].Skill))
	{
		URootUIMotion::Play(*Nodes[SelectedIndex].Icon, ERootMotion::Pop);
	}
}

void URootSkillWidget::AskReset()
{
	const URootSkillComponent* Skills = GetSkills();
	if (!Skills || !Skills->CanReset())
	{
		return;
	}

	Prompt->Ask(LOCTEXT("ResetTitle", "스킬을 초기화할까요?"),
		FText::Format(LOCTEXT("ResetDetail", "{0} 코인을 내고 찍은 포인트 {1}개를 모두 돌려받습니다.\n레벨과 경험치는 그대로입니다."),
			FText::AsNumber(Skills->GetResetCost()), FText::AsNumber(Skills->GetSpentPoints())),
		LOCTEXT("ResetConfirm", "초기화"), [this]()
		{
			if (URootSkillComponent* CurrentSkills = GetSkills())
			{
				CurrentSkills->Reset();
			}
		});
}

void URootSkillWidget::Refresh()
{
	const URootSkillComponent* Skills = GetSkills();
	if (!Skills)
	{
		return;
	}

	const FRootSkillState& State = Skills->GetState();
	LevelText->SetText(FText::AsNumber(State.Level));
	Machine->SetTeeth(HubGear, GetHubTeeth(State.Level));
	PointText->SetText(FText::AsNumber(State.SkillPoints));
	ExperienceText->SetText(FText::Format(LOCTEXT("Experience", "다음 레벨까지 경험치 {0}"),
		FText::AsNumber(Skills->GetRequiredExperience() - State.Experience)));

	const TArray<FRootSkillInfo>& Infos = GetSkillInfos();
	TArray<bool> LitBranches;
	LitBranches.Init(false, BranchPlates.Num());
	for (int32 Index = 0; Index < Nodes.Num(); ++Index)
	{
		const FSkillNode& Node = Nodes[Index];
		const int32 Rank = Skills->GetRank(Infos[Index].Skill);
		const bool bLearned = Rank > 0;
		const bool bSelected = Index == SelectedIndex;
		if (bLearned)
		{
			LitBranches[Infos[Index].Branch] = true;
		}
		Machine->SetVineLit(Node.VineIndex, bLearned);
		Machine->SetTeeth(Node.GearIndex, GetSkillTeeth(Rank));
		if (bSelected)
		{
			StyleNode(*Node.Button, bLearned ? SelectedLearnedFrame : SelectedDimFrame);
		}
		else
		{
			StyleNode(*Node.Button, bLearned ? LearnedFrame : DimFrame);
		}
		Node.Icon->SetColorAndOpacity(bLearned ? FLinearColor::White : RootSkillDimIconColor);
		Node.NameText->SetColorAndOpacity(FSlateColor(bLearned ? URootUIStyle::GetTextColor() : RootSkillNoteColor));
		Node.RankText->SetText(DescribeRank(Rank, Skills->GetMaxRank()));
	}
	for (int32 Index = 0; Index < BranchPlates.Num(); ++Index)
	{
		const bool bLit = LitBranches[Index];
		Machine->SetVineLit(Index, bLit);
		BranchPlates[Index]->SetBrush(MakeSkillBrush(bLit ? LitPlate : DimPlate, RootBranchPlateSize));
		BranchNames[Index]->SetColorAndOpacity(FSlateColor(bLit ? URootUIStyle::GetTextColor() : RootSkillNoteColor));
	}

	// 코인이 모자라도 값은 보여 주고 누르지만 못하게 함
	ResetButton->SetText(FText::Format(LOCTEXT("ResetWithCost", "초기화 ({0} 코인)"), FText::AsNumber(Skills->GetResetCost())));
	ResetButton->SetIsEnabled(Skills->CanReset());

	RefreshDetail(*Skills);
}

void URootSkillWidget::RefreshDetail(const URootSkillComponent& Skills)
{
	const TArray<FRootSkillInfo>& Infos = GetSkillInfos();
	const bool bSelected = Infos.IsValidIndex(SelectedIndex);
	DetailHint->SetVisibility(bSelected ? ESlateVisibility::Collapsed : ESlateVisibility::HitTestInvisible);
	DetailContent->SetVisibility(bSelected ? ESlateVisibility::SelfHitTestInvisible : ESlateVisibility::Collapsed);
	if (!bSelected)
	{
		return;
	}

	const FRootSkillInfo& Info = Infos[SelectedIndex];
	const int32 Rank = Skills.GetRank(Info.Skill);
	const int32 MaxRank = Skills.GetMaxRank();
	DetailMachine->SetTeeth(DetailGear, GetSkillTeeth(Rank));
	DetailFrame->SetBrush(MakeSkillBrush(Rank > 0 ? LearnedFrame : DimFrame, FVector2D(RootDetailNodeSize)));
	DetailIcon->SetBrush(MakeSkillBrush(SkillIcons[SelectedIndex], FVector2D(RootDetailIconSize)));
	DetailName->SetText(Info.Name);
	DetailBranch->SetText(FText::Format(LOCTEXT("Branch", "{0} 스킬"), GetSkillBranches()[Info.Branch].Name));
	DetailBody->SetText(Info.Description);
	RankText->SetText(DescribeRank(Rank, MaxRank));
	BonusName->SetText(Info.BonusName);
	BonusText->SetText(DescribeBonus(Skills.GetBonusAtRank(Info.Skill, Rank)));

	const bool bMaxed = Rank >= MaxRank;
	NextText->SetText(DescribeBonus(Skills.GetBonusAtRank(Info.Skill, Rank + 1)));

	// 차의 효과는 하루뿐이라 스킬의 효과와 나누어 보여 줌
	const float TeaBonus = Skills.GetBonus(Info.Skill) - Skills.GetBonusAtRank(Info.Skill, Rank);
	const bool bTea = TeaBonus > UE_KINDA_SMALL_NUMBER;
	TeaRow->SetVisibility(bTea ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);

	// 끝까지 올려도 아이콘과 제목이 움직이지 않게 자리는 남기고, 차가 있으면 그 줄이 대신 채움
	const ESlateVisibility MaxedVisibility = bTea ? ESlateVisibility::Collapsed : ESlateVisibility::Hidden;
	NextRow->SetVisibility(bMaxed ? MaxedVisibility : ESlateVisibility::HitTestInvisible);
	TeaText->SetText(DescribeBonus(TeaBonus));

	const bool bCanLearn = Skills.CanLearn(Info.Skill);
	if (bMaxed)
	{
		LearnButton->SetText(LOCTEXT("Maxed", "끝까지 올렸습니다"));
	}
	else
	{
		LearnButton->SetText(bCanLearn ? LOCTEXT("Learn", "올리기 (포인트 1)") : LOCTEXT("NoPoints", "포인트가 모자랍니다"));
	}
	LearnButton->SetSelected(bCanLearn);
	LearnButton->SetIsEnabled(bCanLearn);
}

#undef LOCTEXT_NAMESPACE
