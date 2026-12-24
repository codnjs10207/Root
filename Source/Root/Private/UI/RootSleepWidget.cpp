#include "UI/RootSleepWidget.h"

#include "Components/Image.h"
#include "Components/TextBlock.h"
#include "UI/RootUIStyle.h"

#define LOCTEXT_NAMESPACE "RootSleepWidget"

void URootSleepWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	if (DayText)
	{
		URootUIStyle::ApplyTitle(*DayText);
	}
}

void URootSleepWidget::SetDay(int32 Day)
{
	if (DayText)
	{
		DayText->SetText(FText::Format(LOCTEXT("Day", "Day {0}"), FText::AsNumber(Day)));
	}
}

void URootSleepWidget::UpdateTransition(float Opacity, float ElapsedTime)
{
	SetRenderOpacity(Opacity);

	if (GearImage)
	{
		GearImage->SetRenderTransformAngle(FMath::Fmod(ElapsedTime * GearDegreesPerSecond, 360.0f));
	}
}

#undef LOCTEXT_NAMESPACE
