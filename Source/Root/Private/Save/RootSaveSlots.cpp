#include "Save/RootSaveSlots.h"

#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "PlatformFeatures.h"
#include "Save/RootSaveGame.h"
#include "SaveGameSystem.h"

#define LOCTEXT_NAMESPACE "RootSaveSlots"

DEFINE_LOG_CATEGORY_STATIC(LogRootSaveSlots, Log, All);

namespace
{
	constexpr int32 RootSlotUserIndex = 0;
}

URootSaveSlots& URootSaveSlots::Get(const UObject& WorldContext)
{
	const UWorld* World = GEngine->GetWorldFromContextObjectChecked(&WorldContext);
	return *World->GetGameInstance()->GetSubsystem<URootSaveSlots>();
}

TArray<FRootSaveSummary> URootSaveSlots::GetSaves() const
{
	TArray<FRootSaveSummary> Saves;
	for (const int32 SaveNumber : FindNumbers())
	{
		const URootSaveGame* SaveGame = Load(SaveNumber);
		if (!SaveGame)
		{
			UE_LOG(LogRootSaveSlots, Warning, TEXT("Cannot read %s. It is left untouched."), *MakeSlotName(SaveNumber));
			continue;
		}

		FRootSaveSummary& Save = Saves.AddDefaulted_GetRef();
		Save.Number = SaveNumber;
		Save.FarmName = SaveGame->FarmName;
		Save.Day = SaveGame->CurrentDay;
		Save.Coins = SaveGame->Coins;
		Save.PlaySeconds = SaveGame->PlaySeconds;
		Save.SavedAt = SaveGame->SavedAt;
		Save.Appearance = SaveGame->Appearance;
	}

	Saves.StableSort([](const FRootSaveSummary& A, const FRootSaveSummary& B) { return A.SavedAt > B.SavedAt; });
	return Saves;
}

void URootSaveSlots::EnsureSelection()
{
	const TArray<FRootSaveSummary> Saves = GetSaves();
	const FRootSaveSummary* Current = Saves.FindByPredicate(
		[this](const FRootSaveSummary& Save) { return Save.Number == Number; });
	if (Current)
	{
		Select(*Current);
	}
	else if (!Saves.IsEmpty())
	{
		Select(Saves[0]);
	}
	else
	{
		BeginNew(FString());
	}
}

void URootSaveSlots::Select(const FRootSaveSummary& Save)
{
	Number = Save.Number;
	FarmName = Save.FarmName;
}

void URootSaveSlots::BeginNew(const FString& NewFarmName, bool bNewSkipIntro)
{
	// 읽지 못하는 파일의 번호도 건너뛰어 덮어쓰지 않게 함
	const TArray<int32> Numbers = FindNumbers();
	Number = Numbers.IsEmpty() ? 1 : FMath::Max(Numbers) + 1;
	FarmName = NewFarmName;
	bSkipIntro = bNewSkipIntro;
}

bool URootSaveSlots::RenameFarm(int32 SaveNumber, const FString& NewFarmName)
{
	URootSaveGame* SaveGame = Load(SaveNumber);
	if (!SaveGame)
	{
		return false;
	}

	SaveGame->FarmName = NewFarmName;
	if (!UGameplayStatics::SaveGameToSlot(SaveGame, MakeSlotName(SaveNumber), RootSlotUserIndex))
	{
		UE_LOG(LogRootSaveSlots, Error, TEXT("Failed to rename %s."), *MakeSlotName(SaveNumber));
		return false;
	}

	if (SaveNumber == Number)
	{
		FarmName = NewFarmName;
	}
	return true;
}

bool URootSaveSlots::Delete(int32 SaveNumber)
{
	if (!UGameplayStatics::DeleteGameInSlot(MakeSlotName(SaveNumber), RootSlotUserIndex))
	{
		UE_LOG(LogRootSaveSlots, Error, TEXT("Failed to delete %s."), *MakeSlotName(SaveNumber));
		return false;
	}

	if (SaveNumber == Number)
	{
		Number = 0;
		FarmName.Reset();
	}
	return true;
}

FText URootSaveSlots::GetDisplayName(const FString& Name)
{
	return Name.IsEmpty() ? LOCTEXT("DefaultFarmName", "거신의 머리 농장") : FText::FromString(Name);
}

FString URootSaveSlots::MakeSlotName(int32 SaveNumber) const
{
	const FString FirstName = FString::Printf(TEXT("Root_%s"), *UGameplayStatics::GetCurrentLevelName(this, true));
	return SaveNumber <= 1 ? FirstName : FString::Printf(TEXT("%s_%d"), *FirstName, SaveNumber);
}

TArray<int32> URootSaveSlots::FindNumbers() const
{
	TArray<FString> Names;
	if (ISaveGameSystem* SaveSystem = IPlatformFeaturesModule::Get().GetSaveGameSystem())
	{
		SaveSystem->GetSaveGameNames(Names, RootSlotUserIndex);
	}

	const FString FirstName = MakeSlotName(1);
	TArray<int32> Numbers;
	for (const FString& Name : Names)
	{
		if (Name == FirstName)
		{
			Numbers.Add(1);
			continue;
		}

		// 손으로 만든 사본(Root_맵_backup)이나 다른 맵의 저장은 번호로 다시 만든 이름과 달라 걸러짐
		FString Suffix = Name;
		if (Suffix.RemoveFromStart(FirstName + TEXT("_")))
		{
			const int32 SaveNumber = FCString::Atoi(*Suffix);
			if (SaveNumber > 1 && MakeSlotName(SaveNumber) == Name)
			{
				Numbers.Add(SaveNumber);
			}
		}
	}
	return Numbers;
}

URootSaveGame* URootSaveSlots::Load(int32 SaveNumber) const
{
	return Cast<URootSaveGame>(UGameplayStatics::LoadGameFromSlot(MakeSlotName(SaveNumber), RootSlotUserIndex));
}

#undef LOCTEXT_NAMESPACE
