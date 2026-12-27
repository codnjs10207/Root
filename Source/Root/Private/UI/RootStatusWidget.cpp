#include "UI/RootStatusWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Combat/RootHealthComponent.h"
#include "Components/Border.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/Image.h"
#include "Components/Overlay.h"
#include "Components/OverlaySlot.h"
#include "Components/ProgressBar.h"
#include "Components/ScaleBox.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Core/RootGameState.h"
#include "Core/RootPlayerState.h"
#include "DayCycle/RootBatteryComponent.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "Pet/RootPet.h"
#include "Player/RootCharacter.h"
#include "UI/RootUIMotion.h"
#include "UI/RootUIStyle.h"
#include "UObject/ConstructorHelpers.h"
#include "Weather/RootWeatherData.h"

#define LOCTEXT_NAMESPACE "RootStatusWidget"

namespace
{
	constexpr double RootClockSize = 150.0;

	// 톱니 테두리의 안쪽에서 하늘이 보이는 폭
	constexpr double RootClockSkySize = 126.0;

	// 해가 언덕 위로 다니도록 도는 중심을 시계의 가운데보다 조금 내림
	constexpr double RootClockOrbitDrop = 6.0;

	// 판의 왼쪽은 시계 뒤로 숨음
	constexpr double RootStatusPlateLeft = 66.0;
	const FMargin RootStatusPlatePadding(94.0f, 10.0f, 16.0f, 12.0f);
	constexpr float RootStatusContentWidth = 206.0f;
	constexpr float RootStatusRowGap = 3.0f;
	constexpr float RootWeatherIconSize = 25.0f;
	constexpr float RootBarIconSize = 20.0f;
	constexpr float RootBarHeight = 20.0f;

	const FLinearColor RootHealthBarColor = FLinearColor::FromSRGBColor(FColor(226, 92, 88));
	const FLinearColor RootBatteryBarColor = FLinearColor::FromSRGBColor(FColor(244, 206, 74));

	constexpr double RootPetRowTop = 160.0;
	constexpr float RootPetCellWidth = 86.0f;
	constexpr float RootPetFrameSize = 70.0f;
	constexpr float RootPetIconSize = 54.0f;

	// 노을이 가장 짙은 때와, 노을과 낮이 바뀌는 데 걸리는 시간(분). 해 뜨는 때와 지는 때를 기준으로 함
	constexpr float RootDuskDelay = 30.0f;
	constexpr float RootDuskWidth = 110.0f;
	constexpr float RootDaylightDelay = 20.0f;
	constexpr float RootDaylightWidth = 130.0f;
	constexpr float RootMinutesPerDay = 1440.0f;

	UWidget& ShrinkToFit(UWidgetTree& WidgetTree, UWidget& Content)
	{
		UScaleBox* Box = WidgetTree.ConstructWidget<UScaleBox>();
		Box->SetStretch(EStretch::ScaleToFit);
		Box->SetStretchDirection(EStretchDirection::DownOnly);
		Box->SetContent(&Content);
		return *Box;
	}

	void AddShadow(UTextBlock& Text)
	{
		Text.SetShadowOffset(FVector2D(1.5, 1.5));
		Text.SetShadowColorAndOpacity(FLinearColor(0.0f, 0.0f, 0.0f, 0.85f));
	}
}

URootStatusWidget::URootStatusWidget(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	static ConstructorHelpers::FObjectFinder<UTexture2D> FrameFinder(TEXT("/Game/Root/Art/UI/T_UI_ClockFrame"));
	static ConstructorHelpers::FObjectFinder<UTexture2D> NightFinder(TEXT("/Game/Root/Art/UI/T_UI_SkyNight"));
	static ConstructorHelpers::FObjectFinder<UTexture2D> DayFinder(TEXT("/Game/Root/Art/UI/T_UI_SkyDay"));
	static ConstructorHelpers::FObjectFinder<UTexture2D> DuskFinder(TEXT("/Game/Root/Art/UI/T_UI_SkyDusk"));
	static ConstructorHelpers::FObjectFinder<UTexture2D> OrbitFinder(TEXT("/Game/Root/Art/UI/T_UI_SkyOrbit"));
	static ConstructorHelpers::FObjectFinder<UTexture2D> LandFinder(TEXT("/Game/Root/Art/UI/T_UI_SkyLand"));
	static ConstructorHelpers::FObjectFinder<UTexture2D> ClearFinder(TEXT("/Game/Root/Art/Icons/T_Icon_WeatherClear"));
	static ConstructorHelpers::FObjectFinder<UTexture2D> HealthFinder(TEXT("/Game/Root/Art/UI/T_UI_HudHealth"));
	static ConstructorHelpers::FObjectFinder<UTexture2D> BatteryFinder(TEXT("/Game/Root/Art/UI/T_UI_HudBattery"));
	static ConstructorHelpers::FObjectFinder<UTexture2D> PortraitFinder(TEXT("/Game/Root/Art/UI/T_UI_Portrait"));
	static ConstructorHelpers::FObjectFinder<UTexture2D> EmptyPortraitFinder(TEXT("/Game/Root/Art/UI/T_UI_PortraitEmpty"));
	FrameTexture = FrameFinder.Object;
	NightTexture = NightFinder.Object;
	DayTexture = DayFinder.Object;
	DuskTexture = DuskFinder.Object;
	OrbitTexture = OrbitFinder.Object;
	LandTexture = LandFinder.Object;
	ClearTexture = ClearFinder.Object;
	HealthTexture = HealthFinder.Object;
	BatteryTexture = BatteryFinder.Object;
	PortraitTexture = PortraitFinder.Object;
	EmptyPortraitTexture = EmptyPortraitFinder.Object;
}

void URootStatusWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	UCanvasPanel* Canvas = WidgetTree->ConstructWidget<UCanvasPanel>();
	WidgetTree->RootWidget = Canvas;
	SetVisibility(ESlateVisibility::HitTestInvisible);

	CreatePlate(*Canvas);
	CreateClock(*Canvas);
	CreatePets(*Canvas);
	SetWeather(nullptr);
}

void URootStatusWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	UpdateClock();
	UpdateBars();
	UpdatePets();
}

void URootStatusWidget::SetWeather(const URootWeatherData* Weather)
{
	WeatherText->SetText(Weather ? Weather->DisplayName : LOCTEXT("Clear", "맑음"));

	UTexture2D* Texture = Weather && Weather->Icon ? Weather->Icon.Get() : ClearTexture.Get();
	if (Texture)
	{
		WeatherIcon->SetBrushFromTexture(Texture);
		URootUIStyle::SetImageSize(*WeatherIcon, FVector2D(RootWeatherIconSize));
	}
}

void URootStatusWidget::CreatePlate(UCanvasPanel& Canvas)
{
	UVerticalBox* Rows = WidgetTree->ConstructWidget<UVerticalBox>();

	DayText = URootUIStyle::CreateText(*WidgetTree, FText::GetEmpty(), 24);
	URootUIStyle::ApplyTitle(*DayText);
	TimeText = URootUIStyle::CreateText(*WidgetTree, FText::GetEmpty(), 21);
	UHorizontalBox* DayRow = WidgetTree->ConstructWidget<UHorizontalBox>();
	UHorizontalBoxSlot* DaySlot = DayRow->AddChildToHorizontalBox(DayText);
	DaySlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
	DaySlot->SetVerticalAlignment(VAlign_Center);
	DayRow->AddChildToHorizontalBox(TimeText)->SetVerticalAlignment(VAlign_Center);
	Rows->AddChildToVerticalBox(DayRow);

	WeatherIcon = URootUIStyle::CreateImage(*WidgetTree, ClearTexture, RootWeatherIconSize);
	WeatherText = URootUIStyle::CreateText(*WidgetTree, FText::GetEmpty(), 15);
	UHorizontalBox* WeatherRow = WidgetTree->ConstructWidget<UHorizontalBox>();
	UHorizontalBoxSlot* IconSlot = WeatherRow->AddChildToHorizontalBox(WeatherIcon);
	IconSlot->SetVerticalAlignment(VAlign_Center);
	IconSlot->SetPadding(FMargin(0.0f, 0.0f, 6.0f, 0.0f));
	UHorizontalBoxSlot* TextSlot = WeatherRow->AddChildToHorizontalBox(&ShrinkToFit(*WidgetTree, *WeatherText));
	TextSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
	TextSlot->SetHorizontalAlignment(HAlign_Left);
	TextSlot->SetVerticalAlignment(VAlign_Center);
	Rows->AddChildToVerticalBox(WeatherRow);

	Rows->AddChildToVerticalBox(&CreateBar(HealthTexture, RootHealthBarColor, HealthBar))
		->SetPadding(FMargin(0.0f, RootStatusRowGap, 0.0f, 0.0f));
	Rows->AddChildToVerticalBox(&CreateBar(BatteryTexture, RootBatteryBarColor, BatteryBar))
		->SetPadding(FMargin(0.0f, RootStatusRowGap, 0.0f, 0.0f));

	USizeBox* Content = WidgetTree->ConstructWidget<USizeBox>();
	Content->SetWidthOverride(RootStatusContentWidth);
	Content->SetContent(Rows);
	UBorder* Plate = WidgetTree->ConstructWidget<UBorder>();
	URootUIStyle::ApplyPlate(*Plate);
	Plate->SetPadding(RootStatusPlatePadding);
	Plate->SetContent(Content);

	// 글의 높이가 달라져도 시계와 나란하도록 시계의 가운데에 맞춤
	UCanvasPanelSlot* PlateSlot = Canvas.AddChildToCanvas(Plate);
	PlateSlot->SetAutoSize(true);
	PlateSlot->SetAlignment(FVector2D(0.0, 0.5));
	PlateSlot->SetPosition(FVector2D(RootStatusPlateLeft, RootClockSize * 0.5));
}

void URootStatusWidget::CreateClock(UCanvasPanel& Canvas)
{
	const auto AddLayer = [this, &Canvas](UTexture2D* Texture, double Size, double Drop = 0.0)
	{
		UImage* Layer = URootUIStyle::CreateImage(*WidgetTree, Texture, static_cast<float>(Size));
		UCanvasPanelSlot* LayerSlot = Canvas.AddChildToCanvas(Layer);
		LayerSlot->SetAlignment(FVector2D(0.5, 0.5));
		LayerSlot->SetPosition(FVector2D(RootClockSize * 0.5, RootClockSize * 0.5 + Drop));
		LayerSlot->SetSize(FVector2D(Size));
		return Layer;
	};
	AddLayer(NightTexture, RootClockSkySize);
	DaySky = AddLayer(DayTexture, RootClockSkySize);
	DuskSky = AddLayer(DuskTexture, RootClockSkySize);
	Orbit = AddLayer(OrbitTexture, RootClockSkySize, RootClockOrbitDrop);
	AddLayer(LandTexture, RootClockSkySize);
	AddLayer(FrameTexture, RootClockSize);
}

void URootStatusWidget::CreatePets(UCanvasPanel& Canvas)
{
	PetRow = WidgetTree->ConstructWidget<UHorizontalBox>();
	for (int32 Index = 0; Index < ARootPet::MaxFollowing; ++Index)
	{
		UImage* Frame = URootUIStyle::CreateImage(*WidgetTree, EmptyPortraitTexture, RootPetFrameSize);
		UImage* Icon = URootUIStyle::CreateImage(*WidgetTree, nullptr, RootPetIconSize);
		UOverlay* Portrait = WidgetTree->ConstructWidget<UOverlay>();
		Portrait->AddChildToOverlay(Frame);
		UOverlaySlot* IconSlot = Portrait->AddChildToOverlay(Icon);
		IconSlot->SetHorizontalAlignment(HAlign_Center);
		IconSlot->SetVerticalAlignment(VAlign_Center);

		UTextBlock* Name = URootUIStyle::CreateText(*WidgetTree, FText::GetEmpty(), 13);
		AddShadow(*Name);

		UVerticalBox* Column = WidgetTree->ConstructWidget<UVerticalBox>();
		Column->AddChildToVerticalBox(Portrait)->SetHorizontalAlignment(HAlign_Center);
		UVerticalBoxSlot* NameSlot = Column->AddChildToVerticalBox(&ShrinkToFit(*WidgetTree, *Name));
		NameSlot->SetHorizontalAlignment(HAlign_Center);
		NameSlot->SetPadding(FMargin(2.0f, 3.0f, 2.0f, 0.0f));

		USizeBox* Cell = WidgetTree->ConstructWidget<USizeBox>();
		Cell->SetWidthOverride(RootPetCellWidth);
		Cell->SetContent(Column);
		PetRow->AddChildToHorizontalBox(Cell);

		PetFrames.Add(Frame);
		PetIcons.Add(Icon);
		PetNames.Add(Name);
	}
	PetRow->SetVisibility(ESlateVisibility::Collapsed);

	UCanvasPanelSlot* RowSlot = Canvas.AddChildToCanvas(PetRow);
	RowSlot->SetAutoSize(true);
	RowSlot->SetPosition(FVector2D(0.0, RootPetRowTop));
}

UWidget& URootStatusWidget::CreateBar(UTexture2D* Icon, const FLinearColor& Color, TObjectPtr<UProgressBar>& OutBar) const
{
	OutBar = WidgetTree->ConstructWidget<UProgressBar>();
	URootUIStyle::ApplyProgressBar(*OutBar);
	OutBar->SetFillColorAndOpacity(Color);
	USizeBox* BarBox = WidgetTree->ConstructWidget<USizeBox>();
	BarBox->SetHeightOverride(RootBarHeight);
	BarBox->SetContent(OutBar);

	UHorizontalBox* Row = WidgetTree->ConstructWidget<UHorizontalBox>();
	UHorizontalBoxSlot* IconSlot = Row->AddChildToHorizontalBox(URootUIStyle::CreateImage(*WidgetTree, Icon, RootBarIconSize));
	IconSlot->SetVerticalAlignment(VAlign_Center);
	IconSlot->SetPadding(FMargin(2.0f, 0.0f, 7.0f, 0.0f));
	UHorizontalBoxSlot* BarSlot = Row->AddChildToHorizontalBox(BarBox);
	BarSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
	BarSlot->SetVerticalAlignment(VAlign_Center);
	return *Row;
}

void URootStatusWidget::UpdateClock()
{
	const UWorld* World = GetWorld();
	const ARootGameState* RootGameState = World ? World->GetGameState<ARootGameState>() : nullptr;
	if (!RootGameState)
	{
		return;
	}

	const int32 Day = RootGameState->GetCurrentDay();
	const int32 Minute = FMath::FloorToInt32(RootGameState->GetMinuteOfDay());
	if (Day == ShownDay && Minute == ShownMinute)
	{
		return;
	}

	ShownDay = Day;
	ShownMinute = Minute;
	DayText->SetText(FText::Format(LOCTEXT("Day", "Day {0}"), FText::AsNumber(Day)));
	TimeText->SetText(FText::FromString(FString::Printf(TEXT("%02d:%02d"), Minute / 60, Minute % 60)));
	UpdateSky(static_cast<float>(Minute), RootGameState->GetSunriseMinute(), RootGameState->GetSunsetMinute());
}

void URootStatusWidget::UpdateSky(float Minute, float Sunrise, float Sunset)
{
	// 해가 떠 있는 동안 왼쪽 끝에서 위를 지나 오른쪽 끝까지, 밤에는 아래로 나머지 반 바퀴를 돎
	const float DayLength = FMath::Max(Sunset - Sunrise, 1.0f);
	const float NightLength = FMath::Max(RootMinutesPerDay - DayLength, 1.0f);
	const bool bSunUp = Minute >= Sunrise && Minute < Sunset;
	const float NightMinute = Minute >= Sunset ? Minute - Sunset : Minute + RootMinutesPerDay - Sunset;
	Orbit->SetRenderTransformAngle(bSunUp
		? (Minute - Sunrise) / DayLength * 180.0f - 90.0f
		: NightMinute / NightLength * 180.0f + 90.0f);

	const float Morning = (Minute - Sunrise - RootDaylightDelay) / RootDaylightWidth;
	const float Evening = (Sunset - RootDaylightDelay - Minute) / RootDaylightWidth;
	DaySky->SetRenderOpacity(FMath::Clamp(FMath::Min(Morning, Evening), 0.0f, 1.0f));

	const float DuskDistance = FMath::Min(FMath::Abs(Minute - Sunrise - RootDuskDelay), FMath::Abs(Minute - Sunset + RootDuskDelay));
	DuskSky->SetRenderOpacity(FMath::Clamp(1.0f - DuskDistance / RootDuskWidth, 0.0f, 1.0f));
}

void URootStatusWidget::UpdateBars()
{
	if (const ARootPlayerState* RootPlayerState = GetOwningPlayerState<ARootPlayerState>())
	{
		BatteryBar->SetPercent(RootPlayerState->GetBattery()->GetChargeRatio());
	}
	if (const ARootCharacter* RootCharacter = Cast<ARootCharacter>(GetOwningPlayerPawn()))
	{
		HealthBar->SetPercent(RootCharacter->GetHealth()->GetHealthRatio());
	}
}

void URootStatusWidget::UpdatePets()
{
	// 데리고 다니는 펫이 없으면 빈 액자도 보이지 않음
	const TArray<ARootPet*> Pets = ARootPet::GetFollowing(GetWorld());
	URootUIMotion::Show(*PetRow, !Pets.IsEmpty());
	if (Pets.IsEmpty())
	{
		return;
	}

	for (int32 Index = 0; Index < PetFrames.Num(); ++Index)
	{
		const ARootPet* Pet = Pets.IsValidIndex(Index) ? Pets[Index] : nullptr;
		const FText Name = Pet ? Pet->GetPetName() : FText::GetEmpty();
		if (!PetNames[Index]->GetText().EqualTo(Name))
		{
			PetNames[Index]->SetText(Name);
		}

		UTexture2D* FrameImage = Pet ? PortraitTexture : EmptyPortraitTexture;
		if (FrameImage && PetFrames[Index]->GetBrush().GetResourceObject() != FrameImage)
		{
			PetFrames[Index]->SetBrushFromTexture(FrameImage);
			URootUIStyle::SetImageSize(*PetFrames[Index], FVector2D(RootPetFrameSize));
			URootUIMotion::Play(*PetFrames[Index], ERootMotion::Pop);
		}

		UTexture2D* IconImage = Pet ? Pet->GetIcon() : nullptr;
		if (IconImage && PetIcons[Index]->GetBrush().GetResourceObject() != IconImage)
		{
			PetIcons[Index]->SetBrushFromTexture(IconImage);
			URootUIStyle::SetImageSize(*PetIcons[Index], FVector2D(RootPetIconSize));
			URootUIMotion::Play(*PetIcons[Index], ERootMotion::Pop);
		}
		PetIcons[Index]->SetVisibility(IconImage ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Hidden);
	}
}

#undef LOCTEXT_NAMESPACE
