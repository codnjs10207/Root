#include "Core/RootGameMode.h"

#include "Combat/RootHealthComponent.h"
#include "Core/RootGameState.h"
#include "Core/RootPlayerState.h"
#include "Dungeon/RootPowerLine.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Player/RootCharacter.h"
#include "Player/RootPlayerController.h"
#include "Quest/RootQuestComponent.h"
#include "Save/RootSaveSubsystem.h"
#include "Weather/RootWeatherData.h"

#define LOCTEXT_NAMESPACE "RootGameMode"

ARootGameMode::ARootGameMode()
{
	DefaultPawnClass = ARootCharacter::StaticClass();
	PlayerControllerClass = ARootPlayerController::StaticClass();
	PlayerStateClass = ARootPlayerState::StaticClass();
	GameStateClass = ARootGameState::StaticClass();
}

void ARootGameMode::InitGameState()
{
	Super::InitGameState();

	if (const ARootGameState* RootGameState = GetGameState<ARootGameState>())
	{
		RootGameState->GetQuests()->SetQuests(MainQuests);
	}
}

void ARootGameMode::StartPlay()
{
	Super::StartPlay();

	const bool bLoaded = GetWorld()->GetSubsystem<URootSaveSubsystem>()->LoadProgress();
	if (const ARootGameState* RootGameState = GetGameState<ARootGameState>())
	{
		RootGameState->GetQuests()->Start();
	}
	if (bLoaded)
	{
		return;
	}

	for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
	{
		if (ARootPlayerController* PlayerController = Cast<ARootPlayerController>(It->Get()))
		{
			PlayerController->ShowPrologue();
		}
	}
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

void ARootGameMode::ReturnToBase(AController* Player)
{
	APawn* PlayerPawn = Player ? Player->GetPawn() : nullptr;
	const AActor* Start = Player ? FindPlayerStart(Player) : nullptr;
	if (!PlayerPawn || !Start)
	{
		return;
	}

	PlayerPawn->TeleportTo(Start->GetActorLocation(), Start->GetActorRotation());
	Player->SetControlRotation(Start->GetActorRotation());
}

void ARootGameMode::HandlePlayerDefeated(AController* Player)
{
	ARootCharacter* RootCharacter = Player ? Cast<ARootCharacter>(Player->GetPawn()) : nullptr;
	ARootPlayerState* RootPlayerState = Player ? Player->GetPlayerState<ARootPlayerState>() : nullptr;
	if (!RootCharacter || !RootPlayerState)
	{
		return;
	}

	const int32 LostCoins = FMath::FloorToInt32(RootPlayerState->GetCoins() * DefeatCoinLossRatio);
	RootPlayerState->SpendCoins(LostCoins);

	ReturnToBase(Player);
	RootCharacter->GetHealth()->RestoreFull();
	ARootPlayerController::ShowMessageTo(RootCharacter,
		FText::Format(LOCTEXT("Defeated", "재부팅했습니다. {0} 코인을 잃었습니다"), FText::AsNumber(LostCoins)));
}

void ARootGameMode::RestorePower(FName PowerId)
{
	ARootGameState* RootGameState = GetGameState<ARootGameState>();
	if (!RootGameState || !RootGameState->RestorePower(PowerId))
	{
		return;
	}

	// 회로 퍼즐은 엔딩 조건에 들어가지 않음
	bool bIsPowerLine = false;
	for (const ARootPowerLine* PowerLine : TActorRange<ARootPowerLine>(GetWorld()))
	{
		if (!RootGameState->IsPowerRestored(PowerLine->GetPowerId()))
		{
			return;
		}
		bIsPowerLine |= PowerLine->GetPowerId() == PowerId;
	}

	if (!bIsPowerLine)
	{
		return;
	}

	for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
	{
		if (ARootPlayerController* PlayerController = Cast<ARootPlayerController>(It->Get()))
		{
			PlayerController->ShowEnding();
		}
	}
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
	if (ARootGameState* RootGameState = GetGameState<ARootGameState>())
	{
		RootGameState->SetWeather(NewWeather);
	}
}

#undef LOCTEXT_NAMESPACE
