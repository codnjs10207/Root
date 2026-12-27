#include "UI/RootPhotoSkyWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/Overlay.h"
#include "Components/OverlaySlot.h"
#include "Components/ProgressBar.h"
#include "Components/SizeBox.h"
#include "Components/Slider.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Core/RootGameMode.h"
#include "Core/RootGameState.h"
#include "Engine/World.h"
#include "Quest/RootQuestComponent.h"
#include "UI/RootButton.h"
#include "UI/RootUIStyle.h"
#include "Weather/RootWeatherData.h"

#define LOCTEXT_NAMESPACE "RootPhotoSkyWidget"

namespace
{
	constexpr float RootSkyPanelWidth = 1180.0f;
	constexpr float RootSkyNameWidth = 76.0f;
	constexpr float RootSkyTimeWidth = 90.0f;
	constexpr float RootSkySliderHeight = 34.0f;

	// 막대를 끌 때 하늘을 새로 계산하는 간격(분)
	constexpr int32 RootSkyMinuteStep = 5;
	constexpr int32 RootLastMinute = static_cast<int32>(ARootGameState::MinutesPerDay) - RootSkyMinuteStep;
}

void URootPhotoSkyWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	FindWeathers();
	UVerticalBox* Column = WidgetTree->ConstructWidget<UVerticalBox>();
	Column->AddChildToVerticalBox(CreateWeatherRow());
	Column->AddChildToVerticalBox(CreateTimeRow())->SetPadding(FMargin(0.0f, 10.0f, 0.0f, 0.0f));
	USizeBox* ColumnBox = WidgetTree->ConstructWidget<USizeBox>();
	ColumnBox->SetMinDesiredWidth(RootSkyPanelWidth);
	ColumnBox->SetContent(Column);
	UBorder* Panel = WidgetTree->ConstructWidget<UBorder>();
	Panel->SetContent(ColumnBox);
	URootUIStyle::ApplyPlate(*Panel);
	WidgetTree->RootWidget = Panel;
	SelectNow();
}

void URootPhotoSkyWidget::FindWeathers()
{
	Weathers.Add(nullptr);
	const ARootGameMode* RootGameMode = GetWorld()->GetAuthGameMode<ARootGameMode>();
	const ARootGameState* RootGameState = GetWorld()->GetGameState<ARootGameState>();
	if (!RootGameMode || !RootGameState)
	{
		return;
	}

	for (URootWeatherData* Weather : RootGameMode->GetWeatherPool())
	{
		if (Weather)
		{
			Weathers.AddUnique(Weather);
		}
	}

	// 오늘이 그 날씨이면 이미 보고 있는 것이므로 넣음
	URootWeatherData* Keeper = RootGameMode->GetKeeperWeather();
	if (Keeper && (RootGameState->GetCurrentWeather() == Keeper
		|| RootGameState->GetQuests()->HasRecord(ERootQuestGoal::SeeSecret, RootSecret::Aurora)))
	{
		Weathers.AddUnique(Keeper);
	}
}

void URootPhotoSkyWidget::AddRow(UHorizontalBox& Row, const FText& Name)
{
	UTextBlock* NameText = URootUIStyle::CreateText(*WidgetTree, Name, 18);
	NameText->SetColorAndOpacity(FSlateColor(URootUIStyle::GetTitleColor()));
	USizeBox* NameBox = WidgetTree->ConstructWidget<USizeBox>();
	NameBox->SetMinDesiredWidth(RootSkyNameWidth);
	NameBox->SetContent(NameText);
	UHorizontalBoxSlot* NameSlot = Row.AddChildToHorizontalBox(NameBox);
	NameSlot->SetVerticalAlignment(VAlign_Center);
	NameSlot->SetPadding(FMargin(0.0f, 0.0f, 12.0f, 0.0f));
}

UWidget* URootPhotoSkyWidget::CreateWeatherRow()
{
	UHorizontalBox* Row = WidgetTree->ConstructWidget<UHorizontalBox>();
	AddRow(*Row, LOCTEXT("Weather", "날씨"));
	for (int32 Index = 0; Index < Weathers.Num(); ++Index)
	{
		const FText Name = Weathers[Index] ? Weathers[Index]->DisplayName : LOCTEXT("Clear", "맑음");
		URootButton* Button = URootButton::Create(*WidgetTree, Name, 17, [this, Index]() { SelectWeather(Index); });
		UHorizontalBoxSlot* ButtonSlot = Row->AddChildToHorizontalBox(Button);

		// 영어처럼 이름의 길이가 제각각이어도 넘치지 않게 글의 폭만큼 나눠 가짐
		const TSharedRef<SWidget> SlateButton = Button->TakeWidget();
		SlateButton->SlatePrepass();
		FSlateChildSize ButtonSize(ESlateSizeRule::Fill);
		ButtonSize.Value = SlateButton->GetDesiredSize().X;
		ButtonSlot->SetSize(ButtonSize);
		ButtonSlot->SetPadding(FMargin(Index > 0 ? 10.0f : 0.0f, 0.0f, 0.0f, 0.0f));
		WeatherButtons.Add(Button);
	}
	return Row;
}

UWidget* URootPhotoSkyWidget::CreateTimeRow()
{
	UHorizontalBox* Row = WidgetTree->ConstructWidget<UHorizontalBox>();
	AddRow(*Row, LOCTEXT("Time", "시간"));

	TimeSlider = WidgetTree->ConstructWidget<USlider>();
	URootUIStyle::ApplySlider(*TimeSlider);
	TimeSlider->OnValueChanged.AddDynamic(this, &URootPhotoSkyWidget::HandleTimeChanged);

	// 슬라이더 뒤에서 채워지는 막대
	TimeBar = WidgetTree->ConstructWidget<UProgressBar>();
	URootUIStyle::ApplyProgressBar(*TimeBar);
	UOverlay* Layers = WidgetTree->ConstructWidget<UOverlay>();
	UOverlaySlot* BarSlot = Layers->AddChildToOverlay(TimeBar);
	BarSlot->SetHorizontalAlignment(HAlign_Fill);
	BarSlot->SetVerticalAlignment(VAlign_Fill);
	BarSlot->SetPadding(FMargin(0.0f, 6.0f));
	UOverlaySlot* SliderSlot = Layers->AddChildToOverlay(TimeSlider);
	SliderSlot->SetHorizontalAlignment(HAlign_Fill);
	SliderSlot->SetVerticalAlignment(VAlign_Fill);
	USizeBox* SliderBox = WidgetTree->ConstructWidget<USizeBox>();
	SliderBox->SetHeightOverride(RootSkySliderHeight);
	SliderBox->SetContent(Layers);
	UHorizontalBoxSlot* SliderBoxSlot = Row->AddChildToHorizontalBox(SliderBox);
	SliderBoxSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
	SliderBoxSlot->SetVerticalAlignment(VAlign_Center);

	TimeText = URootUIStyle::CreateText(*WidgetTree, FText::GetEmpty(), 20);
	TimeText->SetJustification(ETextJustify::Center);
	USizeBox* TimeBox = WidgetTree->ConstructWidget<USizeBox>();
	TimeBox->SetMinDesiredWidth(RootSkyTimeWidth);
	TimeBox->SetContent(TimeText);
	Row->AddChildToHorizontalBox(TimeBox)->SetVerticalAlignment(VAlign_Center);

	Row->AddChildToHorizontalBox(URootButton::Create(*WidgetTree, LOCTEXT("Now", "지금 하늘로"), 17, [this]()
	{
		SelectNow();
		NotifyChanged();
	}))->SetVerticalAlignment(VAlign_Center);
	UHorizontalBoxSlot* HintSlot = Row->AddChildToHorizontalBox(
		URootUIStyle::CreateText(*WidgetTree, LOCTEXT("Hint", "사진에서만 바뀌어요"), 15));
	HintSlot->SetVerticalAlignment(VAlign_Center);
	HintSlot->SetPadding(FMargin(14.0f, 0.0f, 0.0f, 0.0f));
	return Row;
}

void URootPhotoSkyWidget::SelectWeather(int32 Index)
{
	WeatherIndex = Index;
	UpdateControls();
	NotifyChanged();
}

void URootPhotoSkyWidget::SelectMinute(int32 NewMinute)
{
	if (NewMinute != Minute)
	{
		Minute = NewMinute;
		UpdateControls();
		NotifyChanged();
	}
}

void URootPhotoSkyWidget::SelectNow()
{
	if (const ARootGameState* RootGameState = GetWorld()->GetGameState<ARootGameState>())
	{
		WeatherIndex = FMath::Max(Weathers.IndexOfByKey(RootGameState->GetCurrentWeather()), 0);
		Minute = FMath::FloorToInt32(RootGameState->GetMinuteOfDay());
	}
	UpdateControls();
}

void URootPhotoSkyWidget::UpdateControls()
{
	for (int32 Index = 0; Index < WeatherButtons.Num(); ++Index)
	{
		WeatherButtons[Index]->SetSelected(Index == WeatherIndex);
	}

	const float Portion = FMath::Clamp(static_cast<float>(Minute) / RootLastMinute, 0.0f, 1.0f);
	TimeBar->SetPercent(Portion);
	TimeText->SetText(FText::FromString(FString::Printf(TEXT("%02d:%02d"), Minute / 60, Minute % 60)));

	// 끄는 중에 손잡이를 되밀지 않도록 다른 데서 바뀌었을 때만 옮김
	if (FMath::RoundToInt32(TimeSlider->GetValue() * RootLastMinute / RootSkyMinuteStep) != Minute / RootSkyMinuteStep)
	{
		TimeSlider->SetValue(Portion);
	}
}

void URootPhotoSkyWidget::NotifyChanged()
{
	if (OnChanged)
	{
		OnChanged(Minute, Weathers[WeatherIndex]);
	}
}

void URootPhotoSkyWidget::HandleTimeChanged(float Value)
{
	SelectMinute(FMath::RoundToInt32(Value * RootLastMinute / RootSkyMinuteStep) * RootSkyMinuteStep);
}

#undef LOCTEXT_NAMESPACE
