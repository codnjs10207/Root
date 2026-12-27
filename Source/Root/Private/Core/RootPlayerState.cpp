#include "Core/RootPlayerState.h"

#include "Achievement/RootAchievements.h"
#include "Audio/RootAudioSubsystem.h"
#include "Building/RootBuildableData.h"
#include "Collection/RootCollectionComponent.h"
#include "Combat/RootArmoryComponent.h"
#include "DayCycle/RootBatteryComponent.h"
#include "Inventory/RootInventoryComponent.h"
#include "Leisure/RootLeisureComponent.h"
#include "Skill/RootSkillComponent.h"

ARootPlayerState::ARootPlayerState()
{
	Inventory = CreateDefaultSubobject<URootInventoryComponent>(TEXT("Inventory"));
	Battery = CreateDefaultSubobject<URootBatteryComponent>(TEXT("Battery"));
	Skills = CreateDefaultSubobject<URootSkillComponent>(TEXT("Skills"));
	Armory = CreateDefaultSubobject<URootArmoryComponent>(TEXT("Armory"));
	Leisure = CreateDefaultSubobject<URootLeisureComponent>(TEXT("Leisure"));
	Collection = CreateDefaultSubobject<URootCollectionComponent>(TEXT("Collection"));
}

void ARootPlayerState::AddCoins(int32 Amount)
{
	if (Amount > 0)
	{
		URootAudioSubsystem::Play(this, ERootSound::Coin);
		OnCoinsMoved.Broadcast(Amount);
		URootAchievements::Report(*this, RootDeed::EarnCoins, Amount);
	}
	SetCoins(Coins + Amount);
}

bool ARootPlayerState::SpendCoins(int32 Amount)
{
	if (Amount < 0 || Coins < Amount)
	{
		return false;
	}

	if (Amount > 0)
	{
		URootAudioSubsystem::Play(this, ERootSound::Coin);
		OnCoinsMoved.Broadcast(-Amount);
	}
	SetCoins(Coins - Amount);
	if (Amount > 0 && Coins == 0)
	{
		URootAchievements::Report(*this, RootDeed::SpentAll);
	}
	return true;
}

void ARootPlayerState::RestoreCoins(int32 SavedCoins)
{
	SetCoins(SavedCoins);
}

void ARootPlayerState::SetAppearance(const FRootAppearance& NewAppearance)
{
	Appearance = NewAppearance;
	OnAppearanceChanged.Broadcast();
}

void ARootPlayerState::SetCoins(int32 NewCoins)
{
	Coins = NewCoins;
	OnCoinsChanged.Broadcast(Coins);
}

int32 ARootPlayerState::GetFurnitureCount(const URootBuildableData* Furniture) const
{
	const int32* Count = OwnedFurniture.Find(Furniture);
	return Count ? *Count : 0;
}

void ARootPlayerState::AddFurniture(URootBuildableData* Furniture, int32 Count)
{
	if (!Furniture)
	{
		return;
	}

	Collection->Add(Furniture);
	const int32 NewCount = GetFurnitureCount(Furniture) + Count;
	if (NewCount > 0)
	{
		OwnedFurniture.Add(Furniture, NewCount);
	}
	else
	{
		OwnedFurniture.Remove(Furniture);
	}
}
