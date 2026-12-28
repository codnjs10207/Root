#include "Save/RootSaveSubsystem.h"

#include "Building/RootBuildableData.h"
#include "Building/RootBuilding.h"
#include "Building/RootCabinInterior.h"
#include "Building/RootRelocation.h"
#include "Collection/RootCollectionComponent.h"
#include "Combat/RootArmoryComponent.h"
#include "Core/RootGameState.h"
#include "Core/RootPlayerState.h"
#include "Dungeon/RootChestSpawner.h"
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
#include "Leisure/RootLeisureComponent.h"
#include "Mail/RootMailComponent.h"
#include "Memory/RootMemoryComponent.h"
#include "Quest/RootCommissionComponent.h"
#include "Quest/RootErrandComponent.h"
#include "Quest/RootGuideComponent.h"
#include "Quest/RootQuestComponent.h"
#include "Resident/RootAffinityComponent.h"
#include "Save/RootSaveGame.h"
#include "Save/RootSaveSlots.h"
#include "Weather/RootWeatherData.h"

DEFINE_LOG_CATEGORY_STATIC(LogRootSave, Log, All);

namespace
{
	constexpr int32 RootSaveUserIndex = 0;

	// 집 안처럼 따로 불러온 맵에는 농장과 이름이 같은 액터가 있을 수 있어 맵의 이름을 붙임
	FName GetMoveKey(const AActor& Actor)
	{
		const ULevel* Level = Actor.GetLevel();
		if (!Level || Level->IsPersistentLevel())
		{
			return Actor.GetFName();
		}

		const FString LevelName = UWorld::RemovePIEPrefix(FPackageName::GetShortName(Level->GetOutermost()->GetName()));
		return FName(*FString::Printf(TEXT("%s.%s"), *LevelName, *Actor.GetName()));
	}
}

bool URootSaveSubsystem::LoadProgress()
{
	const FString SlotName = URootSaveSlots::Get(*this).GetSlotName();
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

	bLoaded = true;
	SavedPlaySeconds = SaveGame->PlaySeconds;

	// 온실이 주변 타일을 찾기 전에 농장부터 옮긴 자리로 보냄
	MovedActors = SaveGame->MovedActors;
	RestoreMovedActors();

	// 날씨가 바뀌면 타일이 젖을 수 있으므로 타일보다 먼저 복원
	if (ARootGameState* RootGameState = GetWorld()->GetGameState<ARootGameState>())
	{
		RootGameState->GetQuests()->RestoreState(SaveGame->Quests);
		RootGameState->GetCommissions()->RestoreState(SaveGame->Commissions);
		RootGameState->GetMail()->RestoreState(SaveGame->Mail);
		RootGameState->GetAffinity()->RestoreState(SaveGame->Affinity);
		RootGameState->GetErrands()->RestoreState(SaveGame->Errands);
		RootGameState->GetGuide()->RestoreStepIndex(SaveGame->GuideStep);
		RootGameState->GetMemories()->RestoreState(SaveGame->Memories);
		RootGameState->SetSettlement(SaveGame->bSettled, SaveGame->SettledRegion);
		RootGameState->SetForecast(SaveGame->Today, SaveGame->Tomorrow);
		RootGameState->RestoreDay(SaveGame->CurrentDay);
		if (SaveGame->WorldSeed != 0)
		{
			RootGameState->SetWorldSeed(SaveGame->WorldSeed);
		}
		RootGameState->SetRareBoughtDay(SaveGame->RareBoughtDay);
		RootGameState->SetMinuteOfDay(SaveGame->MinuteOfDay);

		// 날씨가 정해지면 운석이 떨어지므로 이미 캔 것을 먼저 알려 줌
		RootGameState->RestoreMeteors(SaveGame->MeteorDay, SaveGame->MinedMeteors, SaveGame->MeteorSpots);
		RootGameState->SetWeather(SaveGame->CurrentWeather);
		for (const FName PowerId : SaveGame->RestoredPowerIds)
		{
			RootGameState->RestorePower(PowerId);
		}
		RootGameState->SetSkyshipStage(SaveGame->SkyshipStage);
		RootGameState->SetSkyshipGolden(SaveGame->bSkyshipGolden);
		RootGameState->SetLastCargoDay(SaveGame->LastCargoDay);
		for (URootItemData* Relic : SaveGame->Exhibits)
		{
			RootGameState->Exhibit(Relic);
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
		RootPlayerState->GetCollection()->RestoreState(SaveGame->Collection);
		RootPlayerState->GetInventory()->RestoreSlots(SaveGame->InventorySlots);
		RootPlayerState->RestoreCoins(SaveGame->Coins);
		RootPlayerState->RestoreFurniture(SaveGame->OwnedFurniture);
		RootPlayerState->GetArmory()->RestoreState(SaveGame->Armory);
		RootPlayerState->SetAppearance(SaveGame->Appearance);
		RootPlayerState->SetSeenCompanionNotice(SaveGame->bSeenCompanionNotice);
		LegacyWeaponTier = SaveGame->WeaponTier;
		RootPlayerState->SetToolTier(SaveGame->ToolTier);
		RootPlayerState->GetSkills()->RestoreState(SaveGame->Skills);
		RootPlayerState->GetLeisure()->RestoreState(SaveGame->Leisure);
	}

	for (ARootPet* Pet : TActorRange<ARootPet>(GetWorld()))
	{
		if (const FRootPetState* PetState = SaveGame->Pets.Find(Pet->GetFName()))
		{
			Pet->RestoreState(*PetState);
		}
	}
	for (const FRootPetState& PetState : SaveGame->HatchedPets)
	{
		if (ARootPet* Pet = ARootPet::SpawnHatched(GetWorld(), PetState.Element, PetState.Transform))
		{
			Pet->RestoreState(PetState);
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

	if (ARootCabinInterior* Interior = ARootCabinInterior::Find(GetWorld()))
	{
		Interior->RestoreStage(SaveGame->CabinStage);
		if (SaveGame->bMirrorMoved)
		{
			Interior->SetMirrorPlacement(SaveGame->MirrorPlacement);
		}
		Interior->SetSurface(ERootRoomSurface::Wallpaper, SaveGame->Wallpaper);
		Interior->SetSurface(ERootRoomSurface::Flooring, SaveGame->Flooring);
	}

	for (const FRootBuildingSave& BuildingSave : SaveGame->Buildings)
	{
		if (ARootBuilding* Building = ARootBuilding::Spawn(GetWorld(), BuildingSave.Data, BuildingSave.Transform))
		{
			Building->RestoreStoredItems(BuildingSave.StoredItems);
			if (BuildingSave.Stage != INDEX_NONE)
			{
				Building->RestoreSavedStage(BuildingSave.Stage);
			}
			Building->RestoreTileStates(BuildingSave.Tiles);
		}
	}

	for (ARootChestSpawner* Spawner : TActorRange<ARootChestSpawner>(GetWorld()))
	{
		if (const FVector* Location = SaveGame->ChestLocations.Find(Spawner->GetFName()))
		{
			Spawner->RestoreChest(*Location);
		}
	}

	for (const FRootDropSave& Drop : SaveGame->Drops)
	{
		ARootItemPickup::SpawnDropAt(GetWorld(), Drop.Stack, Drop.Location);
	}

	if (const ARootPlayerState* RootPlayerState = GetLocalPlayerState())
	{
		RootPlayerState->GetCollection()->AddEverythingOwned();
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

	const URootSaveSlots& Slots = URootSaveSlots::Get(*this);
	URootSaveGame* SaveGame = NewObject<URootSaveGame>();
	SaveGame->FarmName = Slots.GetFarmName();
	SaveGame->SavedAt = FDateTime::UtcNow();
	SaveGame->PlaySeconds = GetPlaySeconds();
	SaveGame->CurrentDay = RootGameState->GetCurrentDay();
	SaveGame->MinuteOfDay = RootGameState->GetMinuteOfDay();
	SaveGame->WorldSeed = RootGameState->GetWorldSeed();
	SaveGame->RareBoughtDay = RootGameState->GetRareBoughtDay();
	SaveGame->CurrentWeather = RootGameState->GetCurrentWeather();
	SaveGame->RestoredPowerIds = RootGameState->GetRestoredPowerIds();
	SaveGame->Exhibits = RootGameState->GetExhibits();
	SaveGame->SkyshipStage = RootGameState->GetSkyshipStage();
	SaveGame->bSkyshipGolden = RootGameState->IsSkyshipGolden();
	SaveGame->LastCargoDay = RootGameState->GetLastCargoDay();
	SaveGame->MeteorDay = RootGameState->GetMeteorDay();
	SaveGame->MinedMeteors = RootGameState->GetMinedMeteors();
	SaveGame->MeteorSpots = RootGameState->GetMeteorSpots();
	SaveGame->InventorySlots = RootPlayerState->GetInventory()->GetSlots();
	SaveGame->Coins = RootPlayerState->GetCoins();
	SaveGame->OwnedFurniture = RootPlayerState->GetFurniture();
	SaveGame->Armory = RootPlayerState->GetArmory()->GetState();
	SaveGame->Appearance = RootPlayerState->GetAppearance();
	SaveGame->bSeenCompanionNotice = RootPlayerState->HasSeenCompanionNotice();
	SaveGame->ToolTier = RootPlayerState->GetToolTier();
	SaveGame->Quests = RootGameState->GetQuests()->GetState();
	SaveGame->Commissions = RootGameState->GetCommissions()->GetState();
	SaveGame->Mail = RootGameState->GetMail()->GetState();
	SaveGame->Affinity = RootGameState->GetAffinity()->GetState();
	SaveGame->Errands = RootGameState->GetErrands()->GetState();
	SaveGame->GuideStep = RootGameState->GetGuide()->GetStepIndex();
	SaveGame->Memories = RootGameState->GetMemories()->GetState();
	SaveGame->Today = RootGameState->GetToday();
	SaveGame->Tomorrow = RootGameState->GetTomorrow();
	SaveGame->bSettled = RootGameState->IsSettled();
	SaveGame->SettledRegion = RootGameState->GetSettledRegion();
	SaveGame->Skills = RootPlayerState->GetSkills()->GetState();
	SaveGame->Leisure = RootPlayerState->GetLeisure()->GetState();
	SaveGame->Collection = RootPlayerState->GetCollection()->GetState();
	SaveGame->RemainingCounts = RemainingCounts;
	SaveGame->MovedActors = MovedActors;

	if (const ARootCabinInterior* Interior = ARootCabinInterior::Find(GetWorld()))
	{
		SaveGame->CabinStage = Interior->GetStage();
		SaveGame->bMirrorMoved = Interior->IsMirrorMoved();
		SaveGame->MirrorPlacement = Interior->GetMirrorPlacement();
		SaveGame->Wallpaper = Interior->GetSurface(ERootRoomSurface::Wallpaper);
		SaveGame->Flooring = Interior->GetSurface(ERootRoomSurface::Flooring);
	}

	for (const ARootFarmGrid* Grid : TActorRange<ARootFarmGrid>(GetWorld()))
	{
		SaveGame->FarmGrids.Add(Grid->GetFName(), Grid->GetState());
	}

	for (const ARootPet* Pet : TActorRange<ARootPet>(GetWorld()))
	{
		if (Pet->IsNetStartupActor())
		{
			SaveGame->Pets.Add(Pet->GetFName(), Pet->GetState());
		}
		else
		{
			SaveGame->HatchedPets.Add(Pet->GetState());
		}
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
			BuildingSave.Stage = Building->GetSavedStage();
			BuildingSave.Tiles = Building->GetTileStates();
		}
	}

	for (const ARootChestSpawner* Spawner : TActorRange<ARootChestSpawner>(GetWorld()))
	{
		FVector Location;
		if (Spawner->GetChestLocation(Location))
		{
			SaveGame->ChestLocations.Add(Spawner->GetFName(), Location);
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

	const FString SlotName = Slots.GetSlotName();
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
	URootSaveSlots& Slots = URootSaveSlots::Get(*this);
	Slots.Delete(Slots.GetNumber());
}

void URootSaveSubsystem::StartPlayTime()
{
	PlayStartTime = GetWorld()->GetTimeSeconds();
}

double URootSaveSubsystem::GetPlaySeconds() const
{
	return SavedPlaySeconds + (PlayStartTime >= 0.0 ? GetWorld()->GetTimeSeconds() - PlayStartTime : 0.0);
}

void URootSaveSubsystem::RecordRemaining(const AActor* Source, int32 RemainingCount)
{
	RemainingCounts.Add(Source->GetFName(), RemainingCount);
}

void URootSaveSubsystem::RecordMoved(const AActor& Target)
{
	if (Target.IsNetStartupActor())
	{
		MovedActors.Add(GetMoveKey(Target), Target.GetActorTransform());
	}
}

void URootSaveSubsystem::RestoreMovedActors()
{
	// 옮기는 동안 액터 목록이 바뀌지 않도록 대상을 먼저 모음
	TArray<AActor*> Targets;
	for (AActor* Actor : TActorRange<AActor>(GetWorld()))
	{
		if (Actor->IsNetStartupActor() && MovedActors.Contains(GetMoveKey(*Actor)))
		{
			Targets.Add(Actor);
		}
	}

	for (AActor* Target : Targets)
	{
		RootRelocation::MoveTo(*Target, MovedActors[GetMoveKey(*Target)]);
	}
}

ARootPlayerState* URootSaveSubsystem::GetLocalPlayerState() const
{
	const APlayerController* PlayerController = GetWorld()->GetFirstPlayerController();
	return PlayerController ? PlayerController->GetPlayerState<ARootPlayerState>() : nullptr;
}
