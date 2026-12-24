#include "Save/RootSaveSubsystem.h"

#include "Building/RootBuildableData.h"
#include "Building/RootBuilding.h"
#include "Building/RootRelocation.h"
#include "Core/RootGameState.h"
#include "Core/RootPlayerState.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Farming/RootFarmGrid.h"
#include "GameFramework/PlayerController.h"
#include "Inventory/RootInventoryComponent.h"
#include "Inventory/RootItemPickup.h"
#include "Inventory/RootSupplyCrate.h"
#include "Kismet/GameplayStatics.h"
#include "Pet/RootPet.h"
#include "Pet/RootPetElementData.h"
#include "Quest/RootQuestComponent.h"
#include "Save/RootSaveGame.h"
#include "Weather/RootWeatherData.h"

DEFINE_LOG_CATEGORY_STATIC(LogRootSave, Log, All);

namespace
{
	constexpr int32 RootSaveUserIndex = 0;
}

bool URootSaveSubsystem::LoadProgress()
{
	const FString SlotName = GetSlotName();
	if (!UGameplayStatics::DoesSaveGameExist(SlotName, RootSaveUserIndex))
	{
		return false;
	}

	const URootSaveGame* SaveGame =
		Cast<URootSaveGame>(UGameplayStatics::LoadGameFromSlot(SlotName, RootSaveUserIndex));
	if (!SaveGame)
	{
		UE_LOG(LogRootSave, Error, TEXT("Failed to load save slot %s. Starting a new game."), *SlotName);
		return false;
	}

	// 온실이 주변 타일을 찾기 전에 농장부터 옮긴 자리로 보냄
	MovedActors = SaveGame->MovedActors;
	RestoreMovedActors();

	// 날씨가 바뀌면 타일이 젖을 수 있으므로 타일보다 먼저 복원
	if (ARootGameState* RootGameState = GetWorld()->GetGameState<ARootGameState>())
	{
		RootGameState->GetQuests()->RestoreState(SaveGame->Quests);
		RootGameState->RestoreDay(SaveGame->CurrentDay);
		RootGameState->SetWeather(SaveGame->CurrentWeather);
		for (const FName PowerId : SaveGame->RestoredPowerIds)
		{
			RootGameState->RestorePower(PowerId);
		}
	}

	for (ARootFarmGrid* Grid : TActorRange<ARootFarmGrid>(GetWorld()))
	{
		if (const FRootFarmGridSave* GridSave = SaveGame->FarmGrids.Find(Grid->GetFName()))
		{
			Grid->RestoreState(*GridSave);
		}
	}

	if (ARootPlayerState* RootPlayerState = GetLocalPlayerState())
	{
		RootPlayerState->GetInventory()->RestoreSlots(SaveGame->InventorySlots);
		RootPlayerState->RestoreCoins(SaveGame->Coins);
		RootPlayerState->SetWeaponTier(SaveGame->WeaponTier);
		RootPlayerState->SetToolTier(SaveGame->ToolTier);
		RootPlayerState->GetSkills()->RestoreState(SaveGame->Skills);
	}

	for (ARootPet* Pet : TActorRange<ARootPet>(GetWorld()))
	{
		if (const FRootPetState* PetState = SaveGame->Pets.Find(Pet->GetFName()))
		{
			Pet->RestoreState(*PetState);
		}
	}

	RemainingCounts = SaveGame->RemainingCounts;
	for (ARootItemPickup* Pickup : TActorRange<ARootItemPickup>(GetWorld()))
	{
		if (const int32* RemainingCount = RemainingCounts.Find(Pickup->GetFName()))
		{
			Pickup->RestoreCount(*RemainingCount);
		}
	}

	for (ARootSupplyCrate* Crate : TActorRange<ARootSupplyCrate>(GetWorld()))
	{
		if (RemainingCounts.Contains(Crate->GetFName()))
		{
			Crate->Destroy();
		}
	}

	for (const FRootBuildingSave& BuildingSave : SaveGame->Buildings)
	{
		if (ARootBuilding* Building = ARootBuilding::Spawn(GetWorld(), BuildingSave.Data, BuildingSave.Transform))
		{
			Building->RestoreStoredItems(BuildingSave.StoredItems);
		}
	}

	for (const FRootDropSave& Drop : SaveGame->Drops)
	{
		ARootItemPickup::SpawnDropAt(GetWorld(), Drop.Stack, Drop.Location);
	}

	UE_LOG(LogRootSave, Log, TEXT("Loaded %s (day %d)."), *SlotName, SaveGame->CurrentDay);
	return true;
}

void URootSaveSubsystem::SaveProgress()
{
	const ARootGameState* RootGameState = GetWorld()->GetGameState<ARootGameState>();
	const ARootPlayerState* RootPlayerState = GetLocalPlayerState();
	if (!RootGameState || !RootPlayerState)
	{
		return;
	}

	URootSaveGame* SaveGame = NewObject<URootSaveGame>();
	SaveGame->CurrentDay = RootGameState->GetCurrentDay();
	SaveGame->CurrentWeather = RootGameState->GetCurrentWeather();
	SaveGame->RestoredPowerIds = RootGameState->GetRestoredPowerIds();
	SaveGame->InventorySlots = RootPlayerState->GetInventory()->GetSlots();
	SaveGame->Coins = RootPlayerState->GetCoins();
	SaveGame->WeaponTier = RootPlayerState->GetWeaponTier();
	SaveGame->ToolTier = RootPlayerState->GetToolTier();
	SaveGame->Quests = RootGameState->GetQuests()->GetState();
	SaveGame->Skills = RootPlayerState->GetSkills()->GetState();
	SaveGame->RemainingCounts = RemainingCounts;
	SaveGame->MovedActors = MovedActors;

	for (const ARootFarmGrid* Grid : TActorRange<ARootFarmGrid>(GetWorld()))
	{
		SaveGame->FarmGrids.Add(Grid->GetFName(), Grid->GetState());
	}

	for (const ARootPet* Pet : TActorRange<ARootPet>(GetWorld()))
	{
		SaveGame->Pets.Add(Pet->GetFName(), Pet->GetState());
	}

	for (const ARootBuilding* Building : TActorRange<ARootBuilding>(GetWorld()))
	{
		// 맵에 직접 놓은 건물은 맵이 다시 만들어 줌
		if (Building->GetData())
		{
			FRootBuildingSave& BuildingSave = SaveGame->Buildings.AddDefaulted_GetRef();
			BuildingSave.Data = Building->GetData();
			BuildingSave.Transform = Building->GetActorTransform();
			BuildingSave.StoredItems = Building->GetStoredItems();
		}
	}

	for (const ARootItemPickup* Pickup : TActorRange<ARootItemPickup>(GetWorld()))
	{
		if (Pickup->IsDropped())
		{
			FRootDropSave& Drop = SaveGame->Drops.AddDefaulted_GetRef();
			Drop.Stack = Pickup->GetStack();
			Drop.Location = Pickup->GetActorLocation();
		}
	}

	const FString SlotName = GetSlotName();
	if (UGameplayStatics::SaveGameToSlot(SaveGame, SlotName, RootSaveUserIndex))
	{
		UE_LOG(LogRootSave, Log, TEXT("Saved %s (day %d)."), *SlotName, SaveGame->CurrentDay);
	}
	else
	{
		UE_LOG(LogRootSave, Error, TEXT("Failed to save slot %s."), *SlotName);
	}
}

void URootSaveSubsystem::DeleteProgress()
{
	UGameplayStatics::DeleteGameInSlot(GetSlotName(), RootSaveUserIndex);
}

void URootSaveSubsystem::RecordRemaining(const AActor* Source, int32 RemainingCount)
{
	RemainingCounts.Add(Source->GetFName(), RemainingCount);
}

void URootSaveSubsystem::RecordMoved(const AActor& Target)
{
	if (Target.IsNetStartupActor())
	{
		MovedActors.Add(Target.GetFName(), Target.GetActorTransform());
	}
}

void URootSaveSubsystem::RestoreMovedActors()
{
	// 옮기는 동안 액터 목록이 바뀌지 않도록 대상을 먼저 모음
	TArray<AActor*> Targets;
	for (AActor* Actor : TActorRange<AActor>(GetWorld()))
	{
		if (Actor->IsNetStartupActor() && MovedActors.Contains(Actor->GetFName()))
		{
			Targets.Add(Actor);
		}
	}

	for (AActor* Target : Targets)
	{
		RootRelocation::MoveTo(*Target, MovedActors[Target->GetFName()]);
	}
}

FString URootSaveSubsystem::GetSlotName() const
{
	return FString::Printf(TEXT("Root_%s"), *UGameplayStatics::GetCurrentLevelName(this, true));
}

ARootPlayerState* URootSaveSubsystem::GetLocalPlayerState() const
{
	const APlayerController* PlayerController = GetWorld()->GetFirstPlayerController();
	return PlayerController ? PlayerController->GetPlayerState<ARootPlayerState>() : nullptr;
}
