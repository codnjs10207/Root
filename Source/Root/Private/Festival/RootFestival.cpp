#include "Festival/RootFestival.h"

#include "Core/RootGameState.h"
#include "Engine/World.h"

#define LOCTEXT_NAMESPACE "RootFestival"

namespace
{
	constexpr int32 RootFestivalCount = static_cast<int32>(ERootFestival::Ball);
}

ERootFestival RootFestival::GetOn(int32 Day)
{
	if (Day <= 0 || Day % Interval != 0)
	{
		return ERootFestival::None;
	}
	return static_cast<ERootFestival>((Day / Interval - 1) % RootFestivalCount + 1);
}

int32 RootFestival::GetDaysLeft(int32 Day)
{
	return (Interval - Day % Interval) % Interval;
}

ERootFestival RootFestival::GetUpcoming(int32 Day)
{
	const int32 DaysLeft = GetDaysLeft(Day);
	return DaysLeft <= NoticeDays ? GetOn(Day + DaysLeft) : ERootFestival::None;
}

ERootFestival RootFestival::GetCurrent(const UWorld* World)
{
	const ARootGameState* RootGameState = World ? World->GetGameState<ARootGameState>() : nullptr;
	return RootGameState ? GetOn(RootGameState->GetCurrentDay()) : ERootFestival::None;
}

bool RootFestival::IsPreparing(const UWorld* World)
{
	return GetCurrent(World) != ERootFestival::None
		&& World->GetGameState<ARootGameState>()->GetMinuteOfDay() < OpeningHour * 60.0f;
}

FText RootFestival::GetName(ERootFestival Festival)
{
	switch (Festival)
	{
	case ERootFestival::Lantern:
		return LOCTEXT("Lantern", "등불 축제");
	case ERootFestival::Race:
		return LOCTEXT("Race", "태엽 경주");
	case ERootFestival::Harvest:
		return LOCTEXT("Harvest", "수확 대회");
	case ERootFestival::Ball:
		return LOCTEXT("Ball", "별맞이 무도회");
	default:
		return FText::GetEmpty();
	}
}

FText RootFestival::GetSlogan(ERootFestival Festival)
{
	switch (Festival)
	{
	case ERootFestival::Lantern:
		return LOCTEXT("LanternSlogan", "소원 하나를 하늘로");
	case ERootFestival::Race:
		return LOCTEXT("RaceSlogan", "감고, 놓고, 달려라!");
	case ERootFestival::Harvest:
		return LOCTEXT("HarvestSlogan", "가장 잘 키운 작물은?");
	case ERootFestival::Ball:
		return LOCTEXT("BallSlogan", "별이 제일 가까운 밤");
	default:
		return FText::GetEmpty();
	}
}

FText RootFestival::GetTodayNotice(const ARootGameState& GameState)
{
	const ERootFestival Festival = GetOn(GameState.GetCurrentDay());
	if (Festival == ERootFestival::None || GameState.GetSkyshipStage() <= 0)
	{
		return FText::GetEmpty();
	}
	if (GameState.GetMinuteOfDay() < OpeningHour * 60.0f)
	{
		return FText::Format(LOCTEXT("MorningNotice", "오늘 {0}시부터 광장에서 {1}|hpp(이,가) 열립니다"),
			FText::AsNumber(OpeningHour), GetName(Festival));
	}
	return FText::Format(LOCTEXT("TodayNotice", "오늘은 광장에서 {0}|hpp(이,가) 열립니다"), GetName(Festival));
}

#undef LOCTEXT_NAMESPACE
