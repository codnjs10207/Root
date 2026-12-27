#pragma once

#include "CoreMinimal.h"
#include "RootFestival.generated.h"

class ARootGameState;
class UWorld;

// 광장에서 정해진 날마다 돌아가며 열리는 축제. 순서대로 열림
UENUM(BlueprintType)
enum class ERootFestival : uint8
{
	None UMETA(DisplayName = "없음"),
	Lantern UMETA(DisplayName = "등불 축제"),
	Race UMETA(DisplayName = "태엽 경주"),
	Harvest UMETA(DisplayName = "수확 대회"),
	Ball UMETA(DisplayName = "별맞이 무도회")
};

namespace RootFestival
{
	// 축제와 축제 사이의 날 수
	constexpr int32 Interval = 28;

	// 며칠 전부터 배너와 포스터로 알리는지
	constexpr int32 NoticeDays = 7;

	// 축제 날 광장이 문을 여는 시각. 그 전에는 준비하느라 아무도 들이지 않음
	constexpr int32 OpeningHour = 9;

	// 그날 열리는 축제
	ROOT_API ERootFestival GetOn(int32 Day);

	// 다음 축제까지 남은 날. 축제 날이면 0
	ROOT_API int32 GetDaysLeft(int32 Day);

	// 오늘 열리거나 NoticeDays 안에 열리는 축제
	ROOT_API ERootFestival GetUpcoming(int32 Day);

	// 지금 열려 있는 축제
	ROOT_API ERootFestival GetCurrent(const UWorld* World);

	// 축제 날의 자정부터 OpeningHour까지 true
	ROOT_API bool IsPreparing(const UWorld* World);

	ROOT_API FText GetName(ERootFestival Festival);

	// 배너에 쓰는 한 줄 소개
	ROOT_API FText GetSlogan(ERootFestival Festival);

	// 축제 날 아침에 띄우는 알림. 축제가 없거나 아직 광장에 갈 수 없으면 빈 문구
	ROOT_API FText GetTodayNotice(const ARootGameState& GameState);
}
