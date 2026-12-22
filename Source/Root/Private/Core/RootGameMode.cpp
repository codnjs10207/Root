#include "Core/RootGameMode.h"

#include "Core/RootGameState.h"
#include "Core/RootPlayerState.h"
#include "Engine/Engine.h"
#include "Player/RootCharacter.h"
#include "Player/RootPlayerController.h"
#include "Weather/RootWeatherData.h"

ARootGameMode::ARootGameMode()
{
	DefaultPawnClass = ARootCharacter::StaticClass();
	PlayerControllerClass = ARootPlayerController::StaticClass();
	PlayerStateClass = ARootPlayerState::StaticClass();
	GameStateClass = ARootGameState::StaticClass();
}

void ARootGameMode::AdvanceDay()
{
	ARootGameState* RootGameState = GetGameState<ARootGameState>();
	if (!RootGameState)
	{
		return;
	}

	// 작물은 지난 날의 날씨로 자라야 하므로 날짜를 먼저 넘긴 뒤 날씨를 바꿈
	RootGameState->AdvanceDay();
	ApplyWeather(PickRandomWeather());
}

void ARootGameMode::CycleWeather()
{
	const ARootGameState* RootGameState = GetGameState<ARootGameState>();
	if (!RootGameState)
	{
		return;
	}

	// 맑음(INDEX_NONE) 다음은 0번, 마지막 날씨 다음은 다시 맑음
	const int32 NextIndex = WeatherPool.IndexOfByKey(RootGameState->GetCurrentWeather()) + 1;
	ApplyWeather(WeatherPool.IsValidIndex(NextIndex) ? WeatherPool[NextIndex].Get() : nullptr);
}

URootWeatherData* ARootGameMode::PickRandomWeather() const
{
	if (WeatherPool.IsEmpty() || FMath::FRand() < ClearDayChance)
	{
		return nullptr;
	}

	return WeatherPool[FMath::RandRange(0, WeatherPool.Num() - 1)];
}

void ARootGameMode::ApplyWeather(URootWeatherData* NewWeather)
{
	ARootGameState* RootGameState = GetGameState<ARootGameState>();
	if (!RootGameState)
	{
		return;
	}

	RootGameState->SetWeather(NewWeather);

	// 날씨 UI를 만들기 전까지 쓰는 화면 표시
	if (GEngine)
	{
		const FString WeatherName = NewWeather ? NewWeather->DisplayName.ToString() : FString(TEXT("맑음"));
		GEngine->AddOnScreenDebugMessage(INDEX_NONE, 8.0f, FColor::Yellow,
			FString::Printf(TEXT("Day %d - %s"), RootGameState->GetCurrentDay(), *WeatherName));
	}
}
