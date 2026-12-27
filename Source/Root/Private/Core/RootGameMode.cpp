#include "Core/RootGameMode.h"

#include "Achievement/RootAchievements.h"
#include "Combat/RootArmoryComponent.h"
#include "Combat/RootHealthComponent.h"
#include "Combat/RootWeaponData.h"
#include "Core/RootGameState.h"
#include "Core/RootPlayerState.h"
#include "DayCycle/RootSleepComponent.h"
#include "Dungeon/RootPowerLine.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Inventory/RootInventoryComponent.h"
#include "Inventory/RootItemData.h"
#include "Inventory/RootItemPickup.h"
#include "Kismet/GameplayStatics.h"
#include "Leisure/RootLeisureComponent.h"
#include "Mail/RootLetterData.h"
#include "Mail/RootMailComponent.h"
#include "Memory/RootMemoryComponent.h"
#include "Memory/RootTitanData.h"
#include "Pet/RootPet.h"
#include "Player/RootCharacter.h"
#include "Player/RootPlayerController.h"
#include "Quest/RootErrandComponent.h"
#include "Quest/RootQuestComponent.h"
#include "Resident/RootAffinityComponent.h"
#include "Save/RootSaveSlots.h"
#include "Save/RootSaveSubsystem.h"
#include "Weather/RootWeatherData.h"

#define LOCTEXT_NAMESPACE "RootGameMode"

namespace
{
	// 거신이 하루 사이에 방향을 바꾸는 가장 큰 각도
	constexpr float RootMaxDailyTurn = 50.0f;

	// 유물이 나왔을 때 희귀, 중간일 확률. 나머지는 흔함
	constexpr float RootRareRelicChance = 0.12f;
	constexpr float RootUncommonRelicChance = 0.30f;
}

ARootGameMode::ARootGameMode()
{
	DefaultPawnClass = ARootCharacter::StaticClass();
	PlayerControllerClass = ARootPlayerController::StaticClass();
	PlayerStateClass = ARootPlayerState::StaticClass();
	GameStateClass = ARootGameState::StaticClass();
	PetClass = ARootPet::StaticClass();
	PrimaryActorTick.bCanEverTick = true;
}

void ARootGameMode::InitGameState()
{
	Super::InitGameState();

	if (const ARootGameState* RootGameState = GetGameState<ARootGameState>())
	{
		RootGameState->GetQuests()->SetQuests(MainQuests);
		RootGameState->GetCommissions()->SetGoods(CommissionGoods);
		RootGameState->GetMail()->SetLetters(Letters);
		RootGameState->GetAffinity()->Setup(Residents, PartnerRing);
		RootGameState->GetErrands()->SetErrands(Errands);
		RootGameState->GetMemories()->Setup(Titan);
	}
}

void ARootGameMode::StartPlay()
{
	Super::StartPlay();

	// 타이틀에서 세이브를 고르고 맵을 다시 연 때에는 고른 것을 그대로 씀
	const bool bSkipTitle = UGameplayStatics::HasOption(OptionsString, ARootPlayerController::SkipTitleOption);
	URootSaveSlots& SaveSlots = URootSaveSlots::Get(*this);
	if (!bSkipTitle || !SaveSlots.IsSelected())
	{
		SaveSlots.EnsureSelection();
	}

	const bool bLoaded = GetWorld()->GetSubsystem<URootSaveSubsystem>()->LoadProgress();
	if (ARootGameState* RootGameState = GetGameState<ARootGameState>())
	{
		// 새 게임이거나 예보가 없던 때의 저장
		if (!RootGameState->IsSettled() && !RootGameState->GetTomorrow().IsSet())
		{
			const FRootForecast Today = MakeForecast(FMath::FRandRange(0.0f, 360.0f));
			RootGameState->SetForecast(Today, MakeForecast(Today.Heading));
		}
		RootGameState->GetQuests()->Start();
		RootGameState->GetErrands()->Start();
		RootGameState->GetMemories()->Start();
		RootGameState->GetMail()->Deliver();
	}
	GrantStartingWeapon();

	const bool bStartNow = !bShowTitle || bSkipTitle;
	for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
	{
		ARootPlayerController* PlayerController = Cast<ARootPlayerController>(It->Get());
		if (!PlayerController)
		{
			continue;
		}

		if (!bStartNow)
		{
			PlayerController->ShowTitle();
		}
		else if (!bLoaded)
		{
			PlayerController->ShowIntro();
		}
		else
		{
			PlayerController->ShowGuide();
		}
	}
}

void ARootGameMode::GrantStartingWeapon() const
{
	const int32 TierIndex = GetWorld()->GetSubsystem<URootSaveSubsystem>()->GetLegacyWeaponTier();
	for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
	{
		const ARootPlayerState* RootPlayerState = It->Get()->GetPlayerState<ARootPlayerState>();
		const bool bHasWeapon = RootPlayerState && RootPlayerState->GetInventory()->GetSlots().ContainsByPredicate(
			[](const FRootItemStack& Stack) { return !Stack.IsEmpty() && Stack.Item->WeaponData; });
		if (RootPlayerState && !bHasWeapon)
		{
			RootPlayerState->GetArmory()->GrantStartingWeapon(StartingWeapon, TierIndex);
		}
	}
}

void ARootGameMode::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	ARootGameState* RootGameState = GetGameState<ARootGameState>();
	if (!RootGameState || !IsClockRunning())
	{
		return;
	}

	const float NewMinute = RootGameState->GetMinuteOfDay() + DeltaSeconds * MinutesPerSecond;
	if (NewMinute < ARootGameState::MinutesPerDay)
	{
		RootGameState->SetMinuteOfDay(NewMinute);
		return;
	}

	RootGameState->SetMinuteOfDay(NewMinute - ARootGameState::MinutesPerDay);
	PassMidnight();
}

bool ARootGameMode::IsClockRunning() const
{
	for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
	{
		const ARootPlayerController* PlayerController = Cast<ARootPlayerController>(It->Get());
		if (PlayerController && (PlayerController->IsWatchingScene() || PlayerController->IsModalOpen()
			|| PlayerController->GetSleepComponent()->IsSleeping()))
		{
			return false;
		}
	}

	return true;
}

void ARootGameMode::PassMidnight()
{
	AdvanceDay();
	GetWorld()->GetSubsystem<URootSaveSubsystem>()->SaveProgress();

	const FText Message = FText::Format(LOCTEXT("Midnight", "자정이 지나 {0}일째가 되었습니다. 진행을 저장했습니다"),
		FText::AsNumber(GetGameState<ARootGameState>()->GetCurrentDay()));
	for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
	{
		ARootPlayerController::ShowMessageTo(It->Get()->GetPawn(), Message);
	}
}

void ARootGameMode::SkipToMorning()
{
	ARootGameState* RootGameState = GetGameState<ARootGameState>();
	if (!RootGameState)
	{
		return;
	}

	const bool bPassesMidnight = RootGameState->GetMinuteOfDay() >= WakeMinute;
	RootGameState->SetMinuteOfDay(WakeMinute);
	if (bPassesMidnight)
	{
		AdvanceDay();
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
	const FRootForecast Today = RootGameState->GetTomorrow();
	FRootForecast Tomorrow = RootGameState->IsSettled() ? MakeSettledForecast(Today.Heading) : MakeForecast(Today.Heading);
	Tomorrow.Weather = PickSecretWeather(Tomorrow.Weather);
	RootGameState->SetForecast(Today, Tomorrow);
	RootGameState->GetCommissions()->HandleNewDay(RootGameState->GetCurrentDay());
	RootGameState->GetMail()->Deliver();
	ApplyWeather(Today.Weather);
}

void ARootGameMode::ClearWeather()
{
	if (ARootGameState* RootGameState = GetGameState<ARootGameState>())
	{
		FRootForecast Today = RootGameState->GetToday();
		Today.Weather = nullptr;
		RootGameState->SetForecast(Today, RootGameState->GetTomorrow());
		ApplyWeather(nullptr);
	}
}

void ARootGameMode::SettleIn(URootWeatherData* Region)
{
	ARootGameState* RootGameState = GetGameState<ARootGameState>();
	if (!RootGameState || !ARootPowerLine::AreAllRestored(GetWorld()))
	{
		return;
	}

	const FRootForecast Today = RootGameState->GetToday();

	// 이미 그 지역에 있으면 걷지 않고 그대로 머무름
	const bool bAlreadyThere = RootGameState->IsSettled()
		? RootGameState->GetSettledRegion() == Region
		: RootGameState->GetCurrentWeather() == Region;
	RootGameState->SetSettlement(true, Region);
	FRootForecast Tomorrow = bAlreadyThere
		? MakeSettledForecast(Today.Heading)
		: MakeForecast(Today.Heading);
	Tomorrow.Weather = Region;
	RootGameState->SetForecast(Today, Tomorrow);
}

void ARootGameMode::Depart()
{
	ARootGameState* RootGameState = GetGameState<ARootGameState>();
	if (RootGameState && RootGameState->IsSettled())
	{
		RootGameState->SetSettlement(false, nullptr);
		RootGameState->SetForecast(RootGameState->GetToday(), MakeForecast(RootGameState->GetToday().Heading));
	}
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

	URootAchievements::Report(*this, RootDeed::Defeated);
	if (RootPlayerState->GetCoins() == 0)
	{
		URootAchievements::Report(*this, RootDeed::DefeatedBroke);
	}

	const int32 LostCoins = FMath::FloorToInt32(RootPlayerState->GetCoins() * DefeatCoinLossRatio);
	RootPlayerState->SpendCoins(LostCoins);

	// 체력은 농장에 도착했을 때 채우므로 어두워지는 동안 다시 쓰러지지 않음
	const TFunction<void()> Reboot = [WeakThis = TWeakObjectPtr<ARootGameMode>(this),
		WeakCharacter = TWeakObjectPtr<ARootCharacter>(RootCharacter), LostCoins]()
	{
		if (WeakThis.IsValid() && WeakCharacter.IsValid())
		{
			WeakThis->ReturnToBase(WeakCharacter->GetController());
			WeakCharacter->GetHealth()->RestoreFull();
			ARootPlayerController::ShowMessageTo(WeakCharacter.Get(),
				FText::Format(LOCTEXT("Defeated", "재부팅했습니다. {0} 코인을 잃었습니다"), FText::AsNumber(LostCoins)));
		}
	};
	if (!ARootPlayerController::PassThroughDark(*RootCharacter, Reboot))
	{
		Reboot();
	}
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

void ARootGameMode::DropRareItems(const AActor& Enemy, const ARootPlayerState* Killer, float WeaponScale) const
{
	const ARootGameState* RootGameState = GetGameState<ARootGameState>();
	const float ChanceScale = RootGameState && RootGameState->IsNight() ? NightDropScale : 1.0f;
	for (const FRootRareDrop& Drop : RareDrops)
	{
		if (!Drop.Item)
		{
			continue;
		}

		const bool bWeapon = Drop.Item->WeaponData != nullptr;
		if (bWeapon && Killer && Killer->GetInventory()->GetItemCount(Drop.Item) > 0)
		{
			continue;
		}

		if (FMath::FRand() < Drop.Chance * ChanceScale * (bWeapon ? WeaponScale : 1.0f))
		{
			FRootItemStack Stack;
			Stack.Item = Drop.Item;
			Stack.Count = 1;
			ARootItemPickup::SpawnDrop(&Enemy, Stack);
		}
	}
}

URootItemData* ARootGameMode::PickRelic() const
{
	const float Roll = FMath::FRand();
	ERootRelicRank Rank = ERootRelicRank::Common;
	if (Roll < RootRareRelicChance)
	{
		Rank = ERootRelicRank::Rare;
	}
	else if (Roll < RootRareRelicChance + RootUncommonRelicChance)
	{
		Rank = ERootRelicRank::Uncommon;
	}

	TArray<URootItemData*> Candidates;
	TArray<URootItemData*> Unfound;
	TArray<URootItemData*> UnfoundInOtherRanks;
	const ARootGameState* RootGameState = GetGameState<ARootGameState>();
	for (URootItemData* Relic : Relics)
	{
		if (!Relic)
		{
			continue;
		}

		const bool bSameRank = Relic->RelicRank == Rank;
		if (bSameRank)
		{
			Candidates.Add(Relic);
		}
		bool bFound = RootGameState && RootGameState->IsExhibited(Relic);
		for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It && !bFound; ++It)
		{
			const ARootPlayerState* RootPlayerState = It->Get()->GetPlayerState<ARootPlayerState>();
			bFound = RootPlayerState && RootPlayerState->GetInventory()->GetItemCount(Relic) > 0;
		}
		if (!bFound)
		{
			(bSameRank ? Unfound : UnfoundInOtherRanks).Add(Relic);
		}
	}

	// 이 등급을 모두 찾았으면 다른 등급에서 아직 찾지 못한 것을 줌
	const TArray<URootItemData*>& Fallback = UnfoundInOtherRanks.IsEmpty() ? Candidates : UnfoundInOtherRanks;
	const TArray<URootItemData*>& Pool = Unfound.IsEmpty() ? Fallback : Unfound;
	return Pool.IsEmpty() ? nullptr : Pool[FMath::RandRange(0, Pool.Num() - 1)];
}

void ARootGameMode::DropRelic(const AActor& Mineral) const
{
	const APlayerController* Player = GetWorld()->GetFirstPlayerController();
	const ARootPlayerState* RootPlayerState = Player ? Player->GetPlayerState<ARootPlayerState>() : nullptr;
	const ARootGameState* RootGameState = GetGameState<ARootGameState>();
	const URootWeatherData* Weather = RootGameState ? RootGameState->GetCurrentWeather() : nullptr;
	const float LeisureScale = RootPlayerState ? RootPlayerState->GetLeisure()->GetRelicChanceScale() : 1.0f;
	const float WeatherScale = Weather ? Weather->RelicChanceScale : 1.0f;
	if (FMath::FRand() >= RelicChance * LeisureScale * WeatherScale)
	{
		return;
	}

	if (URootItemData* Relic = PickRelic())
	{
		FRootItemStack Stack;
		Stack.Item = Relic;
		Stack.Count = 1;
		ARootItemPickup::SpawnDrop(&Mineral, Stack);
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

URootWeatherData* ARootGameMode::PickSecretWeather(URootWeatherData* Weather) const
{
	const ARootGameState* RootGameState = GetGameState<ARootGameState>();
	const bool bKeeperWaiting = RootGameState->GetAffinity()->IsKeeperStoryReady()
		&& !RootGameState->GetQuests()->HasRecord(ERootQuestGoal::SeeSecret, RootSecret::KeeperShadow);
	if (KeeperWeather && bKeeperWaiting && FMath::FRand() < KeeperWeatherChance)
	{
		return KeeperWeather;
	}
	return RareWeather && FMath::FRand() < RareWeatherChance ? RareWeather.Get() : Weather;
}

FRootForecast ARootGameMode::MakeForecast(float PreviousHeading) const
{
	FRootForecast Forecast;
	Forecast.Weather = PickRandomWeather();
	Forecast.Distance = FMath::FRandRange(TravelDistanceRange.X, TravelDistanceRange.Y);
	Forecast.Heading = FRotator::ClampAxis(PreviousHeading + FMath::FRandRange(-RootMaxDailyTurn, RootMaxDailyTurn));
	return Forecast;
}

FRootForecast ARootGameMode::MakeSettledForecast(float Heading) const
{
	FRootForecast Forecast;
	Forecast.Weather = GetGameState<ARootGameState>()->GetSettledRegion();
	if (FMath::FRand() >= SettledWeatherChance)
	{
		// 맑은 날은 nullptr이므로 맑은 고원이 아니면 맑음도 후보에 들어감
		TArray<URootWeatherData*> Others = { nullptr };
		Others.Append(ObjectPtrDecay(WeatherPool));
		Others.Remove(Forecast.Weather);
		Forecast.Weather = Others.IsEmpty() ? Forecast.Weather.Get() : Others[FMath::RandRange(0, Others.Num() - 1)];
	}
	Forecast.Heading = Heading;
	return Forecast;
}

void ARootGameMode::ApplyWeather(URootWeatherData* NewWeather)
{
	if (ARootGameState* RootGameState = GetGameState<ARootGameState>())
	{
		RootGameState->SetWeather(NewWeather);
	}
}

#undef LOCTEXT_NAMESPACE
