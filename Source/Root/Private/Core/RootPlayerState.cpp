#include "Core/RootPlayerState.h"

#include "DayCycle/RootBatteryComponent.h"
#include "Inventory/RootInventoryComponent.h"
#include "Skill/RootSkillComponent.h"

ARootPlayerState::ARootPlayerState()
{
	Inventory = CreateDefaultSubobject<URootInventoryComponent>(TEXT("Inventory"));
	Battery = CreateDefaultSubobject<URootBatteryComponent>(TEXT("Battery"));
	Skills = CreateDefaultSubobject<URootSkillComponent>(TEXT("Skills"));
}

void ARootPlayerState::AddCoins(int32 Amount)
{
	SetCoins(Coins + Amount);
}

bool ARootPlayerState::SpendCoins(int32 Amount)
{
	if (Amount < 0 || Coins < Amount)
	{
		return false;
	}

	SetCoins(Coins - Amount);
	return true;
}

void ARootPlayerState::RestoreCoins(int32 SavedCoins)
{
	SetCoins(SavedCoins);
}

void ARootPlayerState::SetCoins(int32 NewCoins)
{
	Coins = NewCoins;
	OnCoinsChanged.Broadcast(Coins);
}
